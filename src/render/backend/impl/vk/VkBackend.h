#pragma once

#include "RenderBackend.h"
#include "ResourceManager.h"
#include "VkDevice.h"
#include "VkSwapchain.h"

#include <volk.h>

namespace gfx {
    class VkBackend final : public RenderBackend {
    private:
        const uint32_t kNumFrames = 2;

        ResourceManager _rm;
        std::unique_ptr<VkDevice> _device;
        std::vector<std::unique_ptr<VkSwapchain>> _swapchains;
        VkInstance _instance{};
        bool _debug_utils{};

    public:
        VkBackend(void* windowHandle);
        ~VkBackend();

        RenderDevice* getRenderDevice();
        void printDeviceInfo();
        Swapchain* createSwapchainForWindow(const SwapchainDesc& swapchainDesc, RenderDevice* device, void* windowHandle);
    private:
        VkPhysicalDevice getPhysDevice();
    };
}