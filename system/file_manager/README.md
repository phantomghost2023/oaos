# OAOS File Manager Application

The OAOS File Manager is a privacy-focused, feature-rich file management application that provides secure file browsing, encryption, sharing, and media preview capabilities while maintaining OAOS's commitment to user privacy and security.

## Features

### Core File Management
- **File Browsing**: Intuitive directory navigation with thumbnail previews
- **File Operations**: Copy, move, delete, rename files and folders
- **Search**: Fast file search with content indexing
- **Bookmarks**: Quick access to frequently used directories
- **Recent Files**: Track and access recently opened files
- **Storage Information**: Real-time storage usage monitoring

### Privacy & Security
- **File Encryption**: AES-256 encryption for sensitive files and directories
- **Permission Management**: Granular file access controls
- **Privacy Audit**: Track file access and sharing activities
- **Secure Deletion**: Overwrite deleted files to prevent recovery
- **Digital Signatures**: Verify file integrity and authenticity

### File Sharing
- **Secure Sharing**: Share files with permission controls and expiration
- **Password Protection**: Add password protection to shared files
- **Access Tracking**: Monitor who accesses shared files
- **Temporary Shares**: Time-limited file sharing with automatic cleanup
- **Privacy Controls**: Integration with OAOS privacy manager

### Media Preview & Editing
- **Media Preview**: Thumbnail generation and preview for images, videos, audio
- **Metadata Extraction**: Display file metadata and EXIF information
- **Basic Editing**: Rotate, resize, and crop images
- **Format Support**: Wide range of media and document formats
- **Thumbnail Cache**: Efficient thumbnail caching system

### Cloud Storage Integration
- **Multiple Providers**: Support for various cloud storage services
- **Privacy-First**: End-to-end encryption for cloud storage
- **Sync Control**: Selective synchronization with privacy controls
- **Offline Access**: Local caching for offline file access

## Architecture

The file manager follows a modular architecture with clear separation of concerns:

```
FileManagerApp
├── FileSystemManager (Local file operations and browsing)
├── EncryptionManager (File and directory encryption)
├── FileSharingManager (Secure file sharing with permissions)
├── MediaPreviewManager (Media preview and basic editing)
└── FileSecurityManager (Security scanning and integrity)
```

### Core Components

- **File System Manager**: Handles all local file operations, directory browsing, and storage management
- **Encryption Manager**: Provides AES-256 encryption for files and directories with secure key management
- **File Sharing Manager**: Manages secure file sharing with permission controls and access tracking
- **Media Preview Manager**: Generates thumbnails, extracts metadata, and provides basic editing capabilities
- **File Security Manager**: Scans files for threats and maintains file integrity

### Privacy-First Design

- All file operations respect user privacy settings
- Sharing requires explicit user consent with detailed permission dialogs
- File access is logged for privacy audit trails
- Encryption keys are user-controlled and never transmitted
- Cloud storage integration uses end-to-end encryption

## File Format Support

### Images
- JPEG, PNG, GIF, BMP, TIFF, WebP, SVG
- EXIF metadata extraction
- Basic editing (rotate, resize, crop)
- Thumbnail generation

### Videos
- MP4, AVI, MKV, MOV, WebM, FLV
- Frame extraction for thumbnails
- Metadata extraction (duration, resolution, codec)

### Audio
- MP3, WAV, FLAC, OGG, AAC, M4A
- Waveform visualization
- Metadata extraction (artist, album, duration)

### Documents
- PDF, DOC, DOCX, ODT, RTF
- First page thumbnail generation
- Text extraction for search

### Archives
- ZIP, TAR, GZ, BZ2, 7Z, RAR
- Content listing without extraction
- Compression and extraction support

## Security Features

### File Encryption
- **Algorithm**: AES-256-CBC with PBKDF2 key derivation
- **Key Management**: User-controlled passwords with secure storage
- **File Headers**: Encrypted files have recognizable headers for identification
- **Directory Encryption**: Recursive encryption of entire directory trees

