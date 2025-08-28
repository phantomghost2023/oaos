#include "oaos/testing.h"
#include "oaos/backup.h"
#include <benchmark/benchmark.h>
#include <filesystem>
#include <fstream>
#include <random>

using namespace oaos::testing;
using namespace oaos::backup;

class BackupBenchmark : public OAOSBenchmark {
protected:
    void SetUp(const ::benchmark::State& state) override {
        OAOSBenchmark::SetUp(state);
        
        // Create test backup directory
        test_backup_path_ = "/tmp/oaos_benchmark_backup";
        std::filesystem::create_directories(test_backup_path_);
        
        // Create test data directory
        test_data_path_ = "/tmp/oaos_benchmark_data";
        std::filesystem::create_directories(test_data_path_);
        
        // Create test files of various sizes
        CreateTestFiles(state.range(0));
        
        // Initialize backup manager
        backup_manager_ = std::make_unique<BackupManager>();
        backup_manager_->initialize(test_backup_path_);
    }
    
    void TearDown(const ::benchmark::State& state) override {
        if (backup_manager_) {
            backup_manager_->shutdown();
        }
        
        std::filesystem::remove_all(test_backup_path_);
        std::filesystem::remove_all(test_data_path_);
        
        OAOSBenchmark::TearDown(state);
    }
    
    void CreateTestFiles(int num_files) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> size_dist(1024, 1024 * 1024); // 1KB to 1MB
        
        for (int i = 0; i < num_files; ++i) {
            std::string filename = test_data_path_ + "/test_file_" + std::to_string(i) + ".dat";
            std::ofstream file(filename, std::ios::binary);
            
            int file_size = size_dist(gen);
            std::vector<char> data(file_size);
            std::generate(data.begin(), data.end(), [&gen]() { return gen() % 256; });
            
            file.write(data.data(), data.size());
        }
    }
    
    std::string test_backup_path_;
    std::string test_data_path_;
    std::unique_ptr<BackupManager> backup_manager_;
};

BENCHMARK_F(BackupBenchmark, BackupCreation)(benchmark::State& state) {
    for (auto _ : state) {
        BackupOptions options;
        options.encrypt = false;
        options.incremental = false;
        options.include_paths = {test_data_path_};
        options.include_system_data = false;
        options.include_user_data = false;
        options.include_app_data = false;
        
        auto start = std::chrono::high_resolution_clock::now();
        std::string backup_id = backup_manager_->createBackup(options);
        auto end = std::chrono::high_resolution_clock::now();
        
        auto elapsed_seconds = std::chrono::duration_cast<std::chrono::duration<double>>(end - start);
        state.SetIterationTime(elapsed_seconds.count());
        
        // Clean up backup for next iteration
        if (!backup_id.empty()) {
            backup_manager_->deleteBackup(backup_id);
        }
    }
    
    // Calculate throughput
    uint64_t total_size = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(test_data_path_)) {
        if (entry.is_regular_file()) {
            total_size += entry.file_size();
        }
    }
    
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations() * total_size));
}

BENCHMARK_F(BackupBenchmark, EncryptedBackupCreation)(benchmark::State& state) {
    for (auto _ : state) {
        BackupOptions options;
        options.encrypt = true;
        options.encryption_key = "benchmark_test_key_12345";
        options.incremental = false;
        options.include_paths = {test_data_path_};
        options.include_system_data = false;
        options.include_user_data = false;
        options.include_app_data = false;
        
        auto start = std::chrono::high_resolution_clock::now();
        std::string backup_id = backup_manager_->createBackup(options);
        auto end = std::chrono::high_resolution_clock::now();
        
        auto elapsed_seconds = std::chrono::duration_cast<std::chrono::duration<double>>(end - start);
        state.SetIterationTime(elapsed_seconds.count());
        
        // Clean up backup for next iteration
        if (!backup_id.empty()) {
            backup_manager_->deleteBackup(backup_id);
        }
    }
}

