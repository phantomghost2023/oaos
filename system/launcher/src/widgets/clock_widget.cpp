#include "clock_widget.h"
#include <iostream>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace oaos {
namespace launcher {

ClockWidget::ClockWidget() : widget_(nullptr), time_label_(nullptr), date_label_(nullptr) {
}

ClockWidget::~ClockWidget() {
    cleanup();
}

int ClockWidget::initialize(ui_context_t* ui_context, uint32_t x, uint32_t y, uint32_t width, uint32_t height) {
    if (widget_) {
        return 0; // Already initialized
    }

    try {
        // Create main widget container
        widget_ = ui_card_create();
        if (!widget_) {
            return -1;
        }
        
        ui_rect_t bounds = {static_cast<int32_t>(x), static_cast<int32_t>(y), width, height};
        ui_widget_set_bounds(widget_, &bounds);
        ui_card_set_elevation(widget_, 2.0f);
        ui_layout_linear(widget_, true); // Vertical layout
        
        // Set accessibility properties
        ui_widget_set_accessibility_label(widget_, "Clock widget");
        ui_widget_set_accessibility_hint(widget_, "Shows current time and date");
        
        // Create time label
        time_label_ = ui_widget_create(UI_WIDGET_TEXT);
        if (time_label_) {
            ui_rect_t time_bounds = {10, 10, width - 20, height / 2 - 10};
            ui_widget_set_bounds(time_label_, &time_bounds);
            ui_widget_set_accessibility_label(time_label_, "Current time");
            ui_widget_add_child(widget_, time_label_);
        }
        
        // Create date label if enabled
        if (showDate_) {
            date_label_ = ui_widget_create(UI_WIDGET_TEXT);
            if (date_label_) {
                ui_rect_t date_bounds = {10, height / 2, width - 20, height / 2 - 10};
                ui_widget_set_bounds(date_label_, &date_bounds);
                ui_widget_set_accessibility_label(date_label_, "Current date");
                ui_widget_add_child(widget_, date_label_);
            }
        }
        
        // Set click handler
        ui_widget_set_event_callback(widget_, onClockClicked, this);
        
        // Initial update
        updateDisplay();
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Clock widget initialization failed: " << e.what() << std::endl;
        return -1;
    }
}

void ClockWidget::cleanup() {
    if (date_label_) {
        ui_widget_destroy(date_label_);
        date_label_ = nullptr;
    }
    
    if (time_label_) {
        ui_widget_destroy(time_label_);
        time_label_ = nullptr;
    }
    
    if (widget_) {
        ui_widget_destroy(widget_);
        widget_ = nullptr;
    }
}

void ClockWidget::update() {
    updateDisplay();
}

void ClockWidget::show() {
    if (widget_) {
        ui_widget_set_visible(widget_, true);
    }
}

void ClockWidget::hide() {
    if (widget_) {
        ui_widget_set_visible(widget_, false);
    }
}

void ClockWidget::setFormat24Hour(bool use24Hour) {
    use24Hour_ = use24Hour;
    updateDisplay();
}

void ClockWidget::setShowSeconds(bool showSeconds) {
    showSeconds_ = showSeconds;
    updateDisplay();
}

void ClockWidget::setShowDate(bool showDate) {
    showDate_ = showDate;
    // Would need to recreate date label if toggling
    updateDisplay();
}

std::string ClockWidget::getCurrentTime() {
    auto now = std::time(nullptr);
    auto* tm = std::localtime(&now);
    
    std::ostringstream oss;
    
    if (use24Hour_) {
        if (showSeconds_) {
            oss << std::put_time(tm, "%H:%M:%S");
        } else {
            oss << std::put_time(tm, "%H:%M");
        }
    } else {
        if (showSeconds_) {
            oss << std::put_time(tm, "%I:%M:%S %p");
        } else {
            oss << std::put_time(tm, "%I:%M %p");
        }
    }
    
    return oss.str();
}

std::string ClockWidget::getCurrentDate() {
    auto now = std::time(nullptr);
    auto* tm = std::localtime(&now);
    
    std::ostringstream oss;
    oss << std::put_time(tm, "%A, %B %d, %Y");
    
    return oss.str();
}

void ClockWidget::updateDisplay() {
    if (time_label_) {
        // In a real implementation, this would update the text widget content
        std::string time_str = getCurrentTime();
        std::cout << "Clock widget time: " << time_str << std::endl;
    }
    
    if (date_label_ && showDate_) {
        std::string date_str = getCurrentDate();
        std::cout << "Clock widget date: " << date_str << std::endl;
    }
}

void ClockWidget::onClockClicked(const ui_event_t* event, void* user_data) {
    if (!event || !user_data) {
        return;
    }
    
    ClockWidget* clock = static_cast<ClockWidget*>(user_data);
    std::cout << "Clock widget clicked - opening clock app" << std::endl;
    
    // In a real implementation, this would launch the clock/alarm app
    (void)clock;
}

} // namespace launcher
} // namespace oaos