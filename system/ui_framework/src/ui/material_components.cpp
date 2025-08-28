#include "material_components.h"
#include "../graphics/renderer.h"
#include <algorithm>
#include <cmath>

namespace oaos {
namespace ui {

// Material Design Colors (Material 3)
static const ui_color_t MD_PRIMARY = {0.4f, 0.2f, 0.8f, 1.0f};
static const ui_color_t MD_ON_PRIMARY = {1.0f, 1.0f, 1.0f, 1.0f};
static const ui_color_t MD_SURFACE = {0.98f, 0.98f, 0.98f, 1.0f};
static const ui_color_t MD_ON_SURFACE = {0.1f, 0.1f, 0.1f, 1.0f};
static const ui_color_t MD_OUTLINE = {0.5f, 0.5f, 0.5f, 1.0f};
static const ui_color_t MD_SURFACE_VARIANT = {0.9f, 0.9f, 0.9f, 1.0f};

// MaterialButton Implementation
MaterialButton::MaterialButton(const std::string& text)
    : Widget(UI_WIDGET_BUTTON)
    , text_(text)
    , style_(Style::FILLED)
    , text_color_(MD_ON_PRIMARY) {
    updateColors();
}

void MaterialButton::setText(const std::string& text) {
    text_ = text;
}

void MaterialButton::setStyle(Style style) {
    style_ = style;
    updateColors();
}

void MaterialButton::onRender(Renderer* renderer) {
    ui_rect_t bounds = getBounds();
    
    // Draw button background based on style
    switch (style_) {
        case Style::FILLED:
            renderer->drawRect(bounds, MD_PRIMARY);
            break;
        case Style::OUTLINED:
            renderer->drawRect(bounds, MD_SURFACE);
            // Draw outline (simplified)
            break;
        case Style::TEXT:
            // No background for text buttons
            break;
        case Style::ELEVATED:
            // Draw shadow first (simplified)
            renderer->drawRect(bounds, MD_SURFACE);
            break;
        case Style::TONAL:
            renderer->drawRect(bounds, MD_SURFACE_VARIANT);
            break;
    }
    
    // Draw text (simplified - would use proper text rendering)
    if (!text_.empty()) {
        int32_t text_x = bounds.x + bounds.width / 2;
        int32_t text_y = bounds.y + bounds.height / 2;
        renderer->drawText(text_.c_str(), text_x, text_y, text_color_);
    }
}

void MaterialButton::onBoundsChanged() {
    // Update border radius based on height
    setBorderRadius(getBounds().height / 2.0f);
}

void MaterialButton::updateColors() {
    switch (style_) {
        case Style::FILLED:
            text_color_ = MD_ON_PRIMARY;
            setBackgroundColor(MD_PRIMARY);
            break;
        case Style::OUTLINED:
        case Style::TEXT:
            text_color_ = MD_PRIMARY;
            setBackgroundColor({0, 0, 0, 0}); // Transparent
            break;
        case Style::ELEVATED:
            text_color_ = MD_PRIMARY;
            setBackgroundColor(MD_SURFACE);
            setElevation(1.0f);
            break;
        case Style::TONAL:
            text_color_ = MD_ON_SURFACE;
            setBackgroundColor(MD_SURFACE_VARIANT);
            break;
    }
}

// MaterialCard Implementation
MaterialCard::MaterialCard()
    : Widget(UI_WIDGET_CARD)
    , elevation_(1.0f) {
    setBackgroundColor(MD_SURFACE);
    setBorderRadius(12.0f);
}

void MaterialCard::setElevation(float elevation) {
    elevation_ = elevation;
    Widget::setElevation(elevation);
}

void MaterialCard::onRender(Renderer* renderer) {
    if (elevation_ > 0.0f) {
        drawShadow(renderer);
    }
}

void MaterialCard::drawShadow(Renderer* renderer) {
    // Simplified shadow rendering
    ui_rect_t bounds = getBounds();
    ui_rect_t shadow_bounds = {
        bounds.x + static_cast<int32_t>(elevation_),
        bounds.y + static_cast<int32_t>(elevation_),
        bounds.width,
        bounds.height
    };
    
    ui_color_t shadow_color = {0.0f, 0.0f, 0.0f, 0.1f * elevation_};
    renderer->drawRect(shadow_bounds, shadow_color);
}

// MaterialTextField Implementation
MaterialTextField::MaterialTextField(const std::string& hint)
    : Widget(UI_WIDGET_INPUT)
    , hint_(hint)
    , focused_(false)
    , border_color_(MD_OUTLINE)
    , text_color_(MD_ON_SURFACE)
    , hint_color_{0.6f, 0.6f, 0.6f, 1.0f} {
    setBackgroundColor(MD_SURFACE);
}

void MaterialTextField::setText(const std::string& text) {
    text_ = text;
}

void MaterialTextField::setHint(const std::string& hint) {
    hint_ = hint;
}

void MaterialTextField::setLabel(const std::string& label) {
    label_ = label;
}

void MaterialTextField::setFocused(bool focused) {
    if (focused_ != focused) {
        focused_ = focused;
        updateColors();
    }
}

void MaterialTextField::onRender(Renderer* renderer) {
    ui_rect_t bounds = getBounds();
    
    // Draw background
    renderer->drawRect(bounds, getBackgroundColor());
    
    // Draw border
    ui_rect_t border_bounds = {bounds.x, bounds.y + bounds.height - 2, bounds.width, 2};
    renderer->drawRect(border_bounds, border_color_);
    
    // Draw text or hint
    const std::string& display_text = text_.empty() ? hint_ : text_;
    ui_color_t display_color = text_.empty() ? hint_color_ : text_color_;
    
    if (!display_text.empty()) {
        renderer->drawText(display_text.c_str(), bounds.x + 16, bounds.y + bounds.height / 2, display_color);
    }
    
    // Draw label if present
    if (!label_.empty()) {
        renderer->drawText(label_.c_str(), bounds.x + 16, bounds.y + 8, text_color_);
    }
}

void MaterialTextField::handleEvent(const ui_event_t& event) {
    if (event.type == UI_EVENT_FOCUS) {
        setFocused(true);
    }
    Widget::handleEvent(event);
}

void MaterialTextField::updateColors() {
    if (focused_) {
        border_color_ = MD_PRIMARY;
    } else {
        border_color_ = MD_OUTLINE;
    }
}

// MaterialContainer Implementation
MaterialContainer::MaterialContainer()
    : Widget(UI_WIDGET_CONTAINER)
    , layout_type_(LayoutType::LINEAR_VERTICAL)
    , padding_(16)
    , spacing_(8)
    , grid_columns_(2) {
    setBackgroundColor({0, 0, 0, 0}); // Transparent by default
}

void MaterialContainer::setLayoutType(LayoutType type) {
    layout_type_ = type;
    layout();
}

void MaterialContainer::setPadding(int32_t padding) {
    padding_ = padding;
    layout();
}

void MaterialContainer::setSpacing(int32_t spacing) {
    spacing_ = spacing;
    layout();
}

void MaterialContainer::setGridColumns(uint32_t columns) {
    grid_columns_ = columns;
    if (layout_type_ == LayoutType::GRID) {
        layout();
    }
}

void MaterialContainer::layout() {
    switch (layout_type_) {
        case LayoutType::LINEAR_VERTICAL:
            layoutLinear(true);
            break;
        case LayoutType::LINEAR_HORIZONTAL:
            layoutLinear(false);
            break;
        case LayoutType::GRID:
            layoutGrid();
            break;
        case LayoutType::FLEX:
            layoutFlex();
            break;
    }
}

void MaterialContainer::layoutLinear(bool vertical) {
    const auto& children = getChildren();
    if (children.empty()) return;
    
    ui_rect_t bounds = getBounds();
    int32_t available_space = vertical ? 
        (bounds.height - 2 * padding_ - (children.size() - 1) * spacing_) :
        (bounds.width - 2 * padding_ - (children.size() - 1) * spacing_);
    
    int32_t child_size = available_space / children.size();
    int32_t current_pos = vertical ? (bounds.y + padding_) : (bounds.x + padding_);
    
    for (auto& child : children) {
        ui_rect_t child_bounds;
        if (vertical) {
            child_bounds = {
                bounds.x + padding_,
                current_pos,
                static_cast<uint32_t>(bounds.width - 2 * padding_),
                static_cast<uint32_t>(child_size)
            };
            current_pos += child_size + spacing_;
        } else {
            child_bounds = {
                current_pos,
                bounds.y + padding_,
                static_cast<uint32_t>(child_size),
                static_cast<uint32_t>(bounds.height - 2 * padding_)
            };
            current_pos += child_size + spacing_;
        }
        child->setBounds(child_bounds);
    }
}

void MaterialContainer::layoutGrid() {
    const auto& children = getChildren();
    if (children.empty() || grid_columns_ == 0) return;
    
    ui_rect_t bounds = getBounds();
    uint32_t rows = (children.size() + grid_columns_ - 1) / grid_columns_;
    
    uint32_t cell_width = (bounds.width - 2 * padding_ - (grid_columns_ - 1) * spacing_) / grid_columns_;
    uint32_t cell_height = (bounds.height - 2 * padding_ - (rows - 1) * spacing_) / rows;
    
    for (size_t i = 0; i < children.size(); ++i) {
        uint32_t col = i % grid_columns_;
        uint32_t row = i / grid_columns_;
        
        ui_rect_t child_bounds = {
            bounds.x + padding_ + col * (cell_width + spacing_),
            bounds.y + padding_ + row * (cell_height + spacing_),
            cell_width,
            cell_height
        };
        children[i]->setBounds(child_bounds);
    }
}

void MaterialContainer::layoutFlex() {
    // Simplified flex layout - just distribute evenly
    layoutLinear(true);
}

// MaterialList Implementation
MaterialList::MaterialList()
    : Widget(UI_WIDGET_LIST)
    , item_height_(56)
    , selected_index_(-1)
    , scroll_offset_(0) {
    setBackgroundColor(MD_SURFACE);
}

void MaterialList::addItem(const std::string& text, const std::string& subtitle) {
    items_.push_back({text, subtitle, false});
    layout();
}

void MaterialList::removeItem(size_t index) {
    if (index < items_.size()) {
        items_.erase(items_.begin() + index);
        if (selected_index_ >= static_cast<int32_t>(index)) {
            selected_index_--;
        }
        layout();
    }
}

void MaterialList::clear() {
    items_.clear();
    selected_index_ = -1;
    scroll_offset_ = 0;
    layout();
}

void MaterialList::setItemHeight(uint32_t height) {
    item_height_ = height;
    layout();
}

void MaterialList::onRender(Renderer* renderer) {
    ui_rect_t bounds = getBounds();
    
    // Draw background
    renderer->drawRect(bounds, getBackgroundColor());
    
    // Calculate visible items
    int32_t visible_items = bounds.height / item_height_;
    int32_t start_index = scroll_offset_ / item_height_;
    int32_t end_index = std::min(start_index + visible_items + 1, static_cast<int32_t>(items_.size()));
    
    // Draw visible items
    for (int32_t i = start_index; i < end_index; ++i) {
        ui_rect_t item_bounds = {
            bounds.x,
            bounds.y + i * item_height_ - scroll_offset_,
            bounds.width,
            item_height_
        };
        
        bool selected = (i == selected_index_);
        drawItem(renderer, items_[i], item_bounds, selected);
    }
}

void MaterialList::layout() {
    // Update total height based on item count
    // This would be used for scrolling calculations
}

void MaterialList::handleEvent(const ui_event_t& event) {
    if (event.type == UI_EVENT_CLICK) {
        ui_rect_t bounds = getBounds();
        // Calculate which item was clicked (simplified)
        int32_t item_index = scroll_offset_ / item_height_;
        if (item_index >= 0 && item_index < static_cast<int32_t>(items_.size())) {
            selected_index_ = item_index;
        }
    }
    Widget::handleEvent(event);
}

void MaterialList::drawItem(Renderer* renderer, const ListItem& item, const ui_rect_t& bounds, bool selected) {
    // Draw selection background
    if (selected) {
        ui_color_t selection_color = {MD_PRIMARY.r, MD_PRIMARY.g, MD_PRIMARY.b, 0.1f};
        renderer->drawRect(bounds, selection_color);
    }
    
    // Draw text
    renderer->drawText(item.text.c_str(), bounds.x + 16, bounds.y + 16, MD_ON_SURFACE);
    
    // Draw subtitle if present
    if (!item.subtitle.empty()) {
        ui_color_t subtitle_color = {0.6f, 0.6f, 0.6f, 1.0f};
        renderer->drawText(item.subtitle.c_str(), bounds.x + 16, bounds.y + 36, subtitle_color);
    }
}

} // namespace ui
} // namespace oaos