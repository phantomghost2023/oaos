#ifndef OAOS_OPENGL_RENDERER_H
#define OAOS_OPENGL_RENDERER_H

#include "renderer.h"
#include <GLES2/gl2.h>
#include <EGL/egl.h>
#include <memory>

namespace oaos {
namespace ui {

class OpenGLRenderer : public Renderer {
public:
    OpenGLRenderer();
    ~OpenGLRenderer() override;

    int initialize() override;
    void cleanup() override;
    void beginFrame() override;
    void endFrame() override;
    void clear(ui_color_t color) override;
    void drawRect(const ui_rect_t& rect, ui_color_t color) override;
    void drawText(const char* text, int32_t x, int32_t y, ui_color_t color) override;

private:
    struct OpenGLData;
    std::unique_ptr<OpenGLData> gl_data_;

    int createEGLContext();
    int createShaderProgram();
    int loadShader(GLenum type, const char* source);
    void setupVertexBuffers();
};

} // namespace ui
} // namespace oaos

#endif // OAOS_OPENGL_RENDERER_H