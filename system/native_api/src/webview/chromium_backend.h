#ifndef OAOS_CHROMIUM_BACKEND_H
#define OAOS_CHROMIUM_BACKEND_H

#include "oaos/webview.h"
#include <string>
#include <functional>
#include <memory>

namespace oaos {
namespace webview {

// Chromium event types
enum class ChromiumEventType {
    PAGE_STARTED,
    PAGE_FINISHED,
    PAGE_ERROR,
    RESOURCE_LOAD_ERROR,
    JAVASCRIPT_ALERT,
    JAVASCRIPT_CONFIRM,
    DOWNLOAD_START,
    PERMISSION_REQUEST
};

// Chromium event structure
struct ChromiumEvent {
    ChromiumEventType type;
    std::string url;
    std::string message;
    int error_code = 0;
    void* extra_data = nullptr;
};

// Forward declarations
class ChromiumView;

class ChromiumBackend {
public:
    ChromiumBackend();
    ~ChromiumBackend();

    int initialize(const webview_config_t* config);
    void cleanup();
    native_api_result_t updateConfig(const webview_config_t* config);

    ChromiumView* createView(uint32_t width, uint32_t height);
    void destroyView(ChromiumView* view);

    // Global settings
    native_api_result_t setUserAgent(const std::string& user_agent);
    native_api_result_t setCacheDirectory(const std::string& cache_dir);
    native_api_result_t setCacheSize(uint32_t size_mb);

private:
    struct ChromiumData;
    std::unique_ptr<ChromiumData> data_;

    int initializeChromium();
    void cleanupChromium();
};

class ChromiumView {
public:
    ChromiumView(ChromiumBackend* backend, uint32_t width, uint32_t height);
    ~ChromiumView();

    native_api_result_t initialize();
    void cleanup();

    // Navigation
    native_api_result_t loadUrl(const std::string& url);
    native_api_result_t loadHtml(const std::string& html, const std::string& base_url);
    native_api_result_t reload();
    native_api_result_t goBack();
    native_api_result_t goForward();
    native_api_result_t stopLoading();

    // JavaScript
    native_api_result_t executeJavaScript(const std::string& script,
                                         webview_javascript_callback_t callback,
                                         void* user_data);

    // State queries
    bool canGoBack() const;
    bool canGoForward() const;
    bool isLoading() const;
    std::string getCurrentUrl() const;
    std::string getTitle() const;

    // Privacy and cache
    native_api_result_t clearCache();
    native_api_result_t clearCookies();
    native_api_result_t clearHistory();
    native_api_result_t setPrivacyMode(bool enabled);

    // View management
    native_api_result_t resize(uint32_t width, uint32_t height);

    // Event handling
    void setEventCallback(std::function<void(const ChromiumEvent&)> callback);

private:
    struct ChromiumViewData;
    std::unique_ptr<ChromiumViewData> data_;

    ChromiumBackend* backend_;
    uint32_t width_, height_;
    std::function<void(const ChromiumEvent&)> event_callback_;

    void handleChromiumEvent(ChromiumEventType type, const std::string& url = "", 
                           const std::string& message = "", int error_code = 0);
};

} // namespace webview
} // namespace oaos

#endif // OAOS_CHROMIUM_BACKEND_H