#include "oaos/webview.h"
#include "chromium_backend.h"
#include <memory>
#include <unordered_map>
#include <mutex>
#include <iostream>
#include <cstring>

namespace oaos {
namespace webview {

class WebViewEngine {
public:
    WebViewEngine() = default;
    ~WebViewEngine() = default;

    native_api_result_t initialize(const webview_config_t* config) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (initialized_) {
            return NATIVE_API_SUCCESS;
        }

        try {
            // Initialize Chromium backend
            chromium_backend_ = std::make_unique<ChromiumBackend>();
            if (chromium_backend_->initialize(config) != 0) {
                std::cerr << "Failed to initialize Chromium backend" << std::endl;
                return NATIVE_API_ERROR_SERVICE_UNAVAILABLE;
            }

            if (config) {
                config_ = *config;
            } else {
                // Set default configuration
                setDefaultConfig();
            }

            initialized_ = true;
            return NATIVE_API_SUCCESS;
        } catch (const std::exception& e) {
            std::cerr << "WebView engine initialization failed: " << e.what() << std::endl;
            return NATIVE_API_ERROR_UNKNOWN;
        }
    }

    void cleanup() {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (!initialized_) {
            return;
        }

        // Cleanup all instances
        instances_.clear();

        // Cleanup Chromium backend
        if (chromium_backend_) {
            chromium_backend_->cleanup();
            chromium_backend_.reset();
        }

        initialized_ = false;
    }

    native_api_result_t setConfig(const webview_config_t* config) {
        if (!config) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        config_ = *config;

        if (chromium_backend_) {
            return chromium_backend_->updateConfig(config);
        }

        return NATIVE_API_SUCCESS;
    }

    native_api_result_t createInstance(uint32_t width, uint32_t height, WebViewInstance** instance) {
        if (!instance) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        
        if (!initialized_) {
            return NATIVE_API_ERROR_NOT_INITIALIZED;
        }

        try {
            auto webview_instance = std::make_unique<WebViewInstance>(this, width, height);
            if (webview_instance->initialize() != NATIVE_API_SUCCESS) {
                return NATIVE_API_ERROR_SERVICE_UNAVAILABLE;
            }

            *instance = webview_instance.get();
            instances_[*instance] = std::move(webview_instance);
            
            return NATIVE_API_SUCCESS;
        } catch (const std::exception& e) {
            std::cerr << "Failed to create WebView instance: " << e.what() << std::endl;
            return NATIVE_API_ERROR_UNKNOWN;
        }
    }

    void destroyInstance(WebViewInstance* instance) {
        if (!instance) {
            return;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        instances_.erase(instance);
    }

    ChromiumBackend* getChromiumBackend() const {
        return chromium_backend_.get();
    }

    const webview_config_t& getConfig() const {
        return config_;
    }

private:
    std::mutex mutex_;
    bool initialized_ = false;
    webview_config_t config_;
    std::unique_ptr<ChromiumBackend> chromium_backend_;
    std::unordered_map<WebViewInstance*, std::unique_ptr<WebViewInstance>> instances_;

    void setDefaultConfig() {
        config_.javascript_enabled = true;
        config_.local_storage_enabled = true;
        config_.cookies_enabled = true;
        config_.images_enabled = true;
        config_.plugins_enabled = false;
        config_.privacy_mode = false;
        strcpy(config_.user_agent, "OAOS WebView/1.0 (Chromium-based)");
        strcpy(config_.cache_directory, "/data/webview/cache");
        config_.cache_size_mb = 100;
    }
};

class WebViewInstance {
public:
    WebViewInstance(WebViewEngine* engine, uint32_t width, uint32_t height)
        : engine_(engine), width_(width), height_(height), event_callback_(nullptr), event_user_data_(nullptr) {
    }

    ~WebViewInstance() {
        cleanup();
    }

    native_api_result_t initialize() {
        try {
            // Initialize Chromium view
            chromium_view_ = engine_->getChromiumBackend()->createView(width_, height_);
            if (!chromium_view_) {
                return NATIVE_API_ERROR_SERVICE_UNAVAILABLE;
            }

            // Set up event handlers
            chromium_view_->setEventCallback([this](const ChromiumEvent& event) {
                handleChromiumEvent(event);
            });

            return NATIVE_API_SUCCESS;
        } catch (const std::exception& e) {
            std::cerr << "WebView instance initialization failed: " << e.what() << std::endl;
            return NATIVE_API_ERROR_UNKNOWN;
        }
    }

