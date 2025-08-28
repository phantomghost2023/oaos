#ifndef OAOS_MATERIAL_COMPONENTS_H
#define OAOS_MATERIAL_COMPONENTS_H

#include "widget_base.h"
#include <string>

namespace oaos {
namespace ui {

// Material Design Button
class MaterialButton : public Widget {
public:
    enum class Style {
        FILLED,
        OUTLINED,
        TEXT,
        ELEVATED,
        TONAL
    };

    MaterialButton(const std::string& text = "");
    ~MaterialButton() override = default;

    void setText(const std::string& text);
    const std::string& getText() const { return text_; }
    void setStyle(Style style);
    Style getStyle() const { return style_; }

protected:
    void onRender(Renderer* renderer) override;
    void onBoundsChanged() override;

private:
    std::string text_;
    Style style_;
    ui_color_t text_color_;
    void updateColors();
};

// Material Design Card
class MaterialCard : public Widget {
public:
    MaterialCard();
    ~MaterialCard() override = default;

    void setElevation(float elevation);
    float getElevation() const { return elevation_; }

protected:
    void onRender(Renderer* renderer) override;

private:
    float elevation_;
    void drawShadow(Renderer* renderer);
};

// Material Design Text Field
class MaterialTextField : public Widget {
public:
    MaterialTextField(const std::string& hint = "");
    ~MaterialTextField() override = default;

    void setText(const std::string& text);
    const std::string& getText() const { return text_; }
    void setHint(const std::string& hint);
    const std::string& getHint() const { return hint_; }
    void setLabel(const std::string& label);
    const std::string& getLabel() const { return label_; }

    void setFocused(bool focused);
    bool isFocused() const { return focused_; }

protected:
    void onRender(Renderer* renderer) override;
    void handleEvent(const ui_event_t& event) override;

private:
    std::string text_;
    std::string hint_;
    std::string label_;
    bool focused_;
    ui_color_t border_color_;
    ui_color_t text_color_;
    ui_color_t hint_color_;
    
    void updateColors();
};

// Material Design Container (for layout)
class MaterialContainer : public Widget {
public:
    enum class LayoutType {
        LINEAR_VERTICAL,
        LINEAR_HORIZONTAL,
        GRID,
        FLEX
    };

    MaterialContainer();
    ~MaterialContainer() override = default;

    void setLayoutType(LayoutType type);
    LayoutType getLayoutType() const { return layout_type_; }
    void setPadding(int32_t padding);
    int32_t getPadding() const { return padding_; }
    void setSpacing(int32_t spacing);
    int32_t getSpacing() const { return spacing_; }

    // Grid layout specific
    void setGridColumns(uint32_t columns);
    uint32_t getGridColumns() const { return grid_columns_; }

protected:
    void layout() override;

private:
    LayoutType layout_type_;
    int32_t padding_;
    int32_t spacing_;
    uint32_t grid_columns_;

    void layoutLinear(bool vertical);
    void layoutGrid();
    void layoutFlex();
};

// Material Design List
class MaterialList : public Widget {
public:
    MaterialList();
    ~MaterialList() override = default;

    void addItem(const std::string& text, const std::string& subtitle = "");
    void removeItem(size_t index);
    void clear();
    size_t getItemCount() const { return items_.size(); }

    void setItemHeight(uint32_t height);
    uint32_t getItemHeight() const { return item_height_; }

protected:
    void onRender(Renderer* renderer) override;
    void layout() override;
    void handleEvent(const ui_event_t& event) override;

private:
    struct ListItem {
        std::string text;
        std::string subtitle;
        bool selected;
    };

    std::vector<ListItem> items_;
    uint32_t item_height_;
    int32_t selected_index_;
    int32_t scroll_offset_;

    void drawItem(Renderer* renderer, const ListItem& item, const ui_rect_t& bounds, bool selected);
};

} // namespace ui
} // namespace oaos

#endif // OAOS_MATERIAL_COMPONENTS_H