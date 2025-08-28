#include "oaos/package_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <curl/curl.h>
#include <json-c/json.h>
#include <sys/stat.h>
#include <time.h>

#define MAX_STORES 10
#define STORE_CACHE_DIR "/var/cache/oaos/stores"
#define CATALOG_CACHE_EXPIRY 3600 // 1 hour

// External global state (from package_manager_core.c)
extern pthread_mutex_t g_package_mutex;

// Internal structures for store management
typedef struct {
    oaos_app_store_t store;
    char* cache_path;
    time_t last_update;
    json_object* catalog_cache;
} store_entry_t;

static store_entry_t g_stores[MAX_STORES];
static int g_store_count = 0;

// HTTP response structure for downloads
typedef struct {
    char* data;
    size_t size;
} http_response_t;

// Forward declarations
static size_t write_callback(void* contents, size_t size, size_t nmemb, http_response_t* response);
static int download_catalog(const char* store_url, char** catalog_data);
static int parse_catalog(const char* catalog_data, json_object** catalog);
static int find_store_index(const char* store_name);
static int create_store_cache_dir(const char* store_name);
static int load_cached_catalog(const char* store_name, json_object** catalog);
static int save_catalog_cache(const char* store_name, json_object* catalog);

// App store management
int oaos_store_add(const oaos_app_store_t* store) {
    if (!store || !store->name || !store->url) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    // Check if store already exists
    int existing_index = find_store_index(store->name);
    if (existing_index >= 0) {
        // Update existing store
        free(g_stores[existing_index].store.url);
        free(g_stores[existing_index].store.public_key);
        
        g_stores[existing_index].store.url = strdup(store->url);
        g_stores[existing_index].store.public_key = store->public_key ? strdup(store->public_key) : NULL;
        g_stores[existing_index].store.enabled = store->enabled;
        g_stores[existing_index].store.trusted = store->trusted;
        g_stores[existing_index].store.priority = store->priority;
        
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_SUCCESS;
    }
    
    // Add new store
    if (g_store_count >= MAX_STORES) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_STORAGE;
    }
    
    g_stores[g_store_count].store.name = strdup(store->name);
    g_stores[g_store_count].store.url = strdup(store->url);
    g_stores[g_store_count].store.public_key = store->public_key ? strdup(store->public_key) : NULL;
    g_stores[g_store_count].store.enabled = store->enabled;
    g_stores[g_store_count].store.trusted = store->trusted;
    g_stores[g_store_count].store.priority = store->priority;
    
    // Create cache directory
    create_store_cache_dir(store->name);
    
    // Set cache path
    char cache_path[512];
    snprintf(cache_path, sizeof(cache_path), "%s/%s", STORE_CACHE_DIR, store->name);
    g_stores[g_store_count].cache_path = strdup(cache_path);
    g_stores[g_store_count].last_update = 0;
    g_stores[g_store_count].catalog_cache = NULL;
    
    g_store_count++;
    pthread_mutex_unlock(&g_package_mutex);
    
    printf("Added app store: %s (%s)\n", store->name, store->url);
    return OAOS_PKG_SUCCESS;
}

int oaos_store_remove(const char* store_name) {
    if (!store_name) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    int store_index = find_store_index(store_name);
    if (store_index < 0) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_NOT_FOUND;
    }
    
    // Free store data
    free(g_stores[store_index].store.name);
    free(g_stores[store_index].store.url);
    free(g_stores[store_index].store.public_key);
    free(g_stores[store_index].cache_path);
    
    if (g_stores[store_index].catalog_cache) {
        json_object_put(g_stores[store_index].catalog_cache);
    }
    
    // Shift remaining stores
    for (int i = store_index; i < g_store_count - 1; i++) {
        g_stores[i] = g_stores[i + 1];
    }
    g_store_count--;
    
    pthread_mutex_unlock(&g_package_mutex);
    
    printf("Removed app store: %s\n", store_name);
    return OAOS_PKG_SUCCESS;
}

