#include "oaos/privacy.h"
#include "oaos/common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <sqlite3.h>

#define MAX_APPS 1024
#define MAX_EVENTS_PER_APP 10000
#define PRIVACY_DB_PATH "/data/system/privacy.db"

// Privacy Manager state
static struct {
    bool initialized;
    pthread_mutex_t mutex;
    sqlite3* db;
    oaos_privacy_settings_t settings;
} g_privacy_state = { .initialized = false };

// Database schema
static const char* CREATE_TABLES_SQL = 
    "CREATE TABLE IF NOT EXISTS permissions ("
    "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  package_name TEXT NOT NULL,"
    "  app_uuid BLOB NOT NULL,"
    "  uid INTEGER NOT NULL,"
    "  permission_type INTEGER NOT NULL,"
    "  permission_state INTEGER NOT NULL,"
    "  granted_timestamp INTEGER,"
    "  expires_timestamp INTEGER,"
    "  user_initiated INTEGER DEFAULT 0,"
    "  UNIQUE(package_name, permission_type)"
    ");"
    
    "CREATE TABLE IF NOT EXISTS data_access_log ("
    "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  package_name TEXT NOT NULL,"
    "  app_uuid BLOB NOT NULL,"
    "  uid INTEGER NOT NULL,"
    "  permission_type INTEGER NOT NULL,"
    "  access_type INTEGER NOT NULL,"
    "  data_description TEXT,"
    "  data_size INTEGER,"
    "  timestamp INTEGER NOT NULL,"
    "  allowed INTEGER NOT NULL"
    ");"
    
    "CREATE TABLE IF NOT EXISTS consent_records ("
    "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  package_name TEXT NOT NULL,"
    "  app_uuid BLOB NOT NULL,"
    "  uid INTEGER NOT NULL,"
    "  permission_type INTEGER NOT NULL,"
    "  permission_state INTEGER NOT NULL,"
    "  granted_timestamp INTEGER NOT NULL,"
    "  expires_timestamp INTEGER,"
    "  consent_text TEXT,"
    "  user_initiated INTEGER DEFAULT 1"
    ");"
    
    "CREATE TABLE IF NOT EXISTS privacy_settings ("
    "  key TEXT PRIMARY KEY,"
    "  value TEXT NOT NULL"
    ");"
    
    "CREATE INDEX IF NOT EXISTS idx_permissions_app ON permissions(package_name);"
    "CREATE INDEX IF NOT EXISTS idx_access_log_app ON data_access_log(package_name);"
    "CREATE INDEX IF NOT EXISTS idx_access_log_time ON data_access_log(timestamp);"
    "CREATE INDEX IF NOT EXISTS idx_consent_app ON consent_records(package_name);";

static oaos_result_t init_database(void)
{
    int rc = sqlite3_open(PRIVACY_DB_PATH, &g_privacy_state.db);
    if (rc != SQLITE_OK) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY", "Failed to open database: %s", 
                sqlite3_errmsg(g_privacy_state.db));
        return OAOS_ERROR_IO;
    }
    
    // Enable foreign keys and WAL mode
    sqlite3_exec(g_privacy_state.db, "PRAGMA foreign_keys = ON;", NULL, NULL, NULL);
    sqlite3_exec(g_privacy_state.db, "PRAGMA journal_mode = WAL;", NULL, NULL, NULL);
    
    // Create tables
    char* error_msg = NULL;
    rc = sqlite3_exec(g_privacy_state.db, CREATE_TABLES_SQL, NULL, NULL, &error_msg);
    if (rc != SQLITE_OK) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY", "Failed to create tables: %s", error_msg);
        sqlite3_free(error_msg);
        return OAOS_ERROR_IO;
    }
    
    return OAOS_SUCCESS;
}

