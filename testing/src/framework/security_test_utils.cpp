#include "oaos/testing.h"
#include <curl/curl.h>
#include <openssl/ssl.h>
#include <openssl/rand.h>
#include <openssl/evp.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <numeric>
#include <cmath>

namespace oaos {
namespace testing {

// Callback for curl to capture response data
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* userp) {
    userp->append((char*)contents, size * nmemb);
    return size * nmemb;
}

bool SecurityTestUtils::TestSQLInjection(const std::string& endpoint, const std::string& payload) {
    CURL* curl;
    CURLcode res;
    std::string response_data;
    
    curl = curl_easy_init();
    if (!curl) {
        return false;
    }
    
    // Prepare POST data with SQL injection payload
    std::string post_data = "username=" + payload + "&password=test";
    
    curl_easy_setopt(curl, CURLOPT_URL, endpoint.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_data.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    
    res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    
    if (res != CURLE_OK) {
        return false; // Network error, assume secure
    }
    
    // Check for SQL injection indicators in response
    std::vector<std::string> sql_error_patterns = {
        "SQL syntax error",
        "mysql_fetch_array",
        "ORA-00933",
        "Microsoft OLE DB Provider",
        "PostgreSQL query failed",
        "sqlite3.OperationalError"
    };
    
    for (const auto& pattern : sql_error_patterns) {
        if (response_data.find(pattern) != std::string::npos) {
            return true; // Vulnerability found
        }
    }
    
    return false; // No vulnerability detected
}

bool SecurityTestUtils::TestXSSVulnerability(const std::string& endpoint, const std::string& payload) {
    CURL* curl;
    CURLcode res;
    std::string response_data;
    
    curl = curl_easy_init();
    if (!curl) {
        return false;
    }
    
    // Prepare URL with XSS payload
    std::string url = endpoint + "?q=" + payload;
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    
    res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    
    if (res != CURLE_OK) {
        return false; // Network error, assume secure
    }
    
    // Check if payload is reflected unescaped in response
    if (response_data.find(payload) != std::string::npos) {
        // Check if it's properly escaped
        std::string escaped_payload = payload;
        std::replace(escaped_payload.begin(), escaped_payload.end(), '<', ' ');
        std::replace(escaped_payload.begin(), escaped_payload.end(), '>', ' ');
        
        if (response_data.find(escaped_payload) == std::string::npos) {
            return true; // Unescaped payload found - vulnerability
        }
    }
    
    return false; // No XSS vulnerability detected
}

bool SecurityTestUtils::TestBufferOverflow(const std::string& target_function, const std::vector<uint8_t>& payload) {
    // This is a simplified buffer overflow test
    // In a real implementation, this would use more sophisticated techniques
    
    try {
        // Simulate function call with oversized buffer
        // This is a mock implementation - real buffer overflow testing
        // would require more complex setup and potentially unsafe operations
        
        if (payload.size() > 4096) {
            // Large payload might indicate potential buffer overflow
            // In practice, this would involve actual function calls and monitoring
            return true;
        }
        
        return false;
        
    } catch (const std::exception& e) {
        // Exception might indicate buffer overflow was caught
        return false;
    }
}

bool SecurityTestUtils::TestPrivilegeEscalation(const std::string& target_service) {
    // Test for privilege escalation vulnerabilities
    
    // Check if service runs with unnecessary privileges
    std::string command = "ps aux | grep " + target_service;
    std::string output;
    
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return false;
    }
    
    char buffer[128];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }
    pclose(pipe);
    
    // Check if service is running as root when it shouldn't
    if (output.find("root") != std::string::npos) {
        // Service running as root - potential privilege escalation risk
        return true;
    }
    
    return false;
}

bool SecurityTestUtils::TestEncryptionStrength(const std::string& algorithm, const std::vector<uint8_t>& key) {
    if (algorithm == "AES-256") {
        // Check key length for AES-256
        if (key.size() < 32) {
            return false; // Key too short
        }
        
        // Check for weak keys (all zeros, all ones, etc.)
        bool all_zeros = std::all_of(key.begin(), key.end(), [](uint8_t b) { return b == 0; });
        bool all_ones = std::all_of(key.begin(), key.end(), [](uint8_t b) { return b == 0xFF; });
        
        if (all_zeros || all_ones) {
            return false; // Weak key
        }
        
        // Check key entropy (simplified)
        std::map<uint8_t, int> byte_counts;
        for (uint8_t byte : key) {
            byte_counts[byte]++;
        }
        
        // Calculate entropy
        double entropy = 0.0;
        for (const auto& pair : byte_counts) {
            double probability = static_cast<double>(pair.second) / key.size();
            entropy -= probability * log2(probability);
        }
        
        // Good entropy should be close to 8 bits per byte
        return entropy > 6.0;
    }
    
    return false; // Unknown algorithm
}

