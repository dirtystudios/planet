#pragma once

#include "Log.h"

#include "volk.h"

#include <string_view>
#include <vector>

#define VK_CHECK(func) \
do { \
auto r = func;\
if(r != VK_SUCCESS) { LOG_E("Vk error in function: {}. line: {} HR: 0x{:x} Stmt: {}\n", __FUNCTION__, __LINE__ , fmt::underlying(r), #func); assert(false); }  \
}  \
while (false)

namespace gfx {
    // Debug Helper Functions

    class VkDebugUtils {
    private:
        const bool _enabled{};
        const ::VkDevice _dev{};
    public:
        VkDebugUtils(::VkDevice dev, bool enable);

        void setObjectName(::VkObjectType obj_type, uint64_t obj_handle, const char* obj_name) const;
        void queueBeginLabel(::VkQueue queue, const char* label_name, std::vector<float> color = { 1.f, 1.f, 1.f, 1.f }) const;
        void queueInsertLabel(::VkQueue queue, const char* label_name, std::vector<float> color = { 1.f, 1.f, 1.f, 1.f }) const;
        void queueEndLabel(::VkQueue queue) const;
        void cmdBeginLabel(::VkCommandBuffer command_buffer, const char* label_name, std::vector<float> color = { 1.f, 1.f, 1.f, 1.f }) const;
        void cmdInsertLabel(::VkCommandBuffer command_buffer, const char* label_name, std::vector<float> color = { 1.f, 1.f, 1.f, 1.f }) const;
        void cmdEndLabel(::VkCommandBuffer command_buffer) const;
    };

    static VkBool32 vkDebugLogCb(
        VkDebugUtilsMessageSeverityFlagBitsEXT      messageSeverity,
        VkDebugUtilsMessageTypeFlagsEXT             messageTypes,
        const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
        void* pUserData);
}