int oaos_store_list(oaos_app_store_t** stores, int* count) {
    if (!stores || !count) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    *count = g_store_count;
    if (g_store_count == 0) {
        *stores = NULL;
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_SUCCESS;
    }
    
    *stores = calloc(g_store_count, sizeof(oaos_app_store_t));
    if (!*stores) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_INIT;
    }
    
    for (int i = 0; i < g_store_count; i++) {
        (*stores)[i].name = strdup(g_stores[i].store.name);
        (*stores)[i].url = strdup(g_stores[i].store.url);
        (*stores)[i].public_key = g_stores[i].store.public_key ? 
                                  strdup(g_stores[i].store.public_key) : NULL;
        (*stores)[i].enabled = g_stores[i].store.enabled;
        (*stores)[i].trusted = g_stores[i].store.trusted;
        (*stores)[i].priority = g_stores[i].store.priority;
    }
    
    pthread_mutex_unlock(&g_package_mutex);
    return OAOS_PKG_SUCCESS;
}

int oaos_store_update_catalog(const char* store_name) {
    if (!store_name) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    int store_index = find_store_index(store_name);
    if (store_index < 0) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_NOT_FOUND;
    }
    
    if (!g_stores[store_index].store.enabled) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_STORE_UNAVAILABLE;
    }
    
    // Download catalog
    char* catalog_data = NULL;
    int result = download_catalog(g_stores[store_index].store.url, &catalog_data);
    if (result != OAOS_PKG_SUCCESS) {
        pthread_mutex_unlock(&g_package_mutex);
        return result;
    }
    
    // Parse catalog
    json_object* catalog = NULL;
    result = parse_catalog(catalog_data, &catalog);
    free(catalog_data);
    
    if (result != OAOS_PKG_SUCCESS) {
        pthread_mutex_unlock(&g_package_mutex);
        return result;
    }
    
    // Update cache
    if (g_stores[store_index].catalog_cache) {
        json_object_put(g_stores[store_index].catalog_cache);
    }
    g_stores[store_index].catalog_cache = catalog;
    g_stores[store_index].last_update = time(NULL);
    
    // Save to disk cache
    save_catalog_cache(store_name, catalog);
    
    pthread_mutex_unlock(&g_package_mutex);
    
    printf("Updated catalog for store: %s\n", store_name);
    return OAOS_PKG_SUCCESS;
}

int oaos_store_set_enabled(const char* store_name, bool enabled) {
    if (!store_name) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    int store_index = find_store_index(store_name);
    if (store_index < 0) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_NOT_FOUND;
    }
    
    g_stores[store_index].store.enabled = enabled;
    pthread_mutex_unlock(&g_package_mutex);
    
    printf("Store %s %s\n", store_name, enabled ? "enabled" : "disabled");
    return OAOS_PKG_SUCCESS;
}

