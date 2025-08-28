#include "oaos/privacy.h"
#include "oaos/common.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sqlite3.h>

// External reference to privacy state
extern struct {
    bool initialized;
    pthread_mutex_t mutex;
    sqlite3* db;
    oaos_privacy_settings_t settings;
} g_privacy_state;

oaos_result_t oaos_privacy_get_dashboard_data(oaos_privacy_dashboard_t* dashboard)
{
    if (!g_privacy_state.initialized || !dashboard) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    memset(dashboard, 0, sizeof(oaos_privacy_dashboard_t));
    
    pthread_mutex_lock(&g_privacy_state.mutex);
    
    sqlite3_stmt* stmt;
    int rc;
    
    // Get total number of apps with permissions
    const char* apps_sql = "SELECT COUNT(DISTINCT package_name) FROM permissions";
    rc = sqlite3_prepare_v2(g_privacy_state.db, apps_sql, -1, &stmt, NULL);
    if (rc == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            dashboard->apps_with_permissions = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }
    
    // Get total apps (including those without permissions)
    const char* total_apps_sql = "SELECT COUNT(DISTINCT package_name) FROM "
                                "(SELECT package_name FROM permissions "
                                "UNION SELECT package_name FROM data_access_log)";
    rc = sqlite3_prepare_v2(g_privacy_state.db, total_apps_sql, -1, &stmt, NULL);
    if (rc == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            dashboard->total_apps = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }
    
    // Get today's data access statistics
    time_t now = time(NULL);
    time_t today_start = now - (now % (24 * 60 * 60)); // Start of today
    
    const char* access_today_sql = "SELECT COUNT(*), SUM(CASE WHEN allowed = 0 THEN 1 ELSE 0 END) "
                                  "FROM data_access_log WHERE timestamp >= ?";
    rc = sqlite3_prepare_v2(g_privacy_state.db, access_today_sql, -1, &stmt, NULL);
    if (rc == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, today_start);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            dashboard->total_data_accesses_today = sqlite3_column_int(stmt, 0);
            dashboard->blocked_accesses_today = sqlite3_column_int(stmt, 1);
        }
        sqlite3_finalize(stmt);
    }
    
    // Get most requested permission (last 7 days)
    time_t week_ago = now - (7 * 24 * 60 * 60);
    const char* most_requested_sql = "SELECT permission_type, COUNT(*) as count "
                                    "FROM data_access_log WHERE timestamp >= ? "
                                    "GROUP BY permission_type ORDER BY count DESC LIMIT 1";
    rc = sqlite3_prepare_v2(g_privacy_state.db, most_requested_sql, -1, &stmt, NULL);
    if (rc == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, week_ago);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            dashboard->most_requested_permission = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }
    
    // Get most active app (last 7 days)
    const char* most_active_sql = "SELECT package_name, COUNT(*) as count "
                                 "FROM data_access_log WHERE timestamp >= ? "
                                 "GROUP BY package_name ORDER BY count DESC LIMIT 1";
    rc = sqlite3_prepare_v2(g_privacy_state.db, most_active_sql, -1, &stmt, NULL);
    if (rc == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, week_ago);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* package_name = (const char*)sqlite3_column_text(stmt, 0);
            if (package_name) {
                strncpy(dashboard->most_active_app, package_name, 
                       sizeof(dashboard->most_active_app) - 1);
                dashboard->most_active_app[sizeof(dashboard->most_active_app) - 1] = '\0';
            }
        }
        sqlite3_finalize(stmt);
    }
    
    pthread_mutex_unlock(&g_privacy_state.mutex);
    
    return OAOS_SUCCESS;
}

