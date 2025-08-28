#pragma once

#include <oaos/ui_framework.h>
#include <memory>

namespace {{PROJECT_NAME}} {

class Application {
public:
    Application();
    ~Application();
    
    bool initialize(int argc, char* argv[]);
    int run();
    void shutdown();

private:
    void setupUI();
    void handleEvents();
    
    std::unique_ptr<oaos::ui::UIContext> ui_context_;
    std::unique_ptr<oaos::ui::Window> main_window_;
    bool running_;
};

} // namespace {{PROJECT_NAME}}