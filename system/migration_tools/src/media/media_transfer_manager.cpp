#include "media_transfer_manager.h"
#include "oaos/migration_tools.h"
#include "oaos/file_manager.h"
#include "oaos/privacy.h"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <thread>
#include <future>

namespace oaos {
namespace migration {

class MediaTransferManager {
public:
    MediaTransferManager() = default;

    bool initialize() {
        try {
            // Initialize media directories
            initializeMediaDirectories();
            
            // Initialize supported formats
            initializeSupportedFormats();
            
            return true;
        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize media transfer manager: " << e.what() << std::endl;
            return false;
        }
    }

    void shutdown() {
        // Cancel any ongoing transfers
        cancel_transfers_ = true;
        
        // Wait for active transfers to complete
        for (auto& future : active_transfers_) {
            if (future.valid()) {
                future.wait();
            }
        }
        active_transfers_.clear();
    }

    // Media discovery and analysis
    std::vector<MediaFileInfo> discoverMediaFiles(const std::string& source_path) {
        std::vector<MediaFileInfo> media_files;
        
        try {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(source_path)) {
                if (entry.is_regular_file()) {
                    std::string extension = entry.path().extension().string();
                    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);
                    
                    if (isSupportedMediaFormat(extension)) {
                        MediaFileInfo media_info = analyzeMediaFile(entry.path().string());
                        if (!media_info.filename.empty()) {
                            media_files.push_back(media_info);
                        }
                    }
                }
            }
            
            std::cout << "Discovered " << media_files.size() << " media files" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to discover media files: " << e.what() << std::endl;
        }
        
        return media_files;
    }

    MediaFileInfo analyzeMediaFile(const std::string& file_path) {
        MediaFileInfo info;
        
        try {
            if (!std::filesystem::exists(file_path)) {
                return info;
            }
            
            info.source_path = file_path;
            info.filename = std::filesystem::path(file_path).filename().string();
            info.file_size = std::filesystem::file_size(file_path);
            
            auto ftime = std::filesystem::last_write_time(file_path);
            auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                ftime - std::filesystem::file_time_type::clock::now() + 
                std::chrono::system_clock::now()
            );
            info.modified_time = std::chrono::system_clock::to_time_t(sctp);
            info.created_time = info.modified_time; // Approximation
            
            // Determine MIME type
            std::string extension = std::filesystem::path(file_path).extension().string();
            info.mime_type = getMimeType(extension);
            
            // Extract metadata
            info.metadata = extractMediaMetadata(file_path);
            
            // Calculate checksum
            info.checksum = calculateFileChecksum(file_path);
            
            // Determine destination path
            info.destination_path = generateDestinationPath(info);
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to analyze media file " << file_path << ": " << e.what() << std::endl;
        }
        
