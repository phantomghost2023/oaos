#include "oaos/testing.h"
#include <iostream>
#include <string>
#include <vector>

using namespace oaos::testing;

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]\n";
    std::cout << "\nOptions:\n";
    std::cout << "  --unit                Run unit tests only\n";
    std::cout << "  --integration         Run integration tests only\n";
    std::cout << "  --performance         Run performance tests only\n";
    std::cout << "  --security            Run security tests only\n";
    std::cout << "  --system              Run system tests only\n";
    std::cout << "  --all                 Run all tests (default)\n";
    std::cout << "  --verbose             Enable verbose output\n";
    std::cout << "  --stop-on-failure     Stop on first test failure\n";
    std::cout << "  --parallel <n>        Run tests in parallel (max n threads)\n";
    std::cout << "  --output-format <fmt> Output format: xml, json, text (default: xml)\n";
    std::cout << "  --output-file <file>  Output file path\n";
    std::cout << "  --help                Show this help message\n";
}

int main(int argc, char* argv[]) {
    TestConfig config;
    std::string output_file = "test_results.xml";
    bool show_help = false;
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--unit") {
            config.run_unit_tests = true;
            config.run_integration_tests = false;
            config.run_performance_tests = false;
            config.run_security_tests = false;
            config.run_system_tests = false;
        } else if (arg == "--integration") {
            config.run_unit_tests = false;
            config.run_integration_tests = true;
            config.run_performance_tests = false;
            config.run_security_tests = false;
            config.run_system_tests = false;
        } else if (arg == "--performance") {
            config.run_unit_tests = false;
            config.run_integration_tests = false;
            config.run_performance_tests = true;
            config.run_security_tests = false;
            config.run_system_tests = false;
        } else if (arg == "--security") {
            config.run_unit_tests = false;
            config.run_integration_tests = false;
            config.run_performance_tests = false;
            config.run_security_tests = true;
            config.run_system_tests = false;
        } else if (arg == "--system") {
            config.run_unit_tests = false;
            config.run_integration_tests = false;
            config.run_performance_tests = false;
            config.run_security_tests = false;
            config.run_system_tests = true;
        } else if (arg == "--all") {
            config.run_unit_tests = true;
            config.run_integration_tests = true;
            config.run_performance_tests = true;
            config.run_security_tests = true;
            config.run_system_tests = true;
        } else if (arg == "--verbose") {
            config.verbose_output = true;
        } else if (arg == "--stop-on-failure") {
            config.stop_on_failure = true;
        } else if (arg == "--parallel" && i + 1 < argc) {
            config.max_parallel_tests = std::stoi(argv[++i]);
        } else if (arg == "--output-format" && i + 1 < argc) {
            config.output_format = argv[++i];
        } else if (arg == "--output-file" && i + 1 < argc) {
            output_file = argv[++i];
        } else if (arg == "--help") {
            show_help = true;
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            printUsage(argv[0]);
            return 1;
        }
    }
    
    if (show_help) {
        printUsage(argv[0]);
        return 0;
    }
    
    // Initialize test runner
    TestRunner runner;
    if (!runner.Initialize(config)) {
        std::cerr << "Failed to initialize test runner" << std::endl;
        return 1;
    }
    
    std::cout << "OAOS Test Suite" << std::endl;
    std::cout << "===============" << std::endl;
    
    // Run tests
    std::vector<TestResult> all_results;
    
    try {
        if (config.run_unit_tests || config.run_integration_tests || 
            config.run_performance_tests || config.run_security_tests || 
            config.run_system_tests) {
            
            all_results = runner.RunAllTests();
        } else {
            // Default: run all tests
            all_results = runner.RunAllTests();
        }
        
        // Generate summary
        int total_tests = all_results.size();
        int passed_tests = 0;
        int failed_tests = 0;
        int critical_failures = 0;
        
        for (const auto& result : all_results) {
            if (result.passed) {
                passed_tests++;
            } else {
                failed_tests++;
                if (result.severity == TestSeverity::CRITICAL) {
                    critical_failures++;
                }
            }
        }
        
        std::cout << "\nTest Summary:" << std::endl;
        std::cout << "  Total Tests: " << total_tests << std::endl;
        std::cout << "  Passed: " << passed_tests << std::endl;
        std::cout << "  Failed: " << failed_tests << std::endl;
        std::cout << "  Critical Failures: " << critical_failures << std::endl;
        
        if (config.verbose_output) {
            std::cout << "\nDetailed Results:" << std::endl;
            for (const auto& result : all_results) {
                std::cout << "  " << result.test_name << ": " 
                          << (result.passed ? "PASSED" : "FAILED") 
                          << " (" << result.duration.count() << "ms)" << std::endl;
                
                if (!result.passed && !result.error_message.empty()) {
                    std::cout << "    Error: " << result.error_message << std::endl;
                }
                
                for (const auto& warning : result.warnings) {
                    std::cout << "    Warning: " << warning << std::endl;
                }
            }
        }
        
        // Generate report
        if (!output_file.empty()) {
            if (runner.GenerateReport(all_results, config.output_format, output_file)) {
                std::cout << "\nReport generated: " << output_file << std::endl;
            } else {
                std::cerr << "Failed to generate report" << std::endl;
            }
        }
        
        runner.Shutdown();
        
        // Return appropriate exit code
        if (critical_failures > 0) {
            return 2; // Critical failures
        } else if (failed_tests > 0) {
            return 1; // Some failures
        } else {
            return 0; // All tests passed
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Test execution failed: " << e.what() << std::endl;
        runner.Shutdown();
        return 1;
    }
}