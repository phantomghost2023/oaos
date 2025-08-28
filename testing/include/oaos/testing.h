#pragma once

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <benchmark/benchmark.h>
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>

namespace oaos {
namespace testing {

// Test categories
enum class TestCategory {
    UNIT,
    INTEGRATION,
    PERFORMANCE,
    SECURITY,
    SYSTEM
};

// Test severity levels
enum class TestSeverity {
    LOW,
    MEDIUM,
    HIGH,
    CRITICAL
};

// Test result structure
struct TestResult {
    std::string test_name;
    TestCategory category;
    TestSeverity severity;
    bool passed;
    std::chrono::milliseconds duration;
    std::string error_message;
    std::vector<std::string> warnings;
};

// Test configuration
struct TestConfig {
    bool run_unit_tests = true;
    bool run_integration_tests = true;
    bool run_performance_tests = true;
    bool run_security_tests = true;
    bool run_system_tests = true;
    bool verbose_output = false;
    bool stop_on_failure = false;
    int max_parallel_tests = 4;
    std::string output_format = "xml"; // xml, json, text
    std::string output_file;
};

// Base test fixture class
class OAOSTestFixture : public ::testing::Test {
public:
    OAOSTestFixture();
    virtual ~OAOSTestFixture();

protected:
    void SetUp() override;
    void TearDown() override;

    // Helper methods
    void ExpectSystemServiceRunning(const std::string& service_name);
    void ExpectFileExists(const std::string& file_path);
    void ExpectPermissionGranted(const std::string& permission);
    void ExpectSecureConnection(const std::string& endpoint);
    
    // Mock system state
    void MockSystemService(const std::string& service_name, bool running = true);
    void MockFileSystem(const std::string& root_path);
    void MockNetworkConditions(bool connected = true, int latency_ms = 50);
    
    // Performance measurement
    std::chrono::milliseconds MeasureExecutionTime(std::function<void()> func);
    void ExpectPerformanceWithin(std::function<void()> func, 
                                std::chrono::milliseconds max_duration);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Test runner class
class TestRunner {
public:
    TestRunner();
    ~TestRunner();

    bool Initialize(const TestConfig& config);
    void Shutdown();

    // Run specific test categories
    std::vector<TestResult> RunUnitTests();
    std::vector<TestResult> RunIntegrationTests();
    std::vector<TestResult> RunPerformanceTests();
    std::vector<TestResult> RunSecurityTests();
    std::vector<TestResult> RunSystemTests();

    // Run all tests
    std::vector<TestResult> RunAllTests();

    // Generate reports
    bool GenerateReport(const std::vector<TestResult>& results, 
                       const std::string& format,
                       const std::string& output_file);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Performance benchmark base class
class OAOSBenchmark : public benchmark::Fixture {
public:
    void SetUp(const ::benchmark::State& state) override;
    void TearDown(const ::benchmark::State& state) override;

protected:
    // Helper methods for common benchmarks
    void BenchmarkFileIO(benchmark::State& state, const std::string& file_path);
    void BenchmarkNetworkLatency(benchmark::State& state, const std::string& endpoint);
    void BenchmarkMemoryAllocation(benchmark::State& state, size_t allocation_size);
    void BenchmarkCryptoOperation(benchmark::State& state, const std::string& algorithm);
};

// Security test utilities
class SecurityTestUtils {
public:
    // Penetration testing
    static bool TestSQLInjection(const std::string& endpoint, const std::string& payload);
    static bool TestXSSVulnerability(const std::string& endpoint, const std::string& payload);
    static bool TestBufferOverflow(const std::string& target_function, const std::vector<uint8_t>& payload);
    static bool TestPrivilegeEscalation(const std::string& target_service);
    
    // Cryptographic testing
    static bool TestEncryptionStrength(const std::string& algorithm, const std::vector<uint8_t>& key);
    static bool TestRandomNumberQuality(std::function<uint32_t()> rng_func, size_t sample_size);
    static bool TestCertificateValidation(const std::string& certificate_path);
    
    // Network security testing
    static bool TestTLSConfiguration(const std::string& endpoint);
    static bool TestFirewallRules(const std::string& target_ip, int port);
    static bool TestDNSSecurityExtensions(const std::string& domain);
    
    // System security testing
    static bool TestFilePermissions(const std::string& file_path, int expected_permissions);
    static bool TestProcessIsolation(const std::string& process_name);
    static bool TestMemoryProtection(void* memory_address, size_t size);
};

// Mock system services
class MockSystemService {
public:
    MockSystemService(const std::string& service_name);
    virtual ~MockSystemService();

    MOCK_METHOD(bool, Initialize, (), (override));
    MOCK_METHOD(void, Shutdown, (), (override));
    MOCK_METHOD(bool, IsRunning, (), (const, override));
    MOCK_METHOD(std::string, GetStatus, (), (const, override));
    MOCK_METHOD(bool, ProcessRequest, (const std::string& request), (override));

private:
    std::string service_name_;
};

// Test utilities
class TestUtils {
public:
    // File system utilities
    static std::string CreateTemporaryDirectory();
    static bool CreateTestFile(const std::string& path, const std::string& content);
    static bool DeleteTestFile(const std::string& path);
    static std::string ReadTestFile(const std::string& path);
    
    // Network utilities
    static bool IsPortOpen(const std::string& host, int port);
    static std::string SendHTTPRequest(const std::string& url, const std::string& method = "GET");
    static bool WaitForService(const std::string& service_name, std::chrono::seconds timeout);
    
    // Process utilities
    static bool IsProcessRunning(const std::string& process_name);
    static int ExecuteCommand(const std::string& command, std::string& output);
    static bool KillProcess(const std::string& process_name);
    
    // System utilities
    static uint64_t GetAvailableMemory();
    static double GetCPUUsage();
    static uint64_t GetDiskSpace(const std::string& path);
    static std::vector<std::string> GetRunningServices();
    
    // Crypto utilities
    static std::vector<uint8_t> GenerateRandomData(size_t size);
    static std::string CalculateHash(const std::vector<uint8_t>& data, const std::string& algorithm);
    static bool VerifySignature(const std::vector<uint8_t>& data, 
                               const std::vector<uint8_t>& signature,
                               const std::string& public_key);
};

// Macros for common test patterns
#define EXPECT_SERVICE_RUNNING(service_name) \
    EXPECT_TRUE(TestUtils::IsProcessRunning(service_name)) \
        << "Service " << service_name << " is not running"

#define EXPECT_FILE_EXISTS(file_path) \
    EXPECT_TRUE(std::filesystem::exists(file_path)) \
        << "File " << file_path << " does not exist"

#define EXPECT_PERFORMANCE_WITHIN(func, max_duration) \
    do { \
        auto start = std::chrono::high_resolution_clock::now(); \
        func(); \
        auto end = std::chrono::high_resolution_clock::now(); \
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start); \
        EXPECT_LE(duration, max_duration) \
            << "Performance test exceeded maximum duration: " \
            << duration.count() << "ms > " << max_duration.count() << "ms"; \
    } while(0)

#define EXPECT_SECURE_CONNECTION(endpoint) \
    EXPECT_TRUE(SecurityTestUtils::TestTLSConfiguration(endpoint)) \
        << "Insecure connection to " << endpoint

#define BENCHMARK_OAOS(name) \
    BENCHMARK_F(OAOSBenchmark, name)

} // namespace testing
} // namespace oaos