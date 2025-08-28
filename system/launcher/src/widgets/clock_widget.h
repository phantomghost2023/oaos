#ifndef OAOS_CLOCK_WIDGET_H
#define OAOS_CLOCK_WIDGET_H

#include "oaos/ui_framework.h"
#include <string>
#include <memory>

namespace oaos {
namespace launcher {

class ClockWidget {
public:
    ClockWidget();
    ~ClockWidget();

    int initialize(ui_context_t* ui_context, uint32_t x, uint32_t y, uint32_t width, uint32_t height);
    void cleanup();
    
    void update();
    void show();
    void hide();
    
    ui_widget_t* getWidget() const { return widget_; }
    
    // Configuration
    void setFormat24Hour(bool use24Hour);
    void setShowSeconds(bool showSeconds);
    void setShowDate(bool showDate);
    
private:
    ui_widget_t* widget_;
    ui_widget_t* time_label_;
    ui_widget_t* date_label_;
    
    bool use24Hour_ = false;
    bool showSeconds_ = true;
    bool showDate_ = true;
    
    std::string getCurrentTime();
    std::string getCurrentDate();
    void updateDisplay();
    
    static void onClockClicked(const ui_event_t* event, void* user_data);
};

} // namespace launcher
} // namespace oaos

#endif // OAOS_CLOCK_WIDGET_H