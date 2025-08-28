# OAOS Comprehensive Test Suite

A comprehensive testing framework for the Open Android OS, providing unit tests, integration tests, performance benchmarks, security testing, and system validation.

## Overview

The OAOS test suite is designed to ensure the reliability, security, and performance of all system components. It includes:

- **Unit Tests**: Test individual components and functions in isolation
- **Integration Tests**: Test interactions between system components
- **Performance Tests**: Benchmark system performance and identify bottlenecks
- **Security Tests**: Automated penetration testing and security validation
- **System Tests**: End-to-end testing of complete system functionality

## Architecture

### Test Framework Components

- **TestRunner**: Main test execution engine with parallel execution support
- **OAOSTestFixture**: Base test fixture with system mocking capabilities
- **SecurityTestUtils**: Automated security testing utilities
- **OAOSBenchmark**: Performance benchmarking framework
- **TestUtils**: Common utilities for file system, network, and system operations

### Test Categories

1. **Unit Tests** (`unit_tests/`)
   - Test individual system services and APIs
   - Mock external dependencies
   - Fast execution with isolated test environment

2. **Integration Tests** (`integration_tests/`)
   - Test service interactions and IPC communication
   - Validate data flow between components
   - Test Android app compatibility

3. **Performance Tests** (`performance_tests/`)
   - Benchmark critical system operations
   - Memory usage and CPU performance testing
   - I/O and network performance validation

4. **Security Tests** (`security_tests/`)
   - Automated penetration testing
   - Cryptographic strength validation
   - Access control and privilege testing

5. **System Tests** (`system_tests/`)
   - End-to-end system functionality
   - User workflow validation
   - Hardware abstraction layer testing

## Building and Running

### Prerequisites

- CMake 3.16 or later
- C++17 compatible compiler
- Google Test and Google Benchmark (automatically downloaded)
- OpenSSL development libraries
- libcurl development libraries

### Building

```bash
cd testing
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### Running Tests

#### Run All Tests
```bash
./oaos_test_runner
```

#### Run Specific Test Categories
```bash
# Unit tests only
./oaos_test_runner --unit

# Integration tests only
./oaos_test_runner --integration

# Performance benchmarks
./oaos_benchmark_runner

# Security tests
./oaos_security_test_runner
```

#### Advanced Options
```bash
# Verbose output with detailed results
./oaos_test_runner --verbose

# Stop on first failure
./oaos_test_runner --stop-on-failure

# Parallel execution
./oaos_test_runner --parallel 8

# Generate JSON report
./oaos_test_runner --output-format json --output-file results.json
```

## Test Configuration

### Environment Variables

- `OAOS_TEST_MODE=1`: Enable test mode in system services
- `OAOS_TEST_DATA_DIR`: Directory for test data files
- `OAOS_LOG_DIR`: Directory for test logs

### Configuration Files

Tests can be configured through JSON configuration files:

```json
{
  "test_config": {
    "run_unit_tests": true,
    "run_integration_tests": true,
    "run_performance_tests": true,
    "run_security_tests": true,
    "verbose_output": false,
    "stop_on_failure": false,
    "max_parallel_tests": 4,
    "output_format": "xml"
  }
}
```

## Writing Tests

### Unit Tests

```cpp
#include "oaos/testing.h"
#include "oaos/your_component.h"

class UnitYourComponentTest : public OAOSTestFixture {
protected:
    void SetUp() override {
        OAOSTestFixture::SetUp();
        component_ = std::make_unique<YourComponent>();
    }
    
    std::unique_ptr<YourComponent> component_;
};

TEST_F(UnitYourComponentTest, BasicFunctionality) {
    EXPECT_TRUE(component_->initialize());
    EXPECT_EQ(component_->getValue(), 42);
}

TEST_F(UnitYourComponentTest, ErrorHandling) {
    EXPECT_FALSE(component_->processInvalidInput(""));
}
```

### Integration Tests

```cpp
class IntegrationServiceTest : public OAOSTestFixture {
protected:
    void SetUp() override {
        OAOSTestFixture::SetUp();
        MockSystemService("service_a", true);
        MockSystemService("service_b", true);
    }
};

TEST_F(IntegrationServiceTest, ServiceCommunication) {
    EXPECT_SERVICE_RUNNING("service_a");
    EXPECT_SERVICE_RUNNING("service_b");
    
    // Test IPC communication between services
    EXPECT_TRUE(TestServiceInteraction("service_a", "service_b"));
}
```

### Performance Tests

```cpp
class ComponentBenchmark : public OAOSBenchmark {
protected:
    void SetUp(const ::benchmark::State& state) override {
        OAOSBenchmark::SetUp(state);
        component_ = std::make_unique<YourComponent>();
    }
    
    std::unique_ptr<YourComponent> component_;
};

BENCHMARK_F(ComponentBenchmark, ProcessingSpeed)(benchmark::State& state) {
    for (auto _ : state) {
        component_->processData(test_data_);
    }
    state.SetBytesProcessed(state.iterations() * test_data_.size());
}
```

### Security Tests

```cpp
TEST_F(SecurityComponentTest, InputValidation) {
    // Test SQL injection resistance
    EXPECT_FALSE(SecurityTestUtils::TestSQLInjection(
        "http://localhost/api/endpoint", 
        "'; DROP TABLE users; --"
    ));
    
    // Test XSS resistance
    EXPECT_FALSE(SecurityTestUtils::TestXSSVulnerability(
        "http://localhost/search",
        "<script>alert('XSS')</script>"
    ));
}