BENCHMARK_F(BackupBenchmark, IncrementalBackupCreation)(benchmark::State& state) {
    // Create initial backup
    BackupOptions options;
    options.encrypt = false;
    options.incremental = true;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string initial_backup = backup_manager_->createBackup(options);
    ASSERT_FALSE(initial_backup.empty());
    
    for (auto _ : state) {
        // Modify a file to trigger incremental backup
        std::string test_file = test_data_path_ + "/test_file_0.dat";
        std::ofstream file(test_file, std::ios::app);
        file << "incremental_data_" << state.iterations();
        file.close();
        
        auto start = std::chrono::high_resolution_clock::now();
        std::string backup_id = backup_manager_->createBackup(options);
        auto end = std::chrono::high_resolution_clock::now();
        
        auto elapsed_seconds = std::chrono::duration_cast<std::chrono::duration<double>>(end - start);
        state.SetIterationTime(elapsed_seconds.count());
        
        // Keep backup for next incremental
        ASSERT_FALSE(backup_id.empty());
    }
}

BENCHMARK_F(BackupBenchmark, BackupVerification)(benchmark::State& state) {
    // Create a backup to verify
    BackupOptions options;
    options.encrypt = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    ASSERT_FALSE(backup_id.empty());
    
    for (auto _ : state) {
        auto start = std::chrono::high_resolution_clock::now();
        bool verified = backup_manager_->verifyBackup(backup_id);
        auto end = std::chrono::high_resolution_clock::now();
        
        auto elapsed_seconds = std::chrono::duration_cast<std::chrono::duration<double>>(end - start);
        state.SetIterationTime(elapsed_seconds.count());
        
        ASSERT_TRUE(verified);
    }
}

BENCHMARK_F(BackupBenchmark, BackupRestore)(benchmark::State& state) {
    // Create a backup to restore
    BackupOptions options;
    options.encrypt = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    ASSERT_FALSE(backup_id.empty());
    
    for (auto _ : state) {
        std::string restore_path = "/tmp/oaos_benchmark_restore_" + std::to_string(state.iterations());
        
        RestoreOptions restore_options;
        restore_options.target_path = restore_path;
        restore_options.verify_integrity = true;
        restore_options.dry_run = true; // Use dry run for benchmark
        
        auto start = std::chrono::high_resolution_clock::now();
        bool restored = backup_manager_->restoreBackup(backup_id, restore_options);
        auto end = std::chrono::high_resolution_clock::now();
        
        auto elapsed_seconds = std::chrono::duration_cast<std::chrono::duration<double>>(end - start);
        state.SetIterationTime(elapsed_seconds.count());
        
        ASSERT_TRUE(restored);
        
        // Clean up restore directory
        std::filesystem::remove_all(restore_path);
    }
}

BENCHMARK_F(BackupBenchmark, BackupListing)(benchmark::State& state) {
    // Create multiple backups
    BackupOptions options;
    options.encrypt = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::vector<std::string> backup_ids;
    for (int i = 0; i < state.range(0); ++i) {
        std::string backup_id = backup_manager_->createBackup(options);
        if (!backup_id.empty()) {
            backup_ids.push_back(backup_id);
        }
    }
    
    for (auto _ : state) {
        auto start = std::chrono::high_resolution_clock::now();
        auto backups = backup_manager_->listBackups();
        auto end = std::chrono::high_resolution_clock::now();
        
        auto elapsed_seconds = std::chrono::duration_cast<std::chrono::duration<double>>(end - start);
        state.SetIterationTime(elapsed_seconds.count());
        
        state.SetItemsProcessed(backups.size());
    }
}

// Register benchmarks with different parameters
BENCHMARK_REGISTER_F(BackupBenchmark, BackupCreation)
    ->Arg(10)    // 10 files
    ->Arg(100)   // 100 files
    ->Arg(1000)  // 1000 files
    ->UseManualTime()
    ->Unit(benchmark::kSecond);

BENCHMARK_REGISTER_F(BackupBenchmark, EncryptedBackupCreation)
    ->Arg(10)
    ->Arg(100)
    ->UseManualTime()
    ->Unit(benchmark::kSecond);

BENCHMARK_REGISTER_F(BackupBenchmark, IncrementalBackupCreation)
    ->Arg(10)
    ->UseManualTime()
    ->Unit(benchmark::kSecond);

BENCHMARK_REGISTER_F(BackupBenchmark, BackupVerification)
    ->Arg(10)
    ->UseManualTime()
    ->Unit(benchmark::kMillisecond);

BENCHMARK_REGISTER_F(BackupBenchmark, BackupRestore)
    ->Arg(10)
    ->UseManualTime()
    ->Unit(benchmark::kSecond);

BENCHMARK_REGISTER_F(BackupBenchmark, BackupListing)
    ->Arg(1)
    ->Arg(10)
    ->Arg(100)
    ->UseManualTime()
    ->Unit(benchmark::kMicrosecond);