int oaos_package_list_available(const char* store_name, 
                                oaos_package_info_t** packages, int* count) {
    if (!store_name || !packages || !count) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    int store_index = find_store_index(store_name);
    if (store_index < 0) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_NOT_FOUND;
    }
    
    // Check if catalog needs updating
    time_t now = time(NULL);
    if (!g_stores[store_index].catalog_cache || 
        (now - g_stores[store_index].last_update) > CATALOG_CACHE_EXPIRY) {
        
        // Try to load from disk cache first
        if (load_cached_catalog(store_name, &g_stores[store_index].catalog_cache) != OAOS_PKG_SUCCESS) {
            // Update catalog from network
            pthread_mutex_unlock(&g_package_mutex);
            int result = oaos_store_update_catalog(store_name);
            if (result != OAOS_PKG_SUCCESS) {
                return result;
            }
            pthread_mutex_lock(&g_package_mutex);
        }
    }
    
    json_object* catalog = g_stores[store_index].catalog_cache;
    if (!catalog) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_STORE_UNAVAILABLE;
    }
    
    // Parse packages from catalog
    json_object* packages_array = NULL;
    if (!json_object_object_get_ex(catalog, "packages", &packages_array) ||
        !json_object_is_type(packages_array, json_type_array)) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_INVALID_APK;
    }
    
    int package_count = json_object_array_length(packages_array);
    *count = package_count;
    
    if (package_count == 0) {
        *packages = NULL;
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_SUCCESS;
    }
    
    *packages = calloc(package_count, sizeof(oaos_package_info_t));
    if (!*packages) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_INIT;
    }
    
    // Extract package information
    for (int i = 0; i < package_count; i++) {
        json_object* package_obj = json_object_array_get_idx(packages_array, i);
        if (!package_obj) continue;
        
        json_object* name_obj, *version_obj, *label_obj, *desc_obj, *size_obj;
        
        if (json_object_object_get_ex(package_obj, "package_name", &name_obj)) {
            (*packages)[i].package_name = strdup(json_object_get_string(name_obj));
        }
        
        if (json_object_object_get_ex(package_obj, "version_name", &version_obj)) {
            (*packages)[i].version_name = strdup(json_object_get_string(version_obj));
        }
        
        if (json_object_object_get_ex(package_obj, "label", &label_obj)) {
            (*packages)[i].label = strdup(json_object_get_string(label_obj));
        }
        
        if (json_object_object_get_ex(package_obj, "description", &desc_obj)) {
            (*packages)[i].description = strdup(json_object_get_string(desc_obj));
        }
        
        if (json_object_object_get_ex(package_obj, "size", &size_obj)) {
            (*packages)[i].size = json_object_get_int64(size_obj);
        }
        
        (*packages)[i].system_app = false;
        (*packages)[i].enabled = true;
    }
    
    pthread_mutex_unlock(&g_package_mutex);
    return OAOS_PKG_SUCCESS;
}

int oaos_package_search(const char* query, const char* store_name,
                        oaos_package_info_t** packages, int* count) {
    if (!query || !store_name || !packages || !count) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    // Get all available packages
    oaos_package_info_t* all_packages = NULL;
    int all_count = 0;
    
    int result = oaos_package_list_available(store_name, &all_packages, &all_count);
    if (result != OAOS_PKG_SUCCESS) {
        return result;
    }
    
    if (all_count == 0) {
        *packages = NULL;
        *count = 0;
        return OAOS_PKG_SUCCESS;
    }
    
    // Filter packages based on query
    oaos_package_info_t* filtered_packages = calloc(all_count, sizeof(oaos_package_info_t));
    int filtered_count = 0;
    
    for (int i = 0; i < all_count; i++) {
        bool matches = false;
        
        // Search in package name
        if (all_packages[i].package_name && 
            strcasestr(all_packages[i].package_name, query)) {
            matches = true;
        }
        
        // Search in label
        if (!matches && all_packages[i].label && 
            strcasestr(all_packages[i].label, query)) {
            matches = true;
        }
        
        // Search in description
        if (!matches && all_packages[i].description && 
            strcasestr(all_packages[i].description, query)) {
            matches = true;
        }
        
        if (matches) {
            // Copy matching package
            filtered_packages[filtered_count] = all_packages[i];
            // Clear the original to avoid double-free
            memset(&all_packages[i], 0, sizeof(oaos_package_info_t));
            filtered_count++;
        }
    }
    
    // Free non-matching packages
    oaos_package_list_free(all_packages, all_count);
    
    // Resize filtered array
    if (filtered_count > 0) {
        *packages = realloc(filtered_packages, filtered_count * sizeof(oaos_package_info_t));
        *count = filtered_count;
    } else {
        free(filtered_packages);
        *packages = NULL;
        *count = 0;
    }
    
    return OAOS_PKG_SUCCESS;
}

