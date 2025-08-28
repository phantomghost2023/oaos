#ifndef OAOS_LAYOUT_MANAGER_H
#define OAOS_LAYOUT_MANAGER_H

#include "oaos/ui_framework.h"
#include <vector>
#include <memory>

namespace oaos {
namespace ui {

class Widget;

class LayoutManager {
public:
    virtual ~LayoutManager() = default;
    virtual void layout(Widget* container, const std::vector<std::shared_ptr<Widget>>& children) = 0;
};

class LinearLayoutManager : public LayoutManager {
public:
    LinearLayoutManager(bool vertical = true);
    void layout(Widget* container, const std::vector<std::shared_ptr<Widget>>& children) override;
    
    void setVertical(bool vertical) { vertical_ = vertical; }
    bool isVertical() const { return vertical_; }
    
    void setPadding(int32_t padding) { padding_ = padding; }
    int32_t getPadding() const { return padding_; }
    
    void setSpacing(int32_t spacing) { spacing_ = spacing; }
    int32_t getSpacing() const { return spacing_; }

private:
    bool vertical_;
    int32_t padding_;
    int32_t spacing_;
};

class GridLayoutManager : public LayoutManager {
public:
    GridLayoutManager(uint32_t columns = 2, uint32_t rows = 0);
    void layout(Widget* container, const std::vector<std::shared_ptr<Widget>>& children) override;
    
    void setColumns(uint32_t columns) { columns_ = columns; }
    uint32_t getColumns() const { return columns_; }
    
    void setRows(uint32_t rows) { rows_ = rows; }
    uint32_t getRows() const { return rows_; }
    
    void setPadding(int32_t padding) { padding_ = padding; }
    int32_t getPadding() const { return padding_; }
    
    void setSpacing(int32_t spacing) { spacing_ = spacing; }
    int32_t getSpacing() const { return spacing_; }

private:
    uint32_t columns_;
    uint32_t rows_;
    int32_t padding_;
    int32_t spacing_;
};

class FlexLayoutManager : public LayoutManager {
public:
    enum class Direction {
        ROW,
        COLUMN
    };
    
    enum class Justify {
        START,
        END,
        CENTER,
        SPACE_BETWEEN,
        SPACE_AROUND,
        SPACE_EVENLY
    };
    
    enum class Align {
        START,
        END,
        CENTER,
        STRETCH
    };
    
    FlexLayoutManager();
    void layout(Widget* container, const std::vector<std::shared_ptr<Widget>>& children) override;
    
    void setDirection(Direction direction) { direction_ = direction; }
    Direction getDirection() const { return direction_; }
    
    void setJustifyContent(Justify justify) { justify_content_ = justify; }
    Justify getJustifyContent() const { return justify_content_; }
    
    void setAlignItems(Align align) { align_items_ = align; }
    Align getAlignItems() const { return align_items_; }
    
    void setPadding(int32_t padding) { padding_ = padding; }
    int32_t getPadding() const { return padding_; }

private:
    Direction direction_;
    Justify justify_content_;
    Align align_items_;
    int32_t padding_;
    
    void layoutRow(Widget* container, const std::vector<std::shared_ptr<Widget>>& children);
    void layoutColumn(Widget* container, const std::vector<std::shared_ptr<Widget>>& children);
};

} // namespace ui
} // namespace oaos

#endif // OAOS_LAYOUT_MANAGER_H