static oaos_result_t load_privacy_settings(void)
{
    // Set default settings
    g_privacy_state.settings.analytics_enabled = false;
    g_privacy_state.settings.crash_reporting_enabled = true;
    g_privacy_state.settings.location_history_enabled = false;
    g_privacy_state.settings.ad_personalization_enabled = false;
    g_privacy_state.settings.data_retention_days = 90;
    g_privacy_state.settings.require_explicit_consent = true;
    
    // Load settings from database
    sqlite3_stmt* stmt;
    const char* sql = "SELECT key, value FROM privacy_settings";
    
    int rc = sqlite3_prepare_v2(g_privacy_state.db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return OAOS_ERROR_IO;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* key = (const char*)sqlite3_column_text(stmt, 0);
        const char* value = (const char*)sqlite3_column_text(stmt, 1);
        
        if (strcmp(key, "analytics_enabled") == 0) {
            g_privacy_state.settings.analytics_enabled = (strcmp(value, "1") == 0);
        } else if (strcmp(key, "crash_reporting_enabled") == 0) {
            g_privacy_state.settings.crash_reporting_enabled = (strcmp(value, "1") == 0);
        } else if (strcmp(key, "location_history_enabled") == 0) {
            g_privacy_state.settings.location_history_enabled = (strcmp(value, "1") == 0);
        } else if (strcmp(key, "ad_personalization_enabled") == 0) {
            g_privacy_state.settings.ad_personalization_enabled = (strcmp(value, "1") == 0);
        } else if (strcmp(key, "data_retention_days") == 0) {
            g_privacy_state.settings.data_retention_days = (unsigned int)atoi(value);
        } else if (strcmp(key, "require_explicit_consent") == 0) {
            g_privacy_state.settings.require_explicit_consent = (strcmp(value, "1") == 0);
        }
    }
    
    sqlite3_finalize(stmt);
    return OAOS_SUCCESS;
}

oaos_result_t oaos_privacy_init(void)
{
    if (g_privacy_state.initialized) {
        return OAOS_SUCCESS;
    }
    
    // Initialize mutex
    if (pthread_mutex_init(&g_privacy_state.mutex, NULL) != 0) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY", "Failed to initialize mutex");
        return OAOS_ERROR_NO_MEMORY;
    }
    
    // Initialize database
    oaos_result_t result = init_database();
    if (result != OAOS_SUCCESS) {
        pthread_mutex_destroy(&g_privacy_state.mutex);
        return result;
    }
    
    // Load settings
    result = load_privacy_settings();
    if (result != OAOS_SUCCESS) {
        sqlite3_close(g_privacy_state.db);
        pthread_mutex_destroy(&g_privacy_state.mutex);
        return result;
    }
    
    g_privacy_state.initialized = true;
    
    oaos_log(OAOS_LOG_INFO, "PRIVACY", "Privacy Manager initialized");
    return OAOS_SUCCESS;
}

oaos_result_t oaos_privacy_cleanup(void)
{
    if (!g_privacy_state.initialized) {
        return OAOS_SUCCESS;
    }
    
    pthread_mutex_lock(&g_privacy_state.mutex);
    
    if (g_privacy_state.db) {
        sqlite3_close(g_privacy_state.db);
        g_privacy_state.db = NULL;
    }
    
    g_privacy_state.initialized = false;
    
    pthread_mutex_unlock(&g_privacy_state.mutex);
    pthread_mutex_destroy(&g_privacy_state.mutex);
    
    oaos_log(OAOS_LOG_INFO, "PRIVACY", "Privacy Manager cleaned up");
    return OAOS_SUCCESS;
}

oaos_result_t oaos_privacy_check_permission(const oaos_app_id_t* app_id,
                                            oaos_permission_type_t permission,
                                            oaos_permission_state_t* state)
{
    if (!g_privacy_state.initialized || !app_id || !state) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_privacy_state.mutex);
    
    sqlite3_stmt* stmt;
    const char* sql = "SELECT permission_state, expires_timestamp FROM permissions "
                     "WHERE package_name = ? AND permission_type = ?";
    
    int rc = sqlite3_prepare_v2(g_privacy_state.db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        pthread_mutex_unlock(&g_privacy_state.mutex);
        return OAOS_ERROR_IO;
    }
    
    sqlite3_bind_text(stmt, 1, app_id->package_name, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, permission);
    
    *state = OAOS_PERMISSION_DENIED; // Default to denied
    
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        int permission_state = sqlite3_column_int(stmt, 0);
        int64_t expires_timestamp = sqlite3_column_int64(stmt, 1);
        
        // Check if permission has expired
        if (expires_timestamp > 0 && expires_timestamp < time(NULL)) {
            *state = OAOS_PERMISSION_DENIED;
            
            // Update database to reflect expiration
            const char* update_sql = "UPDATE permissions SET permission_state = ? "
                                   "WHERE package_name = ? AND permission_type = ?";
            sqlite3_stmt* update_stmt;
            if (sqlite3_prepare_v2(g_privacy_state.db, update_sql, -1, &update_stmt, NULL) == SQLITE_OK) {
                sqlite3_bind_int(update_stmt, 1, OAOS_PERMISSION_DENIED);
                sqlite3_bind_text(update_stmt, 2, app_id->package_name, -1, SQLITE_STATIC);
                sqlite3_bind_int(update_stmt, 3, permission);
                sqlite3_step(update_stmt);
                sqlite3_finalize(update_stmt);
            }
        } else {
            *state = (oaos_permission_state_t)permission_state;
        }
    }
    
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&g_privacy_state.mutex);
    
    return OAOS_SUCCESS;
}

