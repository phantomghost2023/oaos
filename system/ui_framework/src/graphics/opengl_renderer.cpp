#include "opengl_renderer.h"
#include <iostream>
#include <cstring>
#include <vector>

namespace oaos {
namespace ui {

struct OpenGLRenderer::OpenGLData {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLConfig config;
    
    GLuint shader_program = 0;
    GLuint vertex_buffer = 0;
    GLuint color_uniform = 0;
    GLuint mvp_uniform = 0;
    
    int32_t viewport_width = 800;
    int32_t viewport_height = 600;
};

// Vertex shader source
static const char* vertex_shader_source = R"(
attribute vec2 a_position;
uniform mat4 u_mvp;
void main() {
    gl_Position = u_mvp * vec4(a_position, 0.0, 1.0);
}
)";

// Fragment shader source
static const char* fragment_shader_source = R"(
precision mediump float;
uniform vec4 u_color;
void main() {
    gl_FragColor = u_color;
}
)";

OpenGLRenderer::OpenGLRenderer() : gl_data_(std::make_unique<OpenGLData>()) {}

OpenGLRenderer::~OpenGLRenderer() {
    cleanup();
}

int OpenGLRenderer::initialize() {
    if (createEGLContext() != 0) {
        std::cerr << "Failed to create EGL context" << std::endl;
        return -1;
    }
    
    if (createShaderProgram() != 0) {
        std::cerr << "Failed to create shader program" << std::endl;
        return -1;
    }
    
    setupVertexBuffers();
    
    // Set up OpenGL state
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glViewport(0, 0, gl_data_->viewport_width, gl_data_->viewport_height);
    
    return 0;
}

