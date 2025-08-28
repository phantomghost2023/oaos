#include "oaos/package_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <sys/stat.h>
#include <time.h>

// Test framework
static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) \
    do { \
        printf("Running test: %s... ", name); \
        tests_run++; \
        if (test_##name()) { \
            printf("PASSED\n"); \
            tests_passed++; \
        } else { \
            printf("FAILED\n"); \
        } \
    } while(0)

// Test data
static bool install_callback_called = false;
static int last_progress = -1;
static char last_status[256] = {0};

// Callback function for testing
void test_install_callback(const char* package_name, int progress_percent, 
                          const char* status_message, void* user_data) {
    (void)package_name;
    (void)user_data;
    install_callback_called = true;
    last_progress = progress_percent;
    if (status_message) {
        strncpy(last_status, status_message, sizeof(last_status) - 1);
    }
}

// Helper function to create test APK file
int create_test_apk(const char* filename) {
    FILE* f = fopen(filename, "w");
    if (!f) {
        return -1;
    }
    
    // Write minimal APK-like content
    fprintf(f, "PK\x03\x04"); // ZIP file signature
    fprintf(f, "AndroidManifest.xml content here");
    fclose(f);
    
    return 0;
}

// Test functions
bool test_initialization(void) {
    // Test initialization
    int result = oaos_package_manager_init();
    if (result != OAOS_PKG_SUCCESS) {
        return false;
    }
    
    // Test availability
    if (!oaos_package_manager_is_available()) {
        return false;
    }
    
    // Test cleanup
    oaos_package_manager_cleanup();
    
    // Re-initialize for other tests
    result = oaos_package_manager_init();
    return result == OAOS_PKG_SUCCESS;
}