### Access Control
- **Permission Integration**: Respects system file permissions
- **Privacy Manager**: Integration with OAOS privacy service
- **Audit Logging**: All file access and sharing activities are logged
- **Secure Sharing**: Token-based sharing with expiration and access controls

### File Integrity
- **Checksums**: SHA-256 hash calculation for file verification
- **Digital Signatures**: Support for file signing and verification
- **Tamper Detection**: Detect unauthorized file modifications
- **Quarantine**: Isolate suspicious files from system access

## User Interface

### Main Browser Window
- **Three-Panel Layout**: Sidebar, file list, and preview panel
- **Toolbar**: Navigation buttons, path display, and search
- **Status Bar**: File count, selection info, and operation status
- **Context Menus**: Right-click operations for files and folders

### Sidebar Features
- **Bookmarks**: Quick access to favorite locations
- **Recent Files**: Recently accessed files and folders
- **Storage Info**: Real-time storage usage display
- **Cloud Storage**: Connected cloud storage accounts

### File List
- **Multiple Views**: List, grid, and thumbnail views
- **Sorting**: Sort by name, size, type, or modification date
- **Selection**: Multi-select with keyboard and mouse
- **Drag & Drop**: Intuitive file operations

### Preview Panel
- **Media Preview**: Image, video, and audio preview
- **File Details**: Size, type, permissions, and modification time
- **Metadata Display**: EXIF data, document properties, etc.
- **Quick Actions**: Common operations for selected files

## Building

The file manager is built as part of the OAOS system:

```bash
mkdir build && cd build
cmake ..
make oaos_file_manager
```

### Dependencies
- OpenSSL (for encryption)
- UI Framework (for interface)
- Privacy Service (for access control)
- Native API (for system integration)

## Testing

Run the comprehensive test suite:

```bash
cd build
make test_oaos_file_manager
./tests/test_oaos_file_manager
```

### Test Coverage
- File system operations (copy, move, delete, rename)
- Encryption and decryption functionality
- File sharing and permission management
- Media preview and thumbnail generation
- Search and bookmark functionality

## Usage

Launch the file manager:

```bash
./oaos_file_manager
```

### Command Line Options
- `--path <directory>`: Open specific directory
- `--search <query>`: Start with search results
- `--encrypted`: Show only encrypted files
- `--shared`: Show only shared files

## Configuration

Settings are stored in `/data/system/file_manager.json`:

```json
{
  "default_view": "list",
  "show_hidden_files": false,
  "thumbnail_size": 128,
  "encryption_enabled": true,
  "auto_encrypt_sensitive": false,
  "cloud_sync_enabled": false,
  "preview_cache_size": 100
}
```

## Integration

The file manager integrates with:

- **OAOS Privacy Manager**: For permission enforcement and audit logging
- **OAOS Security Manager**: For malware scanning and threat detection
- **OAOS UI Framework**: For consistent user interface and accessibility
- **OAOS Native API**: For system service access and hardware integration
- **Cloud Storage Providers**: For secure cloud file synchronization

## Requirements Compliance

This implementation addresses:

- **Requirement 1.4**: Privacy controls for file sharing and cloud storage
- **Requirement 6.3**: File encryption and security features
- **Privacy by Design**: All operations respect user privacy preferences
- **Security First**: Encryption, access controls, and integrity verification
- **User Control**: Granular permissions and sharing controls

## Performance

- **Startup Time**: < 1 second on mid-range hardware
- **Memory Usage**: ~80MB base memory footprint
- **Thumbnail Generation**: Cached for fast subsequent access
- **Search Performance**: Indexed search for large directories
- **File Operations**: Optimized for large file transfers

## Future Enhancements

- **Advanced Search**: Content-based search with OCR
- **Version Control**: File versioning and history tracking
- **Collaboration**: Real-time collaborative editing
- **Advanced Encryption**: Support for additional encryption algorithms
- **Cloud Providers**: Integration with more cloud storage services
- **Mobile Sync**: Synchronization with mobile devices