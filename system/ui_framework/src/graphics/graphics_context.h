#ifndef OAOS_GRAPHICS_CONTEXT_H
#define OAOS_GRAPHICS_CONTEXT_H

#include "oaos/ui_framework.h"
#include <memory>

namespace oaos {
namespace ui {

class Renderer;

class GraphicsContext {
public:
    GraphicsContext();
    ~GraphicsContext();

    int initialize(ui_graphics_backend_t backend);
    void cleanup();
    
    Renderer* getRenderer() const { return renderer_.get(); }
    ui_graphics_backend_t getBackend() const { return backend_; }
    
    bool isInitialized() const { return initialized_; }

private:
    bool initialized_ = false;
    ui_graphics_backend_t backend_;
    std::unique_ptr<Renderer> renderer_;
};

} // namespace ui
} // namespace oaos

#endif // OAOS_GRAPHICS_CONTEXT_H