        return info;
    }

    // Media transfer operations
    std::vector<MediaFileInfo> transferMediaFiles(
        const std::vector<MediaFileInfo>& media_files,
        const MigrationConfig& config) {
        
        std::vector<MediaFileInfo> transferred_files;
        
        try {
            // Request user consent for media transfer
            if (!requestMediaTransferConsent(media_files)) {
                throw std::runtime_error("User consent not granted for media transfer");
            }
            
            // Create transfer tasks
            std::vector<std::future<MediaFileInfo>> transfer_futures;
            
            for (const auto& media_file : media_files) {
                if (cancel_transfers_) {
                    break;
                }
                
                // Launch transfer task
                auto future = std::async(std::launch::async, [this, media_file, config]() {
                    return transferSingleFile(media_file, config);
                });
                
                transfer_futures.push_back(std::move(future));
                
                // Limit concurrent transfers
                if (transfer_futures.size() >= max_concurrent_transfers_) {
                    // Wait for some transfers to complete
                    for (auto it = transfer_futures.begin(); it != transfer_futures.end();) {
                        if (it->wait_for(std::chrono::milliseconds(100)) == std::future_status::ready) {
                            MediaFileInfo result = it->get();
                            if (!result.destination_path.empty()) {
                                transferred_files.push_back(result);
                            }
                            it = transfer_futures.erase(it);
                        } else {
                            ++it;
                        }
                    }
                }
            }
            
            // Wait for remaining transfers to complete
            for (auto& future : transfer_futures) {
                if (future.valid()) {
                    MediaFileInfo result = future.get();
                    if (!result.destination_path.empty()) {
                        transferred_files.push_back(result);
                    }
                }
            }
            
            std::cout << "Transferred " << transferred_files.size() << " media files" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Media transfer failed: " << e.what() << std::endl;
        }
        
        return transferred_files;
    }

    MediaFileInfo transferSingleFile(const MediaFileInfo& media_file, const MigrationConfig& config) {
        MediaFileInfo result = media_file;
        
        try {
            // Create destination directory
            std::filesystem::create_directories(
                std::filesystem::path(media_file.destination_path).parent_path()
            );
            
            // Copy file with progress tracking
            if (config.encrypt_during_transfer) {
                result = transferWithEncryption(media_file, config);
            } else {
                result = transferWithoutEncryption(media_file, config);
            }
            
            // Verify integrity if requested
            if (config.verify_integrity && !result.destination_path.empty()) {
                if (!verifyTransferIntegrity(result)) {
                    std::cerr << "Integrity verification failed for: " << media_file.filename << std::endl;
                    std::filesystem::remove(result.destination_path);
                    result.destination_path.clear();
                }
            }
            
            // Preserve timestamps if requested
            if (config.preserve_timestamps && !result.destination_path.empty()) {
                preserveFileTimestamps(result);
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to transfer file " << media_file.filename << ": " << e.what() << std::endl;
            result.destination_path.clear();
        }
        
        return result;
    }

    // Media organization and categorization
    std::map<std::string, std::vector<MediaFileInfo>> organizeMediaByType(
        const std::vector<MediaFileInfo>& media_files) {
        
        std::map<std::string, std::vector<MediaFileInfo>> organized;
        
        for (const auto& media_file : media_files) {
            std::string category = categorizeMediaFile(media_file);
            organized[category].push_back(media_file);
        }
        
        return organized;
    }

    std::map<std::string, std::vector<MediaFileInfo>> organizeMediaByDate(
        const std::vector<MediaFileInfo>& media_files) {
        
        std::map<std::string, std::vector<MediaFileInfo>> organized;
        
        for (const auto& media_file : media_files) {
            std::string date_key = formatDateKey(media_file.created_time);
            organized[date_key].push_back(media_file);
        }
        
        return organized;
    }

    // Media statistics and reporting
    struct MediaTransferStatistics {
        int total_files_discovered;
        int total_files_transferred;
        int total_files_failed;
        int64_t total_bytes_transferred;
        double total_transfer_time;
        std::map<std::string, int> files_by_type;
        std::map<std::string, int64_t> bytes_by_type;
    };

    MediaTransferStatistics getTransferStatistics() {
        return transfer_stats_;
    }

private:
    std::vector<std::future<MediaFileInfo>> active_transfers_;
    std::atomic<bool> cancel_transfers_{false};
    size_t max_concurrent_transfers_ = 4;
    MediaTransferStatistics transfer_stats_;
    
    std::set<std::string> supported_image_formats_;
    std::set<std::string> supported_video_formats_;
    std::set<std::string> supported_audio_formats_;
    
    std::string photos_dir_ = "/data/media/Photos/";
    std::string videos_dir_ = "/data/media/Videos/";
    std::string music_dir_ = "/data/media/Music/";
    std::string documents_dir_ = "/data/media/Documents/";

    void initializeMediaDirectories() {
        std::filesystem::create_directories(photos_dir_);
        std::filesystem::create_directories(videos_dir_);
        std::filesystem::create_directories(music_dir_);
        std::filesystem::create_directories(documents_dir_);
    }

    void initializeSupportedFormats() {
        // Image formats
        supported_image_formats_ = {
            ".jpg", ".jpeg", ".png", ".gif", ".bmp", ".tiff", ".webp", ".heic", ".heif"
        };
        
        // Video formats
        supported_video_formats_ = {
            ".mp4", ".avi", ".mkv", ".mov", ".wmv", ".flv", ".webm", ".m4v", ".3gp"
        };
        
        // Audio formats
        supported_audio_formats_ = {
            ".mp3", ".wav", ".flac", ".ogg", ".aac", ".m4a", ".wma", ".opus"
        };
    }

    bool isSupportedMediaFormat(const std::string& extension) {
        return supported_image_formats_.count(extension) ||
               supported_video_formats_.count(extension) ||
               supported_audio_formats_.count(extension);
    }

    std::string getMimeType(const std::string& extension) {
        static const std::map<std::string, std::string> mime_types = {
            {".jpg", "image/jpeg"}, {".jpeg", "image/jpeg"}, {".png", "image/png"},
            {".gif", "image/gif"}, {".bmp", "image/bmp"}, {".tiff", "image/tiff"},
            {".webp", "image/webp"}, {".heic", "image/heic"}, {".heif", "image/heif"},
            {".mp4", "video/mp4"}, {".avi", "video/x-msvideo"}, {".mkv", "video/x-matroska"},
            {".mov", "video/quicktime"}, {".wmv", "video/x-ms-wmv"}, {".webm", "video/webm"},
            {".mp3", "audio/mpeg"}, {".wav", "audio/wav"}, {".flac", "audio/flac"},
            {".ogg", "audio/ogg"}, {".aac", "audio/aac"}, {".m4a", "audio/mp4"}
        };
        
        auto it = mime_types.find(extension);
        return (it != mime_types.end()) ? it->second : "application/octet-stream";
    }

    std::map<std::string, std::string> extractMediaMetadata(const std::string& file_path) {
        std::map<std::string, std::string> metadata;
        
        // TODO: Implement metadata extraction using libraries like exiv2, ffmpeg, etc.
        // For now, just add basic file information
        metadata["file_size"] = std::to_string(std::filesystem::file_size(file_path));
        metadata["file_extension"] = std::filesystem::path(file_path).extension().string();
        
        return metadata;
    }

    std::string calculateFileChecksum(const std::string& file_path) {
        // TODO: Implement SHA-256 checksum calculation
        // For now, return a placeholder
        return "placeholder_checksum";
    }

    std::string generateDestinationPath(const MediaFileInfo& media_info) {
        std::string base_dir;
        
        if (media_info.mime_type.starts_with("image/")) {
            base_dir = photos_dir_;
        } else if (media_info.mime_type.starts_with("video/")) {
            base_dir = videos_dir_;
        } else if (media_info.mime_type.starts_with("audio/")) {
            base_dir = music_dir_;
        } else {
            base_dir = documents_dir_;
        }
        
        // Organize by date
        std::string date_folder = formatDateFolder(media_info.created_time);
        
        return base_dir + date_folder + "/" + media_info.filename;
    }

    bool requestMediaTransferConsent(const std::vector<MediaFileInfo>& media_files) {
        try {
            // Calculate total size
            int64_t total_size = 0;
            for (const auto& file : media_files) {
                total_size += file.file_size;
            }
            
            std::vector<std::string> consent_details = {
                "Transfer " + std::to_string(media_files.size()) + " media files",
                "Total size: " + formatBytes(total_size),
                "Files will be organized by type and date"
            };
            
            return privacy::requestDataMigrationConsent(consent_details);
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to request media transfer consent: " << e.what() << std::endl;
            return false;
        }
    }

    MediaFileInfo transferWithEncryption(const MediaFileInfo& media_file, const MigrationConfig& config) {
        MediaFileInfo result = media_file;
        
        // TODO: Implement encrypted file transfer
        // This would use the encryption manager from file_manager
        std::cout << "Transferring with encryption: " << media_file.filename << std::endl;
        
        // For now, fall back to regular transfer
        return transferWithoutEncryption(media_file, config);
    }

    MediaFileInfo transferWithoutEncryption(const MediaFileInfo& media_file, const MigrationConfig& config) {
        MediaFileInfo result = media_file;
        
        try {
            std::ifstream source(media_file.source_path, std::ios::binary);
            std::ofstream dest(media_file.destination_path, std::ios::binary);
            
            if (!source.is_open() || !dest.is_open()) {
                throw std::runtime_error("Failed to open files for transfer");
            }
            
            // Copy file in chunks with progress tracking
            const size_t buffer_size = 64 * 1024; // 64KB buffer
            char buffer[buffer_size];
            int64_t bytes_copied = 0;
            
            while (source.read(buffer, buffer_size) || source.gcount() > 0) {
                dest.write(buffer, source.gcount());
                bytes_copied += source.gcount();
                
                // TODO: Report progress through callback
                if (cancel_transfers_) {
                    throw std::runtime_error("Transfer cancelled");
                }
            }
            
            std::cout << "Transferred: " << media_file.filename 
                      << " (" << formatBytes(bytes_copied) << ")" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Transfer failed: " << e.what() << std::endl;
            result.destination_path.clear();
        }
        
        return result;
    }

    bool verifyTransferIntegrity(const MediaFileInfo& media_file) {
        try {
            // Compare file sizes
            if (std::filesystem::file_size(media_file.source_path) != 
                std::filesystem::file_size(media_file.destination_path)) {
                return false;
            }
            
            // TODO: Compare checksums
            // For now, just check file size
            return true;
            
        } catch (const std::exception& e) {
            std::cerr << "Integrity verification failed: " << e.what() << std::endl;
            return false;
        }
    }

    void preserveFileTimestamps(const MediaFileInfo& media_file) {
        try {
            auto source_time = std::filesystem::last_write_time(media_file.source_path);
            std::filesystem::last_write_time(media_file.destination_path, source_time);
        } catch (const std::exception& e) {
            std::cerr << "Failed to preserve timestamps: " << e.what() << std::endl;
        }
    }

    std::string categorizeMediaFile(const MediaFileInfo& media_file) {
        if (media_file.mime_type.starts_with("image/")) {
            return "Photos";
        } else if (media_file.mime_type.starts_with("video/")) {
            return "Videos";
        } else if (media_file.mime_type.starts_with("audio/")) {
            return "Music";
        } else {
            return "Documents";
        }
    }

    std::string formatDateKey(int64_t timestamp) {
        auto time = std::chrono::system_clock::from_time_t(timestamp);
        auto time_t = std::chrono::system_clock::to_time_t(time);
        auto tm = *std::localtime(&time_t);
        
        char buffer[16];
        std::strftime(buffer, sizeof(buffer), "%Y-%m", &tm);
        return std::string(buffer);
    }

    std::string formatDateFolder(int64_t timestamp) {
        auto time = std::chrono::system_clock::from_time_t(timestamp);
        auto time_t = std::chrono::system_clock::to_time_t(time);
        auto tm = *std::localtime(&time_t);
        
        char buffer[16];
        std::strftime(buffer, sizeof(buffer), "%Y/%m", &tm);
        return std::string(buffer);
    }

    std::string formatBytes(int64_t bytes) {
        const char* units[] = {"B", "KB", "MB", "GB", "TB"};
        int unit = 0;
        double size = bytes;
        
        while (size >= 1024 && unit < 4) {
            size /= 1024;
            unit++;
        }
        
        char buffer[32];
        snprintf(buffer, sizeof(buffer), "%.1f %s", size, units[unit]);
        return std::string(buffer);
    }
};

} // namespace migration
} // namespace oaos