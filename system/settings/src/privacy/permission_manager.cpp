#include "permission_manager.h"
#include "oaos/privacy.h"
#include <iostream>
#include <map>
#include <vector>

namespace oaos {
namespace settings {

class PrivacyManager {
public:
    PrivacyManager() = default;

    bool initialize() {
        try {
            // Initialize privacy service connection
            if (!oaos::privacy::initialize()) {
                std::cerr << "Failed to initialize privacy service" << std::endl;
                return false;
            }

            loadPermissionDatabase();
            return true;

        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize privacy manager: " << e.what() << std::endl;
            return false;
        }
    }

    void shutdown() {
        oaos::privacy::shutdown();
    }

    // Location services
    bool setLocationServicesEnabled(bool enabled) {
        try {
            return oaos::privacy::setGlobalPermission("location", enabled);
        } catch (const std::exception& e) {
            std::cerr << "Failed to set location services: " << e.what() << std::endl;
            return false;
        }
    }

    bool isLocationServicesEnabled() {
        return oaos::privacy::getGlobalPermission("location");
    }

    // Analytics
    bool setAnalyticsEnabled(bool enabled) {
        try {
            return oaos::privacy::setGlobalPermission("analytics", enabled);
        } catch (const std::exception& e) {
            std::cerr << "Failed to set analytics: " << e.what() << std::endl;
            return false;
        }
    }

    bool isAnalyticsEnabled() {
        return oaos::privacy::getGlobalPermission("analytics");
    }

    // Crash reporting
    bool setCrashReportingEnabled(bool enabled) {
        try {
            return oaos::privacy::setGlobalPermission("crash_reporting", enabled);
        } catch (const std::exception& e) {
            std::cerr << "Failed to set crash reporting: " << e.what() << std::endl;
            return false;
        }
    }

    bool isCrashReportingEnabled() {
        return oaos::privacy::getGlobalPermission("crash_reporting");
    }

    // Ad tracking
    bool setAdTrackingEnabled(bool enabled) {
        try {
            return oaos::privacy::setGlobalPermission("ad_tracking", enabled);
        } catch (const std::exception& e) {
            std::cerr << "Failed to set ad tracking: " << e.what() << std::endl;
            return false;
        }
    }

    bool isAdTrackingEnabled() {
        return oaos::privacy::getGlobalPermission("ad_tracking");
    }