    void cleanup() {
        if (chromium_view_) {
            engine_->getChromiumBackend()->destroyView(chromium_view_);
            chromium_view_ = nullptr;
        }
    }

    native_api_result_t resize(uint32_t width, uint32_t height) {
        width_ = width;
        height_ = height;
        
        if (chromium_view_) {
            return chromium_view_->resize(width, height);
        }
        
        return NATIVE_API_SUCCESS;
    }

    native_api_result_t loadUrl(const char* url) {
        if (!url || !chromium_view_) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        return chromium_view_->loadUrl(url);
    }

    native_api_result_t loadHtml(const char* html, const char* base_url) {
        if (!html || !chromium_view_) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        return chromium_view_->loadHtml(html, base_url);
    }

    native_api_result_t reload() {
        if (!chromium_view_) {
            return NATIVE_API_ERROR_NOT_INITIALIZED;
        }

        return chromium_view_->reload();
    }

    native_api_result_t goBack() {
        if (!chromium_view_) {
            return NATIVE_API_ERROR_NOT_INITIALIZED;
        }

        return chromium_view_->goBack();
    }

    native_api_result_t goForward() {
        if (!chromium_view_) {
            return NATIVE_API_ERROR_NOT_INITIALIZED;
        }

        return chromium_view_->goForward();
    }

    native_api_result_t stopLoading() {
        if (!chromium_view_) {
            return NATIVE_API_ERROR_NOT_INITIALIZED;
        }

        return chromium_view_->stopLoading();
    }

    native_api_result_t executeJavaScript(const char* script,
                                         webview_javascript_callback_t callback,
                                         void* user_data) {
        if (!script || !chromium_view_) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        return chromium_view_->executeJavaScript(script, callback, user_data);
    }

    void setEventCallback(webview_event_callback_t callback, void* user_data) {
        event_callback_ = callback;
        event_user_data_ = user_data;
    }

    native_api_result_t canGoBack(bool* can_go_back) {
        if (!can_go_back || !chromium_view_) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        *can_go_back = chromium_view_->canGoBack();
        return NATIVE_API_SUCCESS;
    }

    native_api_result_t canGoForward(bool* can_go_forward) {
        if (!can_go_forward || !chromium_view_) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        *can_go_forward = chromium_view_->canGoForward();
        return NATIVE_API_SUCCESS;
    }

    native_api_result_t isLoading(bool* is_loading) {
        if (!is_loading || !chromium_view_) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        *is_loading = chromium_view_->isLoading();
        return NATIVE_API_SUCCESS;
    }

    native_api_result_t getUrl(char* url_buffer, size_t buffer_size) {
        if (!url_buffer || buffer_size == 0 || !chromium_view_) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        std::string url = chromium_view_->getCurrentUrl();
        if (url.length() >= buffer_size) {
            return NATIVE_API_ERROR_OUT_OF_MEMORY;
        }

        strcpy(url_buffer, url.c_str());
        return NATIVE_API_SUCCESS;
    }

    native_api_result_t getTitle(char* title_buffer, size_t buffer_size) {
        if (!title_buffer || buffer_size == 0 || !chromium_view_) {
            return NATIVE_API_ERROR_INVALID_PARAM;
        }

        std::string title = chromium_view_->getTitle();
        if (title.length() >= buffer_size) {
            return NATIVE_API_ERROR_OUT_OF_MEMORY;
        }

        strcpy(title_buffer, title.c_str());
        return NATIVE_API_SUCCESS;
    }

    native_api_result_t clearCache() {
        if (!chromium_view_) {
            return NATIVE_API_ERROR_NOT_INITIALIZED;
        }

        return chromium_view_->clearCache();
    }

    native_api_result_t clearCookies() {
        if (!chromium_view_) {
            return NATIVE_API_ERROR_NOT_INITIALIZED;
        }

        return chromium_view_->clearCookies();
    }

    native_api_result_t clearHistory() {
        if (!chromium_view_) {
            return NATIVE_API_ERROR_NOT_INITIALIZED;
        }

        return chromium_view_->clearHistory();
    }

