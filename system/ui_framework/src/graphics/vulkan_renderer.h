#ifndef OAOS_VULKAN_RENDERER_H
#define OAOS_VULKAN_RENDERER_H

#include "renderer.h"
#include <vulkan/vulkan.h>
#include <vector>
#include <memory>

namespace oaos {
namespace ui {

class VulkanRenderer : public Renderer {
public:
    VulkanRenderer();
    ~VulkanRenderer() override;

    int initialize() override;
    void cleanup() override;
    void beginFrame() override;
    void endFrame() override;
    void clear(ui_color_t color) override;
    void drawRect(const ui_rect_t& rect, ui_color_t color) override;
    void drawText(const char* text, int32_t x, int32_t y, ui_color_t color) override;

private:
    struct VulkanData;
    std::unique_ptr<VulkanData> vulkan_data_;

    int createInstance();
    int selectPhysicalDevice();
    int createLogicalDevice();
    int createSwapchain();
    int createRenderPass();
    int createGraphicsPipeline();
    int createFramebuffers();
    int createCommandPool();
    int createCommandBuffers();
    int createSyncObjects();
};

} // namespace ui
} // namespace oaos

#endif // OAOS_VULKAN_RENDERER_H