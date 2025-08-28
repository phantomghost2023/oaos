#ifndef OAOS_RENDERER_H
#define OAOS_RENDERER_H

#include "oaos/ui_framework.h"

namespace oaos {
namespace ui {

class Renderer {
public:
    virtual ~Renderer() = default;
    
    virtual int initialize() = 0;
    virtual void cleanup() = 0;
    virtual void beginFrame() = 0;
    virtual void endFrame() = 0;
    virtual void clear(ui_color_t color) = 0;
    virtual void drawRect(const ui_rect_t& rect, ui_color_t color) = 0;
    virtual void drawText(const char* text, int32_t x, int32_t y, ui_color_t color) = 0;
};

} // namespace ui
} // namespace oaos

#endif // OAOS_RENDERER_H