    native_api_result_t setPrivacyMode(bool enabled) {
        if (!chromium_view_) {
            return NATIVE_API_ERROR_NOT_INITIALIZED;
        }

        return chromium_view_->setPrivacyMode(enabled);
    }

private:
    WebViewEngine* engine_;
    uint32_t width_, height_;
    ChromiumView* chromium_view_ = nullptr;
    webview_event_callback_t event_callback_;
    void* event_user_data_;

    void handleChromiumEvent(const ChromiumEvent& chromium_event) {
        if (!event_callback_) {
            return;
        }

        webview_event_t event = {};
        event.instance = reinterpret_cast<webview_instance_t*>(this);
        
        // Convert Chromium event to WebView event
        switch (chromium_event.type) {
            case ChromiumEventType::PAGE_STARTED:
                event.type = WEBVIEW_EVENT_PAGE_STARTED;
                break;
            case ChromiumEventType::PAGE_FINISHED:
                event.type = WEBVIEW_EVENT_PAGE_FINISHED;
                break;
            case ChromiumEventType::PAGE_ERROR:
                event.type = WEBVIEW_EVENT_PAGE_ERROR;
                event.error_code = chromium_event.error_code;
                break;
            case ChromiumEventType::RESOURCE_LOAD_ERROR:
                event.type = WEBVIEW_EVENT_RESOURCE_LOAD_ERROR;
                event.error_code = chromium_event.error_code;
                break;
            case ChromiumEventType::JAVASCRIPT_ALERT:
                event.type = WEBVIEW_EVENT_JAVASCRIPT_ALERT;
                break;
            case ChromiumEventType::DOWNLOAD_START:
                event.type = WEBVIEW_EVENT_DOWNLOAD_START;
                break;
        }

        if (!chromium_event.url.empty()) {
            strncpy(event.url, chromium_event.url.c_str(), sizeof(event.url) - 1);
        }
        
        if (!chromium_event.message.empty()) {
            strncpy(event.message, chromium_event.message.c_str(), sizeof(event.message) - 1);
        }

        event_callback_(&event, event_user_data_);
    }
};

} // namespace webview
} // namespace oaos

// C API implementation
extern "C" {

static std::unordered_map<webview_engine_t*, std::unique_ptr<oaos::webview::WebViewEngine>> engines;
static std::unordered_map<webview_instance_t*, oaos::webview::WebViewInstance*> instances;
static std::mutex api_mutex;

native_api_result_t webview_engine_init(const webview_config_t* config, webview_engine_t** engine) {
    if (!engine) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    std::lock_guard<std::mutex> lock(api_mutex);

    try {
        auto webview_engine = std::make_unique<oaos::webview::WebViewEngine>();
        native_api_result_t result = webview_engine->initialize(config);
        
        if (result != NATIVE_API_SUCCESS) {
            return result;
        }

        webview_engine_t* handle = reinterpret_cast<webview_engine_t*>(webview_engine.get());
        engines[handle] = std::move(webview_engine);
        *engine = handle;
        
        return NATIVE_API_SUCCESS;
    } catch (const std::exception& e) {
        std::cerr << "WebView engine initialization failed: " << e.what() << std::endl;
        return NATIVE_API_ERROR_UNKNOWN;
    }
}

void webview_engine_cleanup(webview_engine_t* engine) {
    if (!engine) {
        return;
    }

    std::lock_guard<std::mutex> lock(api_mutex);
    
    auto it = engines.find(engine);
    if (it != engines.end()) {
        it->second->cleanup();
        engines.erase(it);
    }
}

native_api_result_t webview_engine_set_config(webview_engine_t* engine, const webview_config_t* config) {
    if (!engine || !config) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    std::lock_guard<std::mutex> lock(api_mutex);
    
    auto it = engines.find(engine);
    if (it == engines.end()) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return it->second->setConfig(config);
}

native_api_result_t webview_create_instance(webview_engine_t* engine, 
                                           uint32_t width, 
                                           uint32_t height,
                                           webview_instance_t** instance) {
    if (!engine || !instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    std::lock_guard<std::mutex> lock(api_mutex);
    
    auto engine_it = engines.find(engine);
    if (engine_it == engines.end()) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    oaos::webview::WebViewInstance* webview_instance = nullptr;
    native_api_result_t result = engine_it->second->createInstance(width, height, &webview_instance);
    
    if (result == NATIVE_API_SUCCESS && webview_instance) {
        webview_instance_t* handle = reinterpret_cast<webview_instance_t*>(webview_instance);
        instances[handle] = webview_instance;
        *instance = handle;
    }

    return result;
}

void webview_destroy_instance(webview_instance_t* instance) {
    if (!instance) {
        return;
    }

    std::lock_guard<std::mutex> lock(api_mutex);
    instances.erase(instance);
}

// Helper function to get WebView instance
static oaos::webview::WebViewInstance* getWebViewInstance(webview_instance_t* instance) {
    if (!instance) {
        return nullptr;
    }
    
    auto it = instances.find(instance);
    return (it != instances.end()) ? it->second : nullptr;
}

native_api_result_t webview_resize(webview_instance_t* instance, uint32_t width, uint32_t height) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->resize(width, height);
}

native_api_result_t webview_load_url(webview_instance_t* instance, const char* url) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->loadUrl(url);
}

