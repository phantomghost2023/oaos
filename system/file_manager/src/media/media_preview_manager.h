#pragma once

#include "oaos/file_manager.h"
#include <string>
#include <vector>
#include <map>
#include <set>

namespace oaos {
namespace file_manager {

/**
 * Media preview and basic editing manager
 */
class MediaPreviewManager {
public:
    MediaPreviewManager();
    ~MediaPreviewManager() = default;

    // Lifecycle
    bool initialize();
    void shutdown();

    // Media type detection
    MediaType detectMediaType(const std::string& file_path);

    // Preview generation
    MediaPreviewInfo generatePreview(const std::string& file_path);
    std::string generateThumbnail(const std::string& file_path, int width = 256, int height = 256);

    // Metadata extraction
    std::map<std::string, std::string> extractMetadata(const std::string& file_path);

    // Basic editing capabilities
    bool canEdit(const std::string& file_path);
    std::vector<std::string> getSupportedOperations(const std::string& file_path);

    // Basic image editing
    bool rotateImage(const std::string& file_path, int degrees);
    bool resizeImage(const std::string& file_path, int width, int height);
    bool cropImage(const std::string& file_path, int x, int y, int width, int height);

    // Cache management
    void clearPreviewCache();
    void clearThumbnailCache();

private:
    std::set<std::string> image_extensions_;
    std::set<std::string> video_extensions_;
    std::set<std::string> audio_extensions_;
    std::set<std::string> document_extensions_;
    std::set<std::string> archive_extensions_;
    std::set<std::string> text_extensions_;
    std::set<MediaType> editable_types_;
    std::map<MediaType, std::vector<std::string>> supported_operations_;
    
    std::map<std::string, MediaPreviewInfo> preview_cache_;
    std::map<std::string, std::string> thumbnail_cache_;
    std::string thumbnail_cache_dir_;

    void initializeSupportedFormats();
    void initializeThumbnailCache();
    void cleanupThumbnailCache();

    MediaPreviewInfo generateImagePreview(const std::string& file_path);
    MediaPreviewInfo generateVideoPreview(const std::string& file_path);
    MediaPreviewInfo generateAudioPreview(const std::string& file_path);
    MediaPreviewInfo generateDocumentPreview(const std::string& file_path);
    MediaPreviewInfo generateTextPreview(const std::string& file_path);
    MediaPreviewInfo generateGenericPreview(const std::string& file_path);

    std::string generateThumbnailPath(const std::string& file_path, int width, int height);
    bool generateImageThumbnail(const std::string& file_path, const std::string& thumbnail_path, 
                               int width, int height);
    bool generateVideoThumbnail(const std::string& file_path, const std::string& thumbnail_path, 
                               int width, int height);
    bool generateDocumentThumbnail(const std::string& file_path, const std::string& thumbnail_path, 
                                  int width, int height);
    bool generateGenericThumbnail(const std::string& file_path, const std::string& thumbnail_path, 
                                 int width, int height);

    void extractImageMetadata(const std::string& file_path, std::map<std::string, std::string>& metadata);
    void extractVideoMetadata(const std::string& file_path, std::map<std::string, std::string>& metadata);
    void extractAudioMetadata(const std::string& file_path, std::map<std::string, std::string>& metadata);
    void extractDocumentMetadata(const std::string& file_path, std::map<std::string, std::string>& metadata);

    std::string getMediaTypeString(MediaType type);
};

} // namespace file_manager
} // namespace oaos