bool test_package_installation(void) {
    // Create test APK file
    const char* test_apk = "/tmp/test_app.apk";
    if (create_test_apk(test_apk) != 0) {
        return false;
    }
    
    // Test APK parsing
    oaos_install_info_t* install_info = NULL;
    int result = oaos_apk_parse(test_apk, &install_info);
    
    if (result != OAOS_PKG_SUCCESS || !install_info) {
        unlink(test_apk);
        return false;
    }
    
    // Verify parsed information
    if (!install_info->package_info.package_name ||
        !install_info->package_info.version_name) {
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Test installation
    install_callback_called = false;
    result = oaos_package_install(test_apk, test_install_callback, NULL);
    
    if (result != OAOS_PKG_SUCCESS) {
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Verify callback was called
    if (!install_callback_called || last_progress != 100) {
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Test package is now installed
    if (!oaos_package_is_installed(install_info->package_info.package_name)) {
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Cleanup
    oaos_package_uninstall(install_info->package_info.package_name);
    oaos_install_info_free(install_info);
    unlink(test_apk);
    
    return true;
}

bool test_package_listing(void) {
    // Create and install test package
    const char* test_apk = "/tmp/test_list_app.apk";
    if (create_test_apk(test_apk) != 0) {
        return false;
    }
    
    int result = oaos_package_install(test_apk, NULL, NULL);
    if (result != OAOS_PKG_SUCCESS) {
        unlink(test_apk);
        return false;
    }
    
    // Test package listing
    oaos_package_info_t* packages = NULL;
    int count = 0;
    
    result = oaos_package_list_installed(&packages, &count);
    if (result != OAOS_PKG_SUCCESS || count == 0 || !packages) {
        unlink(test_apk);
        return false;
    }
    
    // Verify our test package is in the list
    bool found = false;
    for (int i = 0; i < count; i++) {
        if (packages[i].package_name && 
            strstr(packages[i].package_name, "test_list_app")) {
            found = true;
            break;
        }
    }
    
    // Cleanup
    oaos_package_list_free(packages, count);
    
    // Remove test package
    for (int i = 0; i < count; i++) {
        if (packages && packages[i].package_name && 
            strstr(packages[i].package_name, "test_list_app")) {
            oaos_package_uninstall(packages[i].package_name);
            break;
        }
    }
    
    unlink(test_apk);
    return found;
}

bool test_package_information(void) {
    // Create and install test package
    const char* test_apk = "/tmp/test_info_app.apk";
    if (create_test_apk(test_apk) != 0) {
        return false;
    }
    
    // Parse APK to get package name
    oaos_install_info_t* install_info = NULL;
    int result = oaos_apk_parse(test_apk, &install_info);
    if (result != OAOS_PKG_SUCCESS || !install_info) {
        unlink(test_apk);
        return false;
    }
    
    const char* package_name = install_info->package_info.package_name;
    
    // Install package
    result = oaos_package_install(test_apk, NULL, NULL);
    if (result != OAOS_PKG_SUCCESS) {
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Test getting package information
    oaos_package_info_t* info = NULL;
    result = oaos_package_get_info(package_name, &info);
    
    if (result != OAOS_PKG_SUCCESS || !info) {
        oaos_package_uninstall(package_name);
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Verify information
    bool valid_info = (info->package_name != NULL &&
                       info->version_name != NULL &&
                       info->version_code > 0);
    
    // Cleanup
    oaos_package_info_free(info);
    free(info);
    oaos_package_uninstall(package_name);
    oaos_install_info_free(install_info);
    unlink(test_apk);
    
    return valid_info;
}

bool test_signature_verification(void) {
    // Create test APK file
    const char* test_apk = "/tmp/test_signature.apk";
    if (create_test_apk(test_apk) != 0) {
        return false;
    }
    
    // Test signature verification
    oaos_signature_info_t* signature = NULL;
    int result = oaos_apk_verify_signature(test_apk, &signature);
    
    if (result != OAOS_PKG_SUCCESS || !signature) {
        unlink(test_apk);
        return false;
    }
    
    // Verify signature information is present
    bool valid_signature = (signature->signature_hash != NULL &&
                           signature->issuer != NULL &&
                           signature->subject != NULL);
    
    // Cleanup
    oaos_signature_info_free(signature);
    free(signature);
    unlink(test_apk);
    
    return valid_signature;
}

bool test_app_store_management(void) {
    // Test adding app store
    oaos_app_store_t test_store = {
        .name = "Test Store",
        .url = "https://test.example.com/repo",
        .public_key = "test_public_key",
        .enabled = true,
        .trusted = false,
        .priority = 5
    };
    
    int result = oaos_store_add(&test_store);
    if (result != OAOS_PKG_SUCCESS) {
        return false;
    }
    
    // Test listing stores
    oaos_app_store_t* stores = NULL;
    int count = 0;
    
    result = oaos_store_list(&stores, &count);
    if (result != OAOS_PKG_SUCCESS || count == 0 || !stores) {
        return false;
    }
    
    // Find our test store
    bool found = false;
    for (int i = 0; i < count; i++) {
        if (strcmp(stores[i].name, "Test Store") == 0) {
            found = true;
            // Verify store properties
            if (strcmp(stores[i].url, "https://test.example.com/repo") != 0 ||
                !stores[i].enabled ||
                stores[i].trusted ||
                stores[i].priority != 5) {
                found = false;
            }
            break;
        }
    }
    
    // Test store enable/disable
    if (found) {
        result = oaos_store_set_enabled("Test Store", false);
        if (result != OAOS_PKG_SUCCESS) {
            found = false;
        }
    }
    
    // Cleanup
    oaos_store_list_free(stores, count);
    oaos_store_remove("Test Store");
    
    return found;
}

bool test_sideloading(void) {
    // Test sideloading disabled by default
    if (oaos_sideload_is_enabled()) {
        return false;
    }
    
    // Create test APK
    const char* test_apk = "/tmp/test_sideload.apk";
    if (create_test_apk(test_apk) != 0) {
        return false;
    }
    
    // Test sideloading when disabled
    int result = oaos_sideload_install(test_apk, false, NULL, NULL);
    if (result != OAOS_PKG_ERROR_SIDELOAD_DISABLED) {
        unlink(test_apk);
        return false;
    }
    
    // Enable sideloading
    result = oaos_sideload_enable(true);
    if (result != OAOS_PKG_SUCCESS || !oaos_sideload_is_enabled()) {
        unlink(test_apk);
        return false;
    }
    
    // Test sideloading when enabled
    result = oaos_sideload_install(test_apk, false, NULL, NULL);
    if (result != OAOS_PKG_SUCCESS) {
        oaos_sideload_enable(false);
        unlink(test_apk);
        return false;
    }
    
    // Disable sideloading
    oaos_sideload_enable(false);
    
    // Cleanup
    unlink(test_apk);
    
    return true;
}

bool test_error_handling(void) {
    // Test invalid parameters
    if (oaos_package_install(NULL, NULL, NULL) != OAOS_PKG_ERROR_INVALID_PARAM) {
        return false;
    }
    
    if (oaos_package_get_info(NULL, NULL) != OAOS_PKG_ERROR_INVALID_PARAM) {
        return false;
    }
    
    if (oaos_apk_parse(NULL, NULL) != OAOS_PKG_ERROR_INVALID_PARAM) {
        return false;
    }
    
    // Test non-existent file
    oaos_install_info_t* info = NULL;
    if (oaos_apk_parse("/nonexistent/file.apk", &info) != OAOS_PKG_ERROR_NOT_FOUND) {
        return false;
    }
    
    // Test non-existent package
    if (oaos_package_uninstall("nonexistent.package") != OAOS_PKG_ERROR_NOT_FOUND) {
        return false;
    }
    
    // Test non-existent store
    if (oaos_store_remove("nonexistent_store") != OAOS_PKG_ERROR_NOT_FOUND) {
        return false;
    }
    
    return true;
}

bool test_package_states(void) {
    // Create test APK
    const char* test_apk = "/tmp/test_states.apk";
    if (create_test_apk(test_apk) != 0) {
        return false;
    }
    
    // Parse APK to get package name
    oaos_install_info_t* install_info = NULL;
    int result = oaos_apk_parse(test_apk, &install_info);
    if (result != OAOS_PKG_SUCCESS || !install_info) {
        unlink(test_apk);
        return false;
    }
    
    const char* package_name = install_info->package_info.package_name;
    
    // Test package not installed initially
    if (oaos_package_is_installed(package_name)) {
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Install package
    result = oaos_package_install(test_apk, NULL, NULL);
    if (result != OAOS_PKG_SUCCESS) {
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Test package is now installed and enabled
    if (!oaos_package_is_installed(package_name) ||
        !oaos_package_is_enabled(package_name)) {
        oaos_package_uninstall(package_name);
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Test package is not a system app
    if (oaos_package_is_system(package_name)) {
        oaos_package_uninstall(package_name);
        oaos_install_info_free(install_info);
        unlink(test_apk);
        return false;
    }
    
    // Cleanup
    oaos_package_uninstall(package_name);
    oaos_install_info_free(install_info);
    unlink(test_apk);
    
    return true;
}

int main(void) {
    printf("Package Manager Test Suite\n");
    printf("==========================\n\n");
    
    // Run tests
    TEST(initialization);
    TEST(package_installation);
    TEST(package_listing);
    TEST(package_information);
    TEST(signature_verification);
    TEST(app_store_management);
    TEST(sideloading);
    TEST(error_handling);
    TEST(package_states);
    
    // Cleanup
    oaos_package_manager_cleanup();
    
    // Print results
    printf("\n==========================\n");
    printf("Test Results: %d/%d passed\n", tests_passed, tests_run);
    
    if (tests_passed == tests_run) {
        printf("All tests PASSED!\n");
        return 0;
    } else {
        printf("Some tests FAILED!\n");
        return 1;
    }
}