native_api_result_t webview_load_html(webview_instance_t* instance, const char* html, const char* base_url) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->loadHtml(html, base_url);
}

native_api_result_t webview_reload(webview_instance_t* instance) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->reload();
}

native_api_result_t webview_go_back(webview_instance_t* instance) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->goBack();
}

native_api_result_t webview_go_forward(webview_instance_t* instance) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->goForward();
}

native_api_result_t webview_stop_loading(webview_instance_t* instance) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->stopLoading();
}

native_api_result_t webview_execute_javascript(webview_instance_t* instance, 
                                              const char* script,
                                              webview_javascript_callback_t callback,
                                              void* user_data) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->executeJavaScript(script, callback, user_data);
}

native_api_result_t webview_set_event_callback(webview_instance_t* instance,
                                               webview_event_callback_t callback,
                                               void* user_data) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    webview_instance->setEventCallback(callback, user_data);
    return NATIVE_API_SUCCESS;
}

native_api_result_t webview_can_go_back(webview_instance_t* instance, bool* can_go_back) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->canGoBack(can_go_back);
}

native_api_result_t webview_can_go_forward(webview_instance_t* instance, bool* can_go_forward) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->canGoForward(can_go_forward);
}

native_api_result_t webview_is_loading(webview_instance_t* instance, bool* is_loading) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->isLoading(is_loading);
}

native_api_result_t webview_get_url(webview_instance_t* instance, char* url_buffer, size_t buffer_size) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->getUrl(url_buffer, buffer_size);
}

native_api_result_t webview_get_title(webview_instance_t* instance, char* title_buffer, size_t buffer_size) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->getTitle(title_buffer, buffer_size);
}

native_api_result_t webview_clear_cache(webview_instance_t* instance) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->clearCache();
}

native_api_result_t webview_clear_cookies(webview_instance_t* instance) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->clearCookies();
}

native_api_result_t webview_clear_history(webview_instance_t* instance) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->clearHistory();
}

native_api_result_t webview_set_privacy_mode(webview_instance_t* instance, bool enabled) {
    auto* webview_instance = getWebViewInstance(instance);
    if (!webview_instance) {
        return NATIVE_API_ERROR_INVALID_PARAM;
    }

    return webview_instance->setPrivacyMode(enabled);
}

// Placeholder implementations for remaining functions
native_api_result_t webview_add_content_filter(webview_instance_t* instance, const char* filter_rule) {
    (void)instance; (void)filter_rule;
    return NATIVE_API_SUCCESS; // Placeholder
}

native_api_result_t webview_remove_content_filter(webview_instance_t* instance, const char* filter_rule) {
    (void)instance; (void)filter_rule;
    return NATIVE_API_SUCCESS; // Placeholder
}

native_api_result_t webview_clear_content_filters(webview_instance_t* instance) {
    (void)instance;
    return NATIVE_API_SUCCESS; // Placeholder
}

native_api_result_t webview_set_download_directory(webview_instance_t* instance, const char* directory) {
    (void)instance; (void)directory;
    return NATIVE_API_SUCCESS; // Placeholder
}

native_api_result_t webview_get_download_directory(webview_instance_t* instance, char* directory_buffer, size_t buffer_size) {
    (void)instance; (void)directory_buffer; (void)buffer_size;
    return NATIVE_API_SUCCESS; // Placeholder
}

}