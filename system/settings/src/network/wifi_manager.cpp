#include "wifi_manager.h"
#include "oaos/hal.h"
#include <iostream>
#include <vector>
#include <map>

namespace oaos {
namespace settings {

class NetworkManager {
public:
    NetworkManager() = default;

    bool initialize() {
        try {
            // Initialize HAL network interfaces
            if (!oaos::hal::network::initialize()) {
                std::cerr << "Failed to initialize network HAL" << std::endl;
                return false;
            }

            loadNetworkConfiguration();
            return true;

        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize network manager: " << e.what() << std::endl;
            return false;
        }
    }

    void shutdown() {
        oaos::hal::network::shutdown();
    }

    // Wi-Fi management
    bool setWifiEnabled(bool enabled) {
        try {
            return oaos::hal::network::setWifiEnabled(enabled);
        } catch (const std::exception& e) {
            std::cerr << "Failed to set Wi-Fi state: " << e.what() << std::endl;
            return false;
        }
    }

    bool isWifiEnabled() {
        return oaos::hal::network::isWifiEnabled();
    }

    std::vector<WifiNetwork> scanWifiNetworks() {
        std::vector<WifiNetwork> networks;
        
        try {
            auto scan_results = oaos::hal::network::scanWifiNetworks();
            
            for (const auto& result : scan_results) {
                WifiNetwork network;
                network.ssid = result.ssid;
                network.bssid = result.bssid;
                network.signal_strength = result.signal_strength;
                network.security_type = mapSecurityType(result.security);
                network.frequency = result.frequency;
                network.connected = result.connected;
                networks.push_back(network);
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to scan Wi-Fi networks: " << e.what() << std::endl;
        }
        
        return networks;
    }

    bool connectToWifi(const std::string& ssid, const std::string& password) {
        try {
            return oaos::hal::network::connectWifi(ssid, password);
        } catch (const std::exception& e) {
            std::cerr << "Failed to connect to Wi-Fi: " << e.what() << std::endl;
            return false;
        }
    }

    bool disconnectWifi() {
        try {
            return oaos::hal::network::disconnectWifi();
        } catch (const std::exception& e) {
            std::cerr << "Failed to disconnect Wi-Fi: " << e.what() << std::endl;
            return false;
        }
    }

    WifiConnectionInfo getCurrentWifiConnection() {
        WifiConnectionInfo info;
        
        try {
            auto connection = oaos::hal::network::getCurrentWifiConnection();
            info.ssid = connection.ssid;
            info.bssid = connection.bssid;
            info.ip_address = connection.ip_address;
            info.signal_strength = connection.signal_strength;
            info.link_speed = connection.link_speed;
            info.connected = connection.connected;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to get Wi-Fi connection info: " << e.what() << std::endl;
            info.connected = false;
        }
        
        return info;
    }

    // Mobile data management
    bool setMobileDataEnabled(bool enabled) {
        try {
            return oaos::hal::network::setMobileDataEnabled(enabled);
        } catch (const std::exception& e) {
            std::cerr << "Failed to set mobile data state: " << e.what() << std::endl;
            return false;
        }
    }

    bool isMobileDataEnabled() {
        return oaos::hal::network::isMobileDataEnabled();
    }

    MobileDataInfo getMobileDataInfo() {
        MobileDataInfo info;
        
        try {
            auto data_info = oaos::hal::network::getMobileDataInfo();
            info.carrier_name = data_info.carrier_name;
            info.network_type = data_info.network_type;
            info.signal_strength = data_info.signal_strength;
            info.data_usage_mb = data_info.data_usage_mb;
            info.connected = data_info.connected;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to get mobile data info: " << e.what() << std::endl;
            info.connected = false;
        }
        
        return info;
    }

    // VPN management
    bool setVpnEnabled(bool enabled) {
        try {
            if (enabled) {
                return startVpn();
            } else {
                return stopVpn();
            }
        } catch (const std::exception& e) {
            std::cerr << "Failed to set VPN state: " << e.what() << std::endl;
            return false;
        }
    }

    bool isVpnEnabled() {
        return oaos::hal::network::isVpnConnected();
    }

    std::vector<VpnProfile> getVpnProfiles() {
        std::vector<VpnProfile> profiles;
        
        try {
            auto vpn_profiles = oaos::hal::network::getVpnProfiles();
            
            for (const auto& profile : vpn_profiles) {
                VpnProfile vpn;
                vpn.name = profile.name;
                vpn.server = profile.server;
                vpn.protocol = profile.protocol;
                vpn.connected = profile.connected;
                profiles.push_back(vpn);
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to get VPN profiles: " << e.what() << std::endl;
        }
        
        return profiles;
    }

    bool connectVpn(const std::string& profile_name) {
        try {
            return oaos::hal::network::connectVpn(profile_name);
        } catch (const std::exception& e) {
            std::cerr << "Failed to connect VPN: " << e.what() << std::endl;
            return false;
        }
    }

    // DNS settings
    bool setDnsOverHttpsEnabled(bool enabled) {
        try {
            return oaos::hal::network::setDnsOverHttps(enabled);
        } catch (const std::exception& e) {
            std::cerr << "Failed to set DNS over HTTPS: " << e.what() << std::endl;
            return false;
        }
    }

    bool isDnsOverHttpsEnabled() {
        return oaos::hal::network::isDnsOverHttpsEnabled();
    }

    std::vector<std::string> getDnsServers() {
        try {
            return oaos::hal::network::getDnsServers();
        } catch (const std::exception& e) {
            std::cerr << "Failed to get DNS servers: " << e.what() << std::endl;
            return {};
        }
    }

    bool setDnsServers(const std::vector<std::string>& servers) {
        try {
            return oaos::hal::network::setDnsServers(servers);
        } catch (const std::exception& e) {
            std::cerr << "Failed to set DNS servers: " << e.what() << std::endl;
            return false;
        }
    }

private:
    std::map<std::string, std::string> network_config_;

    void loadNetworkConfiguration() {
        // Load network configuration from system
        try {
            network_config_ = oaos::hal::network::getNetworkConfiguration();
        } catch (const std::exception& e) {
            std::cerr << "Failed to load network configuration: " << e.what() << std::endl;
        }
    }

    std::string mapSecurityType(const std::string& hal_security) {
        if (hal_security == "WPA2") return "WPA2";
        if (hal_security == "WPA3") return "WPA3";
        if (hal_security == "WEP") return "WEP";
        if (hal_security == "OPEN") return "Open";
        return "Unknown";
    }

    bool startVpn() {
        // Start VPN with default profile or last used profile
        auto profiles = getVpnProfiles();
        if (!profiles.empty()) {
            return connectVpn(profiles[0].name);
        }
        return false;
    }

    bool stopVpn() {
        return oaos::hal::network::disconnectVpn();
    }
};

// Data structures for network management
struct WifiNetwork {
    std::string ssid;
    std::string bssid;
    int signal_strength;
    std::string security_type;
    int frequency;
    bool connected;
};

struct WifiConnectionInfo {
    std::string ssid;
    std::string bssid;
    std::string ip_address;
    int signal_strength;
    int link_speed;
    bool connected;
};

struct MobileDataInfo {
    std::string carrier_name;
    std::string network_type;
    int signal_strength;
    int data_usage_mb;
    bool connected;
};

struct VpnProfile {
    std::string name;
    std::string server;
    std::string protocol;
    bool connected;
};

} // namespace settings
} // namespace oaos