    // App permissions
    std::vector<AppPermissionInfo> getInstalledApps() {
        std::vector<AppPermissionInfo> apps;
        
        try {
            auto app_list = oaos::privacy::getInstalledApplications();
            
            for (const auto& app : app_list) {
                AppPermissionInfo info;
                info.package_name = app.package_name;
                info.app_name = app.display_name;
                info.icon_path = app.icon_path;
                info.permissions = getAppPermissions(app.package_name);
                apps.push_back(info);
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to get installed apps: " << e.what() << std::endl;
        }
        
        return apps;
    }

    std::vector<PermissionInfo> getAppPermissions(const std::string& package_name) {
        std::vector<PermissionInfo> permissions;
        
        try {
            auto perm_list = oaos::privacy::getApplicationPermissions(package_name);
            
            for (const auto& perm : perm_list) {
                PermissionInfo info;
                info.name = perm.name;
                info.description = getPermissionDescription(perm.name);
                info.granted = perm.granted;
                info.dangerous = isDangerousPermission(perm.name);
                permissions.push_back(info);
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to get app permissions for " << package_name 
                      << ": " << e.what() << std::endl;
        }
        
        return permissions;
    }

    bool setAppPermission(const std::string& package_name, const std::string& permission, bool granted) {
        try {
            return oaos::privacy::setApplicationPermission(package_name, permission, granted);
        } catch (const std::exception& e) {
            std::cerr << "Failed to set app permission: " << e.what() << std::endl;
            return false;
        }
    }

    // Data usage monitoring
    std::vector<DataAccessEvent> getRecentDataAccess(int hours = 24) {
        std::vector<DataAccessEvent> events;
        
        try {
            auto access_log = oaos::privacy::getDataAccessLog(hours);
            
            for (const auto& entry : access_log) {
                DataAccessEvent event;
                event.package_name = entry.package_name;
                event.app_name = getAppDisplayName(entry.package_name);
                event.permission = entry.permission;
                event.timestamp = entry.timestamp;
                event.data_type = entry.data_type;
                event.access_count = entry.access_count;
                events.push_back(event);
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to get data access log: " << e.what() << std::endl;
        }
        
        return events;
    }

    PrivacyDashboardData getPrivacyDashboard() {
        PrivacyDashboardData dashboard;
        
        try {
            // Get recent access summary
            auto recent_access = getRecentDataAccess(24);
            dashboard.total_access_events = recent_access.size();
            
            // Count by permission type
            std::map<std::string, int> permission_counts;
            for (const auto& event : recent_access) {
                permission_counts[event.permission]++;
            }
            
            dashboard.location_accesses = permission_counts["location"];
            dashboard.camera_accesses = permission_counts["camera"];
            dashboard.microphone_accesses = permission_counts["microphone"];
            dashboard.contacts_accesses = permission_counts["contacts"];
            
            // Get most active apps
            std::map<std::string, int> app_counts;
            for (const auto& event : recent_access) {
                app_counts[event.package_name]++;
            }
            
            // Sort and get top 5
            std::vector<std::pair<std::string, int>> sorted_apps(app_counts.begin(), app_counts.end());
            std::sort(sorted_apps.begin(), sorted_apps.end(),
                [](const auto& a, const auto& b) { return a.second > b.second; });
            
            for (size_t i = 0; i < std::min(sorted_apps.size(), size_t(5)); ++i) {
                AppAccessSummary summary;
                summary.package_name = sorted_apps[i].first;
                summary.app_name = getAppDisplayName(sorted_apps[i].first);
                summary.access_count = sorted_apps[i].second;
                dashboard.most_active_apps.push_back(summary);
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to generate privacy dashboard: " << e.what() << std::endl;
        }
        
        return dashboard;
    }

private:
    std::map<std::string, std::string> permission_descriptions_;
    std::map<std::string, std::string> app_display_names_;

    void loadPermissionDatabase() {
        // Load permission descriptions
        permission_descriptions_ = {
            {"location", "Access your device's location"},
            {"camera", "Take pictures and record video"},
            {"microphone", "Record audio"},
            {"contacts", "Access your contacts"},
            {"phone", "Make and manage phone calls"},
            {"sms", "Send and view SMS messages"},
            {"storage", "Access files on your device"},
            {"calendar", "Access your calendar"},
            {"call_log", "Access call history"},
            {"sensors", "Access device sensors"},
            {"analytics", "Collect usage analytics"},
            {"crash_reporting", "Send crash reports"},
            {"ad_tracking", "Track for advertising"}
        };
    }

    std::string getPermissionDescription(const std::string& permission) {
        auto it = permission_descriptions_.find(permission);
        return (it != permission_descriptions_.end()) ? it->second : "Unknown permission";
    }

    bool isDangerousPermission(const std::string& permission) {
        static const std::vector<std::string> dangerous_permissions = {
            "location", "camera", "microphone", "contacts", "phone", "sms", "call_log"
        };
        
        return std::find(dangerous_permissions.begin(), dangerous_permissions.end(), permission)
               != dangerous_permissions.end();
    }

    std::string getAppDisplayName(const std::string& package_name) {
        auto it = app_display_names_.find(package_name);
        if (it != app_display_names_.end()) {
            return it->second;
        }
        
        // Try to get from system
        try {
            auto app_info = oaos::privacy::getApplicationInfo(package_name);
            app_display_names_[package_name] = app_info.display_name;
            return app_info.display_name;
        } catch (const std::exception&) {
            return package_name; // Fallback to package name
        }
    }
};

// Data structures for privacy management
struct AppPermissionInfo {
    std::string package_name;
    std::string app_name;
    std::string icon_path;
    std::vector<PermissionInfo> permissions;
};

struct PermissionInfo {
    std::string name;
    std::string description;
    bool granted;
    bool dangerous;
};

struct DataAccessEvent {
    std::string package_name;
    std::string app_name;
    std::string permission;
    std::string data_type;
    int64_t timestamp;
    int access_count;
};

struct AppAccessSummary {
    std::string package_name;
    std::string app_name;
    int access_count;
};

struct PrivacyDashboardData {
    int total_access_events;
    int location_accesses;
    int camera_accesses;
    int microphone_accesses;
    int contacts_accesses;
    std::vector<AppAccessSummary> most_active_apps;
};

} // namespace settings
} // namespace oaos