#include "layout_manager.h"
#include "widget_base.h"
#include <algorithm>

namespace oaos {
namespace ui {

// LinearLayoutManager Implementation
LinearLayoutManager::LinearLayoutManager(bool vertical)
    : vertical_(vertical), padding_(16), spacing_(8) {
}

void LinearLayoutManager::layout(Widget* container, const std::vector<std::shared_ptr<Widget>>& children) {
    if (!container || children.empty()) {
        return;
    }
    
    ui_rect_t container_bounds = container->getBounds();
    
    if (vertical_) {
        // Vertical linear layout
        int32_t available_height = container_bounds.height - 2 * padding_ - (children.size() - 1) * spacing_;
        int32_t child_height = available_height / children.size();
        int32_t current_y = container_bounds.y + padding_;
        
        for (auto& child : children) {
            if (child) {
                ui_rect_t child_bounds = {
                    container_bounds.x + padding_,
                    current_y,
                    static_cast<uint32_t>(container_bounds.width - 2 * padding_),
                    static_cast<uint32_t>(child_height)
                };
                child->setBounds(child_bounds);
                current_y += child_height + spacing_;
            }
        }
    } else {
        // Horizontal linear layout
        int32_t available_width = container_bounds.width - 2 * padding_ - (children.size() - 1) * spacing_;
        int32_t child_width = available_width / children.size();
        int32_t current_x = container_bounds.x + padding_;
        
        for (auto& child : children) {
            if (child) {
                ui_rect_t child_bounds = {
                    current_x,
                    container_bounds.y + padding_,
                    static_cast<uint32_t>(child_width),
                    static_cast<uint32_t>(container_bounds.height - 2 * padding_)
                };
                child->setBounds(child_bounds);
                current_x += child_width + spacing_;
            }
        }
    }
}

// GridLayoutManager Implementation
GridLayoutManager::GridLayoutManager(uint32_t columns, uint32_t rows)
    : columns_(columns), rows_(rows), padding_(16), spacing_(8) {
}

void GridLayoutManager::layout(Widget* container, const std::vector<std::shared_ptr<Widget>>& children) {
    if (!container || children.empty() || columns_ == 0) {
        return;
    }
    
    ui_rect_t container_bounds = container->getBounds();
    
    // Calculate actual rows needed
    uint32_t actual_rows = rows_ > 0 ? rows_ : (children.size() + columns_ - 1) / columns_;
    
    // Calculate cell dimensions
    uint32_t cell_width = (container_bounds.width - 2 * padding_ - (columns_ - 1) * spacing_) / columns_;
    uint32_t cell_height = (container_bounds.height - 2 * padding_ - (actual_rows - 1) * spacing_) / actual_rows;
    
    for (size_t i = 0; i < children.size(); ++i) {
        auto& child = children[i];
        if (child) {
            uint32_t col = i % columns_;
            uint32_t row = i / columns_;
            
            ui_rect_t child_bounds = {
                container_bounds.x + padding_ + col * (cell_width + spacing_),
                container_bounds.y + padding_ + row * (cell_height + spacing_),
                cell_width,
                cell_height
            };
            child->setBounds(child_bounds);
        }
    }
}

// FlexLayoutManager Implementation
FlexLayoutManager::FlexLayoutManager()
    : direction_(Direction::COLUMN)
    , justify_content_(Justify::START)
    , align_items_(Align::STRETCH)
    , padding_(16) {
}

void FlexLayoutManager::layout(Widget* container, const std::vector<std::shared_ptr<Widget>>& children) {
    if (!container || children.empty()) {
        return;
    }
    
    if (direction_ == Direction::ROW) {
        layoutRow(container, children);
    } else {
        layoutColumn(container, children);
    }
}

void FlexLayoutManager::layoutRow(Widget* container, const std::vector<std::shared_ptr<Widget>>& children) {
    ui_rect_t container_bounds = container->getBounds();
    int32_t available_width = container_bounds.width - 2 * padding_;
    int32_t available_height = container_bounds.height - 2 * padding_;
    
    // Calculate total preferred width (simplified - assumes equal distribution)
    int32_t child_width = available_width / children.size();
    
    // Calculate starting position based on justify_content
    int32_t start_x = container_bounds.x + padding_;
    int32_t spacing = 0;
    
    switch (justify_content_) {
        case Justify::START:
            // Already set correctly
            break;
        case Justify::END:
            start_x = container_bounds.x + container_bounds.width - padding_ - children.size() * child_width;
            break;
        case Justify::CENTER:
            start_x = container_bounds.x + (container_bounds.width - children.size() * child_width) / 2;
            break;
        case Justify::SPACE_BETWEEN:
            if (children.size() > 1) {
                spacing = (available_width - children.size() * child_width) / (children.size() - 1);
            }
            break;
        case Justify::SPACE_AROUND:
            spacing = (available_width - children.size() * child_width) / children.size();
            start_x += spacing / 2;
            break;
        case Justify::SPACE_EVENLY:
            spacing = (available_width - children.size() * child_width) / (children.size() + 1);
            start_x += spacing;
            break;
    }
    
    int32_t current_x = start_x;
    
    for (auto& child : children) {
        if (child) {
            int32_t child_y = container_bounds.y + padding_;
            int32_t child_height = available_height;
            
            // Apply align_items
            switch (align_items_) {
                case Align::START:
                    // Already set correctly
                    break;
                case Align::END:
                    child_y = container_bounds.y + container_bounds.height - padding_ - child_height;
                    break;
                case Align::CENTER:
                    child_y = container_bounds.y + (container_bounds.height - child_height) / 2;
                    break;
                case Align::STRETCH:
                    // Already set correctly
                    break;
            }
            
            ui_rect_t child_bounds = {
                current_x,
                child_y,
                static_cast<uint32_t>(child_width),
                static_cast<uint32_t>(child_height)
            };
            child->setBounds(child_bounds);
            current_x += child_width + spacing;
        }
    }
}

void FlexLayoutManager::layoutColumn(Widget* container, const std::vector<std::shared_ptr<Widget>>& children) {
    ui_rect_t container_bounds = container->getBounds();
    int32_t available_width = container_bounds.width - 2 * padding_;
    int32_t available_height = container_bounds.height - 2 * padding_;
    
    // Calculate total preferred height (simplified - assumes equal distribution)
    int32_t child_height = available_height / children.size();
    
    // Calculate starting position based on justify_content
    int32_t start_y = container_bounds.y + padding_;
    int32_t spacing = 0;
    
    switch (justify_content_) {
        case Justify::START:
            // Already set correctly
            break;
        case Justify::END:
            start_y = container_bounds.y + container_bounds.height - padding_ - children.size() * child_height;
            break;
        case Justify::CENTER:
            start_y = container_bounds.y + (container_bounds.height - children.size() * child_height) / 2;
            break;
        case Justify::SPACE_BETWEEN:
            if (children.size() > 1) {
                spacing = (available_height - children.size() * child_height) / (children.size() - 1);
            }
            break;
        case Justify::SPACE_AROUND:
            spacing = (available_height - children.size() * child_height) / children.size();
            start_y += spacing / 2;
            break;
        case Justify::SPACE_EVENLY:
            spacing = (available_height - children.size() * child_height) / (children.size() + 1);
            start_y += spacing;
            break;
    }
    
    int32_t current_y = start_y;
    
    for (auto& child : children) {
        if (child) {
            int32_t child_x = container_bounds.x + padding_;
            int32_t child_width = available_width;
            
            // Apply align_items
            switch (align_items_) {
                case Align::START:
                    // Already set correctly
                    break;
                case Align::END:
                    child_x = container_bounds.x + container_bounds.width - padding_ - child_width;
                    break;
                case Align::CENTER:
                    child_x = container_bounds.x + (container_bounds.width - child_width) / 2;
                    break;
                case Align::STRETCH:
                    // Already set correctly
                    break;
            }
            
            ui_rect_t child_bounds = {
                child_x,
                current_y,
                static_cast<uint32_t>(child_width),
                static_cast<uint32_t>(child_height)
            };
            child->setBounds(child_bounds);
            current_y += child_height + spacing;
        }
    }
}

} // namespace ui
} // namespace oaos