oaos_result_t oaos_privacy_get_access_history(const oaos_app_id_t* app_id,
                                              oaos_data_access_event_t** events,
                                              size_t* count)
{
    if (!g_privacy_state.initialized || !app_id || !events || !count) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    *events = NULL;
    *count = 0;
    
    pthread_mutex_lock(&g_privacy_state.mutex);
    
    // First, count the events
    sqlite3_stmt* count_stmt;
    const char* count_sql = "SELECT COUNT(*) FROM data_access_log WHERE package_name = ?";
    
    int rc = sqlite3_prepare_v2(g_privacy_state.db, count_sql, -1, &count_stmt, NULL);
    if (rc != SQLITE_OK) {
        pthread_mutex_unlock(&g_privacy_state.mutex);
        return OAOS_ERROR_IO;
    }
    
    sqlite3_bind_text(count_stmt, 1, app_id->package_name, -1, SQLITE_STATIC);
    
    size_t event_count = 0;
    if (sqlite3_step(count_stmt) == SQLITE_ROW) {
        event_count = sqlite3_column_int(count_stmt, 0);
    }
    sqlite3_finalize(count_stmt);
    
    if (event_count == 0) {
        pthread_mutex_unlock(&g_privacy_state.mutex);
        return OAOS_SUCCESS;
    }
    
    // Allocate memory for events
    oaos_data_access_event_t* event_array = oaos_malloc(event_count * sizeof(oaos_data_access_event_t));
    if (!event_array) {
        pthread_mutex_unlock(&g_privacy_state.mutex);
        return OAOS_ERROR_NO_MEMORY;
    }
    
    // Fetch the events
    sqlite3_stmt* stmt;
    const char* sql = "SELECT package_name, app_uuid, uid, permission_type, access_type, "
                     "data_description, data_size, timestamp, allowed "
                     "FROM data_access_log WHERE package_name = ? "
                     "ORDER BY timestamp DESC LIMIT 1000"; // Limit to recent 1000 events
    
    rc = sqlite3_prepare_v2(g_privacy_state.db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        oaos_free(event_array);
        pthread_mutex_unlock(&g_privacy_state.mutex);
        return OAOS_ERROR_IO;
    }
    
    sqlite3_bind_text(stmt, 1, app_id->package_name, -1, SQLITE_STATIC);
    
    size_t i = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && i < event_count) {
        oaos_data_access_event_t* event = &event_array[i];
        
        // Copy package name
        const char* package_name = (const char*)sqlite3_column_text(stmt, 0);
        if (package_name) {
            strncpy(event->app_id.package_name, package_name, 
                   sizeof(event->app_id.package_name) - 1);
            event->app_id.package_name[sizeof(event->app_id.package_name) - 1] = '\0';
        }
        
        // Copy UUID
        const void* uuid_blob = sqlite3_column_blob(stmt, 1);
        if (uuid_blob && sqlite3_column_bytes(stmt, 1) == sizeof(oaos_uuid_t)) {
            memcpy(&event->app_id.app_uuid, uuid_blob, sizeof(oaos_uuid_t));
        }
        
        event->app_id.uid = sqlite3_column_int(stmt, 2);
        event->permission = sqlite3_column_int(stmt, 3);
        event->access_type = sqlite3_column_int(stmt, 4);
        
        // Copy data description
        const char* data_desc = (const char*)sqlite3_column_text(stmt, 5);
        event->data_description = data_desc ? oaos_strdup(data_desc) : NULL;
        
        event->data_size = sqlite3_column_int64(stmt, 6);
        event->timestamp = sqlite3_column_int64(stmt, 7);
        event->allowed = sqlite3_column_int(stmt, 8) != 0;
        
        i++;
    }
    
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&g_privacy_state.mutex);
    
    *events = event_array;
    *count = i;
    
    return OAOS_SUCCESS;
}

oaos_result_t oaos_privacy_get_settings(oaos_privacy_settings_t* settings)
{
    if (!g_privacy_state.initialized || !settings) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_privacy_state.mutex);
    memcpy(settings, &g_privacy_state.settings, sizeof(oaos_privacy_settings_t));
    pthread_mutex_unlock(&g_privacy_state.mutex);
    
    return OAOS_SUCCESS;
}

oaos_result_t oaos_privacy_set_settings(const oaos_privacy_settings_t* settings)
{
    if (!g_privacy_state.initialized || !settings) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_privacy_state.mutex);
    
    // Update in-memory settings
    memcpy(&g_privacy_state.settings, settings, sizeof(oaos_privacy_settings_t));
    
    // Update database
    sqlite3_stmt* stmt;
    const char* sql = "INSERT OR REPLACE INTO privacy_settings (key, value) VALUES (?, ?)";
    
    struct {
        const char* key;
        const char* value;
    } setting_updates[] = {
        {"analytics_enabled", settings->analytics_enabled ? "1" : "0"},
        {"crash_reporting_enabled", settings->crash_reporting_enabled ? "1" : "0"},
        {"location_history_enabled", settings->location_history_enabled ? "1" : "0"},
        {"ad_personalization_enabled", settings->ad_personalization_enabled ? "1" : "0"},
        {"require_explicit_consent", settings->require_explicit_consent ? "1" : "0"},
        {NULL, NULL}
    };
    
    for (int i = 0; setting_updates[i].key; i++) {
        int rc = sqlite3_prepare_v2(g_privacy_state.db, sql, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, setting_updates[i].key, -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 2, setting_updates[i].value, -1, SQLITE_STATIC);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
    
    // Handle data_retention_days separately (integer value)
    char retention_str[32];
    snprintf(retention_str, sizeof(retention_str), "%u", settings->data_retention_days);
    
    int rc = sqlite3_prepare_v2(g_privacy_state.db, sql, -1, &stmt, NULL);
    if (rc == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, "data_retention_days", -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, retention_str, -1, SQLITE_STATIC);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
    
    pthread_mutex_unlock(&g_privacy_state.mutex);
    
    oaos_log(OAOS_LOG_INFO, "PRIVACY", "Privacy settings updated");
    return OAOS_SUCCESS;
}