#include "VkDebug.h"

namespace gfx {
    VkBool32 vkDebugLogCb(
        VkDebugUtilsMessageSeverityFlagBitsEXT      messageSeverity,
        VkDebugUtilsMessageTypeFlagsEXT             messageTypes,
        const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
        void* pUserData) {

        if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
            LOG_W("{} - {}: {}", pCallbackData->messageIdNumber, pCallbackData->pMessageIdName, pCallbackData->pMessage);
        }
        else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
            LOG_E("{} - {}: {}", pCallbackData->messageIdNumber, pCallbackData->pMessageIdName, pCallbackData->pMessage);
        }
        else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) {
            LOG_D("{} - {}: {}", pCallbackData->messageIdNumber, pCallbackData->pMessageIdName, pCallbackData->pMessage);
        }
        return VK_FALSE;
    }

    VkDebugUtils::VkDebugUtils(::VkDevice dev, bool enable) : _enabled(enable), _dev(dev) {}

    void VkDebugUtils::setObjectName(::VkObjectType obj_type, uint64_t obj_handle, const char* obj_name) const {
        if (!_enabled)
            return;
        VkDebugUtilsObjectNameInfoEXT name_info = { VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT };
        name_info.objectType = obj_type;
        name_info.objectHandle = obj_handle;
        name_info.pObjectName = obj_name;
        vkSetDebugUtilsObjectNameEXT(_dev, &name_info);
    }

    void VkDebugUtils::queueBeginLabel(::VkQueue queue, const char* label_name, std::vector<float> color) const {
        if (!_enabled)
            return;
        VkDebugUtilsLabelEXT label = { VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT };
        label.pLabelName = label_name;
        label.color[0] = color[0];
        label.color[1] = color[1];
        label.color[2] = color[2];
        label.color[3] = color[3];
        vkQueueBeginDebugUtilsLabelEXT(queue, &label);
    }

    void VkDebugUtils::queueInsertLabel(::VkQueue queue, const char* label_name, std::vector<float> color) const {
        if (!_enabled)
            return;
        VkDebugUtilsLabelEXT label = { VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT };
        label.pLabelName = label_name;
        label.color[0] = color[0];
        label.color[1] = color[1];
        label.color[2] = color[2];
        label.color[3] = color[3];
        vkQueueInsertDebugUtilsLabelEXT(queue, &label);
    }

    void VkDebugUtils::queueEndLabel(::VkQueue queue) const {
        if (!_enabled)
            return;
        vkQueueEndDebugUtilsLabelEXT(queue);
    }

    void VkDebugUtils::cmdBeginLabel(::VkCommandBuffer command_buffer, const char* label_name, std::vector<float> color) const {
        if (!_enabled)
            return;
        VkDebugUtilsLabelEXT label = { VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT };
        label.pLabelName = label_name;
        label.color[0] = color[0];
        label.color[1] = color[1];
        label.color[2] = color[2];
        label.color[3] = color[3];
        vkCmdBeginDebugUtilsLabelEXT(command_buffer, &label);
    }

    void VkDebugUtils::cmdInsertLabel(::VkCommandBuffer command_buffer, const char* label_name, std::vector<float> color) const {
        if (!_enabled)
            return;
        VkDebugUtilsLabelEXT label = { VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT };
        label.pLabelName = label_name;
        label.color[0] = color[0];
        label.color[1] = color[1];
        label.color[2] = color[2];
        label.color[3] = color[3];
        vkCmdInsertDebugUtilsLabelEXT(command_buffer, &label);
    }

    void VkDebugUtils::cmdEndLabel(::VkCommandBuffer command_buffer) const {
        if (!_enabled)
            return;
        vkCmdEndDebugUtilsLabelEXT(command_buffer);
    }
}