void OpenGLRenderer::cleanup() {
    if (gl_data_->vertex_buffer != 0) {
        glDeleteBuffers(1, &gl_data_->vertex_buffer);
        gl_data_->vertex_buffer = 0;
    }
    
    if (gl_data_->shader_program != 0) {
        glDeleteProgram(gl_data_->shader_program);
        gl_data_->shader_program = 0;
    }
    
    if (gl_data_->display != EGL_NO_DISPLAY) {
        if (gl_data_->context != EGL_NO_CONTEXT) {
            eglMakeCurrent(gl_data_->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            eglDestroyContext(gl_data_->display, gl_data_->context);
            gl_data_->context = EGL_NO_CONTEXT;
        }
        
        if (gl_data_->surface != EGL_NO_SURFACE) {
            eglDestroySurface(gl_data_->display, gl_data_->surface);
            gl_data_->surface = EGL_NO_SURFACE;
        }
        
        eglTerminate(gl_data_->display);
        gl_data_->display = EGL_NO_DISPLAY;
    }
}

void OpenGLRenderer::beginFrame() {
    eglMakeCurrent(gl_data_->display, gl_data_->surface, gl_data_->surface, gl_data_->context);
}

void OpenGLRenderer::endFrame() {
    eglSwapBuffers(gl_data_->display, gl_data_->surface);
}

void OpenGLRenderer::clear(ui_color_t color) {
    glClearColor(color.r, color.g, color.b, color.a);
    glClear(GL_COLOR_BUFFER_BIT);
}

void OpenGLRenderer::drawRect(const ui_rect_t& rect, ui_color_t color) {
    glUseProgram(gl_data_->shader_program);
    
    // Set color uniform
    glUniform4f(gl_data_->color_uniform, color.r, color.g, color.b, color.a);
    
    // Create rectangle vertices
    float vertices[] = {
        static_cast<float>(rect.x), static_cast<float>(rect.y),
        static_cast<float>(rect.x + rect.width), static_cast<float>(rect.y),
        static_cast<float>(rect.x), static_cast<float>(rect.y + rect.height),
        static_cast<float>(rect.x + rect.width), static_cast<float>(rect.y + rect.height)
    };
    
    // Update vertex buffer
    glBindBuffer(GL_ARRAY_BUFFER, gl_data_->vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
    
    // Set up vertex attributes
    GLint position_attr = glGetAttribLocation(gl_data_->shader_program, "a_position");
    glEnableVertexAttribArray(position_attr);
    glVertexAttribPointer(position_attr, 2, GL_FLOAT, GL_FALSE, 0, 0);
    
    // Set up MVP matrix (orthographic projection)
    float mvp[16] = {
        2.0f / gl_data_->viewport_width, 0.0f, 0.0f, -1.0f,
        0.0f, -2.0f / gl_data_->viewport_height, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    glUniformMatrix4fv(gl_data_->mvp_uniform, 1, GL_FALSE, mvp);
    
    // Draw rectangle as triangle strip
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    
    glDisableVertexAttribArray(position_attr);
}

void OpenGLRenderer::drawText(const char* text, int32_t x, int32_t y, ui_color_t color) {
    // Text rendering implementation would go here
    // This would involve font loading, text rasterization, and texture rendering
    // For now, this is a placeholder
    (void)text;
    (void)x;
    (void)y;
    (void)color;
}

int OpenGLRenderer::createEGLContext() {
    // Get default display
    gl_data_->display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (gl_data_->display == EGL_NO_DISPLAY) {
        std::cerr << "Failed to get EGL display" << std::endl;
        return -1;
    }
    
    // Initialize EGL
    EGLint major, minor;
    if (!eglInitialize(gl_data_->display, &major, &minor)) {
        std::cerr << "Failed to initialize EGL" << std::endl;
        return -1;
    }
    
    // Choose config
    EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_BLUE_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_RED_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_NONE
    };
    
    EGLint num_configs;
    if (!eglChooseConfig(gl_data_->display, config_attribs, &gl_data_->config, 1, &num_configs)) {
        std::cerr << "Failed to choose EGL config" << std::endl;
        return -1;
    }
    
    // Create context
    EGLint context_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2,
        EGL_NONE
    };
    
    gl_data_->context = eglCreateContext(gl_data_->display, gl_data_->config, EGL_NO_CONTEXT, context_attribs);
    if (gl_data_->context == EGL_NO_CONTEXT) {
        std::cerr << "Failed to create EGL context" << std::endl;
        return -1;
    }
    
    // Create a dummy surface for now (in real implementation, this would be a window surface)
    EGLint surface_attribs[] = {
        EGL_WIDTH, gl_data_->viewport_width,
        EGL_HEIGHT, gl_data_->viewport_height,
        EGL_NONE
    };
    
    gl_data_->surface = eglCreatePbufferSurface(gl_data_->display, gl_data_->config, surface_attribs);
    if (gl_data_->surface == EGL_NO_SURFACE) {
        std::cerr << "Failed to create EGL surface" << std::endl;
        return -1;
    }
    
    return 0;
}

int OpenGLRenderer::createShaderProgram() {
    GLuint vertex_shader = loadShader(GL_VERTEX_SHADER, vertex_shader_source);
    if (vertex_shader == 0) {
        return -1;
    }
    
    GLuint fragment_shader = loadShader(GL_FRAGMENT_SHADER, fragment_shader_source);
    if (fragment_shader == 0) {
        glDeleteShader(vertex_shader);
        return -1;
    }
    
    gl_data_->shader_program = glCreateProgram();
    if (gl_data_->shader_program == 0) {
        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);
        return -1;
    }
    
    glAttachShader(gl_data_->shader_program, vertex_shader);
    glAttachShader(gl_data_->shader_program, fragment_shader);
    glLinkProgram(gl_data_->shader_program);
    
    GLint link_status;
    glGetProgramiv(gl_data_->shader_program, GL_LINK_STATUS, &link_status);
    if (link_status != GL_TRUE) {
        GLint info_len = 0;
        glGetProgramiv(gl_data_->shader_program, GL_INFO_LOG_LENGTH, &info_len);
        if (info_len > 0) {
            std::vector<char> info_log(info_len);
            glGetProgramInfoLog(gl_data_->shader_program, info_len, nullptr, info_log.data());
            std::cerr << "Program link error: " << info_log.data() << std::endl;
        }
        glDeleteProgram(gl_data_->shader_program);
        gl_data_->shader_program = 0;
        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);
        return -1;
    }
    
    // Get uniform locations
    gl_data_->color_uniform = glGetUniformLocation(gl_data_->shader_program, "u_color");
    gl_data_->mvp_uniform = glGetUniformLocation(gl_data_->shader_program, "u_mvp");
    
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    
    return 0;
}

int OpenGLRenderer::loadShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    if (shader == 0) {
        return 0;
    }
    
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    
    GLint compile_status;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compile_status);
    if (compile_status != GL_TRUE) {
        GLint info_len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &info_len);
        if (info_len > 0) {
            std::vector<char> info_log(info_len);
            glGetShaderInfoLog(shader, info_len, nullptr, info_log.data());
            std::cerr << "Shader compile error: " << info_log.data() << std::endl;
        }
        glDeleteShader(shader);
        return 0;
    }
    
    return shader;
}

void OpenGLRenderer::setupVertexBuffers() {
    glGenBuffers(1, &gl_data_->vertex_buffer);
}

} // namespace ui
} // namespace oaos