void oaos_store_list_free(oaos_app_store_t* stores, int count) {
    if (stores) {
        for (int i = 0; i < count; i++) {
            free(stores[i].name);
            free(stores[i].url);
            free(stores[i].public_key);
        }
        free(stores);
    }
}

// Helper functions
static size_t write_callback(void* contents, size_t size, size_t nmemb, http_response_t* response) {
    size_t total_size = size * nmemb;
    
    response->data = realloc(response->data, response->size + total_size + 1);
    if (!response->data) {
        return 0;
    }
    
    memcpy(&response->data[response->size], contents, total_size);
    response->size += total_size;
    response->data[response->size] = '\0';
    
    return total_size;
}

static int download_catalog(const char* store_url, char** catalog_data) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        return OAOS_PKG_ERROR_NETWORK;
    }
    
    http_response_t response = {0};
    
    // Construct catalog URL
    char catalog_url[1024];
    snprintf(catalog_url, sizeof(catalog_url), "%s/catalog.json", store_url);
    
    curl_easy_setopt(curl, CURLOPT_URL, catalog_url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    
    CURLcode res = curl_easy_perform(curl);
    long response_code;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);
    
    curl_easy_cleanup(curl);
    
    if (res != CURLE_OK || response_code != 200) {
        free(response.data);
        return OAOS_PKG_ERROR_NETWORK;
    }
    
    *catalog_data = response.data;
    return OAOS_PKG_SUCCESS;
}

static int parse_catalog(const char* catalog_data, json_object** catalog) {
    *catalog = json_tokener_parse(catalog_data);
    if (!*catalog) {
        return OAOS_PKG_ERROR_INVALID_APK;
    }
    
    // Validate catalog structure
    json_object* version_obj, *packages_obj;
    if (!json_object_object_get_ex(*catalog, "version", &version_obj) ||
        !json_object_object_get_ex(*catalog, "packages", &packages_obj)) {
        json_object_put(*catalog);
        *catalog = NULL;
        return OAOS_PKG_ERROR_INVALID_APK;
    }
    
    return OAOS_PKG_SUCCESS;
}

static int find_store_index(const char* store_name) {
    for (int i = 0; i < g_store_count; i++) {
        if (strcmp(g_stores[i].store.name, store_name) == 0) {
            return i;
        }
    }
    return -1;
}

static int create_store_cache_dir(const char* store_name) {
    char cache_dir[512];
    snprintf(cache_dir, sizeof(cache_dir), "%s/%s", STORE_CACHE_DIR, store_name);
    
    if (mkdir(cache_dir, 0755) != 0 && errno != EEXIST) {
        return -1;
    }
    
    return 0;
}

static int load_cached_catalog(const char* store_name, json_object** catalog) {
    char cache_file[512];
    snprintf(cache_file, sizeof(cache_file), "%s/%s/catalog.json", STORE_CACHE_DIR, store_name);
    
    FILE* f = fopen(cache_file, "r");
    if (!f) {
        return OAOS_PKG_ERROR_NOT_FOUND;
    }
    
    // Get file size
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    // Read file
    char* data = malloc(size + 1);
    if (!data) {
        fclose(f);
        return OAOS_PKG_ERROR_INIT;
    }
    
    fread(data, 1, size, f);
    data[size] = '\0';
    fclose(f);
    
    // Parse JSON
    int result = parse_catalog(data, catalog);
    free(data);
    
    return result;
}

static int save_catalog_cache(const char* store_name, json_object* catalog) {
    char cache_file[512];
    snprintf(cache_file, sizeof(cache_file), "%s/%s/catalog.json", STORE_CACHE_DIR, store_name);
    
    FILE* f = fopen(cache_file, "w");
    if (!f) {
        return OAOS_PKG_ERROR_STORAGE;
    }
    
    const char* json_string = json_object_to_json_string(catalog);
    fprintf(f, "%s", json_string);
    fclose(f);
    
    return OAOS_PKG_SUCCESS;
}