oaos_result_t oaos_privacy_grant_permission(const oaos_app_id_t* app_id,
                                            oaos_permission_type_t permission,
                                            oaos_permission_state_t state)
{
    if (!g_privacy_state.initialized || !app_id) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_privacy_state.mutex);
    
    sqlite3_stmt* stmt;
    const char* sql = "INSERT OR REPLACE INTO permissions "
                     "(package_name, app_uuid, uid, permission_type, permission_state, "
                     "granted_timestamp, expires_timestamp, user_initiated) "
                     "VALUES (?, ?, ?, ?, ?, ?, ?, ?)";
    
    int rc = sqlite3_prepare_v2(g_privacy_state.db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        pthread_mutex_unlock(&g_privacy_state.mutex);
        return OAOS_ERROR_IO;
    }
    
    int64_t now = time(NULL);
    int64_t expires = 0;
    
    // Set expiration for one-time permissions
    if (state == OAOS_PERMISSION_GRANTED_ONCE) {
        expires = now + (24 * 60 * 60); // Expire after 24 hours
    }
    
    sqlite3_bind_text(stmt, 1, app_id->package_name, -1, SQLITE_STATIC);
    sqlite3_bind_blob(stmt, 2, &app_id->app_uuid, sizeof(oaos_uuid_t), SQLITE_STATIC);
    sqlite3_bind_int(stmt, 3, app_id->uid);
    sqlite3_bind_int(stmt, 4, permission);
    sqlite3_bind_int(stmt, 5, state);
    sqlite3_bind_int64(stmt, 6, now);
    sqlite3_bind_int64(stmt, 7, expires);
    sqlite3_bind_int(stmt, 8, 1); // user_initiated = true
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    pthread_mutex_unlock(&g_privacy_state.mutex);
    
    if (rc != SQLITE_DONE) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY", "Failed to grant permission: %s", 
                sqlite3_errmsg(g_privacy_state.db));
        return OAOS_ERROR_IO;
    }
    
    oaos_log(OAOS_LOG_INFO, "PRIVACY", "Granted permission %d to %s (state: %d)", 
            permission, app_id->package_name, state);
    
    return OAOS_SUCCESS;
}

oaos_result_t oaos_privacy_log_data_access(const oaos_data_access_event_t* event)
{
    if (!g_privacy_state.initialized || !event) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_privacy_state.mutex);
    
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO data_access_log "
                     "(package_name, app_uuid, uid, permission_type, access_type, "
                     "data_description, data_size, timestamp, allowed) "
                     "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)";
    
    int rc = sqlite3_prepare_v2(g_privacy_state.db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        pthread_mutex_unlock(&g_privacy_state.mutex);
        return OAOS_ERROR_IO;
    }
    
    sqlite3_bind_text(stmt, 1, event->app_id.package_name, -1, SQLITE_STATIC);
    sqlite3_bind_blob(stmt, 2, &event->app_id.app_uuid, sizeof(oaos_uuid_t), SQLITE_STATIC);
    sqlite3_bind_int(stmt, 3, event->app_id.uid);
    sqlite3_bind_int(stmt, 4, event->permission);
    sqlite3_bind_int(stmt, 5, event->access_type);
    sqlite3_bind_text(stmt, 6, event->data_description ? event->data_description : "", -1, SQLITE_STATIC);
    sqlite3_bind_int64(stmt, 7, event->data_size);
    sqlite3_bind_int64(stmt, 8, event->timestamp);
    sqlite3_bind_int(stmt, 9, event->allowed ? 1 : 0);
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    pthread_mutex_unlock(&g_privacy_state.mutex);
    
    if (rc != SQLITE_DONE) {
        return OAOS_ERROR_IO;
    }
    
    return OAOS_SUCCESS;
}