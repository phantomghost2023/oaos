# OAOS Backup System

A comprehensive backup and restore system for the Open Android OS, providing encrypted, incremental backups with deduplication and cloud storage support.

## Features

### Core Functionality

- **Encrypted Backups**: AES-256 encryption with user-controlled keys
- **Incremental Backups**: Only backup changed files to save space and time
- **Deduplication**: Eliminate duplicate files across backups
- **Integrity Verification**: Checksum-based verification of backup integrity
- **Cloud Storage**: Support for various cloud providers (S3, WebDAV, HTTP)
- **Automatic Scheduling**: Schedule regular backups
- **Selective Restore**: Restore specific files or directories

### Security Features

- User-controlled encryption keys
- PBKDF2 key derivation from passwords
- Secure random salt generation
- Privacy-focused cloud integration
- No data collection or telemetry

### Performance Features

- Multi-threaded operations
- Efficient file deduplication
- Compressed storage
- Progress tracking and cancellation
- Memory-efficient streaming

## Architecture

The backup system consists of several key components:

- **BackupManager**: Main interface for backup operations
- **BackupEngine**: Handles backup creation and file processing
- **RestoreEngine**: Manages backup restoration
- **BackupEncryption**: Provides AES-256 encryption/decryption
- **IncrementalBackup**: Tracks file changes for incremental backups
- **DedupEngine**: Manages file deduplication
- **IntegrityChecker**: Verifies backup integrity
- **CloudBackupClient**: Handles cloud storage operations

## Usage

### Command Line Tools

#### Creating a Backup

```bash
# Basic backup
backup_tool create --backup-path /data/backups

# Encrypted backup
backup_tool create --encrypt --key "my_secure_password"

# Incremental backup with custom paths
backup_tool create --incremental --include /home/user --exclude "*.tmp"

# System-only backup
backup_tool create --no-user --no-apps
```

#### Listing Backups

```bash
backup_tool list --backup-path /data/backups
```

#### Verifying Backup Integrity

```bash
backup_tool verify --backup-id backup_20241201_143022_a1b2c3d4
```

#### Restoring a Backup

```bash
# Full restore
restore_tool backup_20241201_143022_a1b2c3d4 --key "my_secure_password"

# Selective restore
restore_tool backup_20241201_143022_a1b2c3d4 --selective /home/user/documents

# Dry run (show what would be restored)
restore_tool backup_20241201_143022_a1b2c3d4 --dry-run
```

### Programmatic API

```cpp
#include "oaos/backup.h"

using namespace oaos::backup;

// Initialize backup manager
BackupManager manager;
manager.initialize("/data/backups");

// Create backup options
BackupOptions options;
options.encrypt = true;
options.encryption_key = "user_password";
options.incremental = true;
options.include_paths = {"/home/user", "/etc"};
options.exclude_patterns = {"*.tmp", "cache/*"};

// Create backup with progress callback
auto progress_cb = [](const std::string& op, uint64_t current, uint64_t total) {
    std::cout << op << ": " << (current * 100 / total) << "%" << std::endl;
};

std::string backup_id = manager.createBackup(options, progress_cb);

// List available backups
auto backups = manager.listBackups();
for (const auto& backup : backups) {
    std::cout << "Backup: " << backup.backup_id
              << " Size: " << backup.size_bytes << " bytes" << std::endl;
}

// Restore backup
RestoreOptions restore_opts;
restore_opts.encryption_key = "user_password";
restore_opts.target_path = "/tmp/restore";
restore_opts.verify_integrity = true;

manager.restoreBackup(backup_id, restore_opts, progress_cb);

manager.shutdown();
```

## Configuration

### Backup Options

| Option                 | Description                  | Default                  |
| ---------------------- | ---------------------------- | ------------------------ |
| `encrypt`              | Enable AES-256 encryption    | `true`                   |
| `encryption_key`       | Encryption key or password   | Required if encrypt=true |
| `incremental`          | Enable incremental backups   | `true`                   |
| `compress`             | Enable compression           | `true`                   |
| `enable_deduplication` | Enable file deduplication    | `true`                   |
| `include_paths`        | Additional paths to include  | `[]`                     |
| `exclude_patterns`     | Patterns to exclude          | `[]`                     |
| `include_system_data`  | Include system configuration | `true`                   |
| `include_user_data`    | Include user data            | `true`                   |
| `include_app_data`     | Include application data     | `true`                   |

### Cloud Backup Configuration

```cpp
CloudBackupConfig cloud_config;
cloud_config.provider_name = "s3";
cloud_config.endpoint_url = "https://s3.amazonaws.com";
cloud_config.access_key = "your_access_key";
cloud_config.secret_key = "your_secret_key";
cloud_config.bucket_name = "my-backup-bucket";
cloud_config.encrypt_in_transit = true;
cloud_config.encrypt_at_rest = true;

// Upload backup to cloud
manager.uploadBackupToCloud(backup_id, cloud_config);
```

## File Locations

- **Backup Storage**: `/data/backups/` (configurable)
- **Metadata**: `/data/backups/metadata/`
- **Deduplication Store**: `/data/backups/dedup/`
- **Incremental Metadata**: `/data/backups/incremental_metadata/`

## Security Considerations

1. **Encryption Keys**: Store encryption keys securely, preferably in hardware security modules
2. **Cloud Storage**: Use encrypted connections and verify cloud provider security
3. **File Permissions**: Ensure backup directories have appropriate access controls
4. **Key Derivation**: Uses PBKDF2 with 100,000 iterations for password-based keys
5. **Random Generation**: Uses cryptographically secure random number generation

## Performance Tips

1. **Incremental Backups**: Use incremental backups for regular backups to save time and space
2. **Deduplication**: Enable deduplication when backing up similar data sets
3. **Exclude Patterns**: Exclude temporary files and caches to reduce backup size
4. **Compression**: Enable compression for text-heavy data
5. **Parallel Operations**: The system automatically uses multiple threads for better performance

## Troubleshooting

### Common Issues

1. **Permission Denied**: Ensure backup process has read access to source files
2. **Insufficient Space**: Check available disk space in backup location
3. **Encryption Errors**: Verify encryption key is correct and accessible
4. **Network Issues**: Check network connectivity for cloud backups
5. **Corrupted Backups**: Use integrity verification to detect corruption

### Debug Mode

Enable debug logging by setting the log callback:

```cpp
auto log_cb = [](const std::string& level, const std::string& message) {
    std::cout << "[" << level << "] " << message << std::endl;
};

manager.createBackup(options, nullptr, log_cb);
```

## Building

The backup system is built as part of the OAOS build system:

```bash
cd system/backup
mkdir build && cd build
cmake ..
make -j$(nproc)
make test
```

### Dependencies

- OpenSSL (for encryption)
- jsoncpp (for metadata)
- libcurl (for cloud storage)
- CMake 3.16+
- C++17 compiler

## Contributing

When contributing to the backup system:

1. Ensure all tests pass
2. Add tests for new functionality
3. Follow the existing code style
4. Update documentation
5. Consider security implications
6. Test with various file types and sizes

## License

This backup system is part of the Open Android OS project and is licensed under the GPL v3 license.