TEST_F(SecurityComponentTest, CryptographicStrength) {
    std::vector<uint8_t> key = GenerateTestKey();
    EXPECT_TRUE(SecurityTestUtils::TestEncryptionStrength("AES-256", key));
}
```

## Test Utilities

### File System Testing
```cpp
// Create temporary test files
std::string temp_dir = TestUtils::CreateTemporaryDirectory();
EXPECT_TRUE(TestUtils::CreateTestFile(temp_dir + "/test.txt", "content"));

// Verify file operations
EXPECT_FILE_EXISTS(temp_dir + "/test.txt");
EXPECT_EQ(TestUtils::ReadTestFile(temp_dir + "/test.txt"), "content");
```

### Network Testing
```cpp
// Test network connectivity
EXPECT_TRUE(TestUtils::IsPortOpen("localhost", 8080));

// Test HTTP requests
std::string response = TestUtils::SendHTTPRequest("http://localhost/api/status");
EXPECT_FALSE(response.empty());
```

### System Testing
```cpp
// Test system resources
uint64_t memory = TestUtils::GetAvailableMemory();
EXPECT_GT(memory, 100 * 1024 * 1024); // At least 100MB

// Test process management
EXPECT_TRUE(TestUtils::IsProcessRunning("privacy_manager"));
```

## Performance Benchmarking

### Benchmark Categories

1. **System Services**: Service startup time, IPC latency
2. **File Operations**: Read/write throughput, encryption speed
3. **Crypto Operations**: Encryption/decryption performance
4. **Network Operations**: Connection establishment, data transfer
5. **UI Rendering**: Frame rate, rendering latency
6. **Backup Operations**: Backup creation, restoration speed

### Performance Targets

- **Service Startup**: < 2 seconds for critical services
- **File I/O**: > 100 MB/s for sequential operations
- **Encryption**: > 50 MB/s for AES-256 encryption
- **UI Rendering**: 60 FPS for smooth animations
- **Backup Creation**: > 10 MB/s for unencrypted backups

## Security Testing

### Automated Security Tests

1. **Penetration Testing**
   - SQL injection detection
   - Cross-site scripting (XSS) testing
   - Buffer overflow detection
   - Privilege escalation testing

2. **Cryptographic Testing**
   - Encryption strength validation
   - Random number quality testing
   - Certificate validation
   - Key derivation function testing

3. **Network Security**
   - TLS configuration testing
   - Firewall rule validation
   - DNS security extensions
   - Man-in-the-middle attack resistance

4. **System Security**
   - File permission validation
   - Process isolation testing
   - Memory protection verification
   - Access control enforcement

### Security Test Reports

Security tests generate detailed reports including:
- Vulnerability severity levels
- Affected components
- Remediation recommendations
- Compliance status

## Continuous Integration

### CI Pipeline Integration

The test suite integrates with CI/CD pipelines:

```yaml
# Example GitHub Actions workflow
- name: Run OAOS Tests
  run: |
    cd testing/build
    ./oaos_test_runner --all --output-format xml --output-file test-results.xml
    ./oaos_benchmark_runner --benchmark_format=json --benchmark_out=benchmark-results.json
    ./oaos_security_test_runner --output security-report.json
```

### Test Result Analysis

- **Unit Test Coverage**: Minimum 80% code coverage required
- **Performance Regression**: Automatic detection of performance degradation
- **Security Compliance**: Automated security policy compliance checking
- **Integration Validation**: Cross-component compatibility verification

## Troubleshooting

### Common Issues

1. **Test Environment Setup**
   ```bash
   # Ensure test directories exist
   mkdir -p /tmp/oaos_tests/{data,logs}
   
   # Set proper permissions
   chmod 755 /tmp/oaos_tests
   ```

2. **Missing Dependencies**
   ```bash
   # Install required packages
   sudo apt-get install libssl-dev libcurl4-openssl-dev
   ```

3. **Permission Issues**
   ```bash
   # Run tests with appropriate privileges
   sudo ./oaos_test_runner --system
   ```

### Debug Mode

Enable debug mode for detailed test execution information:

```bash
export OAOS_TEST_DEBUG=1
./oaos_test_runner --verbose
```

## Contributing

### Adding New Tests

1. Create test files in appropriate category directory
2. Follow naming convention: `test_component_name.cpp`
3. Include comprehensive test coverage
4. Add performance benchmarks for critical paths
5. Include security tests for user-facing components

### Test Guidelines

- **Isolation**: Tests should not depend on external services
- **Repeatability**: Tests should produce consistent results
- **Performance**: Unit tests should complete in < 1 second
- **Coverage**: Aim for > 80% code coverage
- **Documentation**: Include clear test descriptions and comments

## Reporting Issues

When reporting test failures:

1. Include full test output with `--verbose` flag
2. Provide system information (OS, architecture, dependencies)
3. Include steps to reproduce the issue
4. Attach generated test reports

## License

The OAOS test suite is part of the Open Android OS project and is licensed under the GPL v3 license.