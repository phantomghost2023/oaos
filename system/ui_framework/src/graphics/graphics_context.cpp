#include "graphics_context.h"
#include "vulkan_renderer.h"
#include "opengl_renderer.h"
#include <iostream>

namespace oaos {
namespace ui {

GraphicsContext::GraphicsContext() = default;

GraphicsContext::~GraphicsContext() {
    cleanup();
}

int GraphicsContext::initialize(ui_graphics_backend_t backend) {
    if (initialized_) {
        return 0;
    }

    backend_ = backend;

    try {
        switch (backend) {
            case UI_GRAPHICS_VULKAN:
                renderer_ = std::make_unique<VulkanRenderer>();
                break;
            case UI_GRAPHICS_OPENGL_ES:
                renderer_ = std::make_unique<OpenGLRenderer>();
                break;
            default:
                std::cerr << "Unsupported graphics backend: " << backend << std::endl;
                return -1;
        }

        if (renderer_->initialize() != 0) {
            std::cerr << "Failed to initialize renderer" << std::endl;
            renderer_.reset();
            return -1;
        }

        initialized_ = true;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Exception during graphics context initialization: " << e.what() << std::endl;
        renderer_.reset();
        return -1;
    }
}

void GraphicsContext::cleanup() {
    if (!initialized_) {
        return;
    }

    if (renderer_) {
        renderer_->cleanup();
        renderer_.reset();
    }

    initialized_ = false;
}

} // namespace ui
} // namespace oaos