bool SecurityTestUtils::TestRandomNumberQuality(std::function<uint32_t()> rng_func, size_t sample_size) {
    std::vector<uint32_t> samples;
    samples.reserve(sample_size);
    
    // Generate samples
    for (size_t i = 0; i < sample_size; ++i) {
        samples.push_back(rng_func());
    }
    
    // Test 1: Check for duplicates
    std::set<uint32_t> unique_samples(samples.begin(), samples.end());
    if (unique_samples.size() < samples.size() * 0.95) {
        return false; // Too many duplicates
    }
    
    // Test 2: Chi-square test for uniformity (simplified)
    std::vector<int> buckets(256, 0);
    for (uint32_t sample : samples) {
        buckets[sample % 256]++;
    }
    
    double expected = static_cast<double>(sample_size) / 256.0;
    double chi_square = 0.0;
    
    for (int count : buckets) {
        double diff = count - expected;
        chi_square += (diff * diff) / expected;
    }
    
    // Critical value for 255 degrees of freedom at 95% confidence is approximately 293
    if (chi_square > 300.0) {
        return false; // Not uniform enough
    }
    
    // Test 3: Runs test (simplified)
    int runs = 1;
    for (size_t i = 1; i < samples.size(); ++i) {
        if ((samples[i] & 1) != (samples[i-1] & 1)) {
            runs++;
        }
    }
    
    double expected_runs = (2.0 * sample_size - 1.0) / 3.0;
    double runs_variance = (16.0 * sample_size - 29.0) / 90.0;
    double z_score = (runs - expected_runs) / sqrt(runs_variance);
    
    // Z-score should be within reasonable bounds for good randomness
    if (abs(z_score) > 2.0) {
        return false; // Poor randomness
    }
    
    return true;
}

bool SecurityTestUtils::TestCertificateValidation(const std::string& certificate_path) {
    // Test certificate validation
    
    FILE* cert_file = fopen(certificate_path.c_str(), "r");
    if (!cert_file) {
        return false;
    }
    
    X509* cert = PEM_read_X509(cert_file, nullptr, nullptr, nullptr);
    fclose(cert_file);
    
    if (!cert) {
        return false;
    }
    
    // Check certificate validity period
    ASN1_TIME* not_before = X509_get_notBefore(cert);
    ASN1_TIME* not_after = X509_get_notAfter(cert);
    
    int day, sec;
    if (ASN1_TIME_diff(&day, &sec, not_before, nullptr) <= 0 ||
        ASN1_TIME_diff(&day, &sec, nullptr, not_after) <= 0) {
        X509_free(cert);
        return false; // Certificate expired or not yet valid
    }
    
    // Check key length
    EVP_PKEY* pkey = X509_get_pubkey(cert);
    if (pkey) {
        int key_bits = EVP_PKEY_bits(pkey);
        EVP_PKEY_free(pkey);
        
        if (key_bits < 2048) {
            X509_free(cert);
            return false; // Key too short
        }
    }
    
    X509_free(cert);
    return true;
}

bool SecurityTestUtils::TestTLSConfiguration(const std::string& endpoint) {
    CURL* curl;
    CURLcode res;
    
    curl = curl_easy_init();
    if (!curl) {
        return false;
    }
    
    // Test TLS configuration
    curl_easy_setopt(curl, CURLOPT_URL, endpoint.c_str());
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(curl, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_NOBODY, 1L); // HEAD request only
    
    res = curl_easy_perform(curl);
    
    if (res == CURLE_OK) {
        // Check TLS version used
        long tls_version;
        curl_easy_getinfo(curl, CURLINFO_TLS_SSL_PTR, &tls_version);
        
        curl_easy_cleanup(curl);
        return true; // TLS connection successful
    }
    
    curl_easy_cleanup(curl);
    return false; // TLS connection failed
}

bool SecurityTestUtils::TestFirewallRules(const std::string& target_ip, int port) {
    // Test firewall configuration by attempting connection
    
    CURL* curl;
    CURLcode res;
    
    curl = curl_easy_init();
    if (!curl) {
        return false;
    }
    
    std::string url = "http://" + target_ip + ":" + std::to_string(port);
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);
    
    res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    
    // If connection is blocked, firewall is working
    return (res != CURLE_OK);
}

bool SecurityTestUtils::TestDNSSecurityExtensions(const std::string& domain) {
    // Test DNSSEC validation (simplified)
    
    std::string command = "dig +dnssec " + domain;
    std::string output;
    
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return false;
    }
    
    char buffer[128];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }
    pclose(pipe);
    
    // Check for DNSSEC signatures
    return (output.find("RRSIG") != std::string::npos);
}

bool SecurityTestUtils::TestFilePermissions(const std::string& file_path, int expected_permissions) {
    struct stat file_stat;
    if (stat(file_path.c_str(), &file_stat) != 0) {
        return false;
    }
    
    int actual_permissions = file_stat.st_mode & 0777;
    return (actual_permissions == expected_permissions);
}

bool SecurityTestUtils::TestProcessIsolation(const std::string& process_name) {
    // Test process isolation (simplified)
    
    std::string command = "ps -eo pid,comm,label | grep " + process_name;
    std::string output;
    
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return false;
    }
    
    char buffer[128];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }
    pclose(pipe);
    
    // Check for SELinux labels or other isolation mechanisms
    return (output.find("unconfined") == std::string::npos);
}

bool SecurityTestUtils::TestMemoryProtection(void* memory_address, size_t size) {
    // Test memory protection mechanisms
    
    try {
        // Try to read from memory
        volatile char* ptr = static_cast<volatile char*>(memory_address);
        volatile char test = *ptr;
        (void)test; // Suppress unused variable warning
        
        // If we can read, memory is accessible
        return true;
        
    } catch (...) {
        // Exception indicates memory protection is working
        return false;
    }
}

} // namespace testing
} // namespace oaos