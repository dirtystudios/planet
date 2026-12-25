#include "VkBackend.h"

#include "Log.h"
#include "os.h"
#define VOLK_IMPLEMENTATION
#include "volk.h"
#include "VkDebug.h"

#ifdef _WIN32
#include <Windows.h>
#endif

#include <algorithm>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <vector>

namespace gfx {
    static void setValidationLayerEnvVar() {
        static std::once_flag flag;
        std::call_once(flag, []() {
            auto prev = OS::getenv("VK_LAYER_PATH");
            if (prev) {
                (*prev) += ";" + std::string{ PL_VCPKG_VK_VL_PATH };
                OS::setenv("VK_LAYER_PATH", *prev);
            }
            else {
                OS::setenv("VK_LAYER_PATH", PL_VCPKG_VK_VL_PATH);
            }
        });
    }

    VkBackend::~VkBackend() {
        _device.reset();
        _swapchains.clear();
        vkDestroyInstance(_instance, nullptr);
    }

    VkBackend::VkBackend(void* windowHandle) {
        auto res = volk::volkInitialize();
        if (res != VK_SUCCESS)
            throw std::runtime_error("volk init failed");

        uint32_t iec;
        VK_CHECK(vkEnumerateInstanceExtensionProperties(nullptr, &iec, nullptr));

        std::vector<VkExtensionProperties> exts{ iec };
        VK_CHECK(vkEnumerateInstanceExtensionProperties(nullptr, &iec, exts.data()));

        std::vector<const char*> enabledExtensions;
        enabledExtensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
#ifdef _WIN32
        enabledExtensions.push_back(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);
#endif
        std::vector<const char*> enabledLayers;

        VkInstanceCreateInfo vkici = {
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .pApplicationInfo = {},
            .enabledLayerCount = 0,
            .ppEnabledLayerNames = {},
            .enabledExtensionCount = {},
            .ppEnabledExtensionNames = {},
        };
        auto instancecreatenext = &vkici.pNext;

        auto doi = std::ranges::find_if(exts, [](const auto& e) {
            return strcmp(e.extensionName, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) == 0;
            });

        VkDebugUtilsMessengerCreateInfoEXT dumci{};
        if (doi != exts.end()) {
            _debug_utils = true;
            dumci = {
                .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
                .pNext = nullptr,
                .flags = 0,
                .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                    VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
                .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT,
                .pfnUserCallback = vkDebugLogCb,
                .pUserData = nullptr,

            };
            enabledExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
            *instancecreatenext = (const void*)&dumci;
            instancecreatenext = &dumci.pNext;
        }

        uint32_t instanceLayerPropCount = 0;
        VK_CHECK(vkEnumerateInstanceLayerProperties(&instanceLayerPropCount, nullptr));
        std::vector<VkLayerProperties> instanceLayerProps(instanceLayerPropCount);
        VK_CHECK(vkEnumerateInstanceLayerProperties(&instanceLayerPropCount, instanceLayerProps.data()));

        VkLayerSettingsCreateInfoEXT vvl_info{};
        std::vector<VkLayerSettingEXT> vvl_settings{};
        const char* vvl_layer_name = "VK_LAYER_KHRONOS_validation";
        const char* setting_debug_action[] = { "VK_DBG_LAYER_ACTION_CALLBACK" };
        const char* setting_report_flags[] = { "info", "warn", "perf", "error", "debug" };

        auto vvl_it = std::ranges::find_if(instanceLayerProps, [&](const auto& i) {
            return strcmp(i.layerName, vvl_layer_name) == 0;
        });

        if (vvl_it != instanceLayerProps.end()) {
            setValidationLayerEnvVar();

            const VkBool32 setting_validate_core = VK_TRUE;
            const VkBool32 setting_validate_sync = VK_TRUE;
            const VkBool32 setting_thread_safety = VK_TRUE;
            const VkBool32 setting_enable_message_limit = VK_TRUE;
            const int32_t setting_duplicate_message_limit = 3;

            vvl_settings = {
                { vvl_layer_name, "validate_core", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1, &setting_validate_core },
                { vvl_layer_name, "validate_sync", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1, &setting_validate_sync },
                { vvl_layer_name, "thread_safety", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1, &setting_thread_safety },
                { vvl_layer_name, "debug_action", VK_LAYER_SETTING_TYPE_STRING_EXT, 1, setting_debug_action },
                { vvl_layer_name, "report_flags", VK_LAYER_SETTING_TYPE_STRING_EXT, static_cast<uint32_t>(std::size(setting_report_flags)), setting_report_flags },
                { vvl_layer_name, "enable_message_limit", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1, &setting_enable_message_limit },
                { vvl_layer_name, "duplicate_message_limit", VK_LAYER_SETTING_TYPE_INT32_EXT, 1, &setting_duplicate_message_limit } };

            const VkLayerSettingsCreateInfoEXT layerSettingsCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT,
                .pNext = nullptr,
                .settingCount = (uint32_t)vvl_settings.size(),
                .pSettings = vvl_settings.data(),
            };

            enabledLayers.push_back(vvl_layer_name);

            *instancecreatenext = (const void*)&vvl_info;
            instancecreatenext = &vvl_info.pNext;
        }
        else {
            LOG_E("validation layer not supported");
        }

        auto prio = std::ranges::find_if(exts, [](const auto& e) {
            return strcmp(e.extensionName, VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME) == 0;
        });
        if (prio != exts.end()) {
            enabledExtensions.push_back(VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME);
        }

        VkApplicationInfo appinfo = {
            .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pNext = nullptr,
            .pApplicationName = "Planet",
            .applicationVersion = 1,
            .pEngineName = "Planet",
            .engineVersion = 1,
            .apiVersion = VK_VERSION_1_4
        };

        vkici.pApplicationInfo = &appinfo;
        vkici.enabledExtensionCount = (uint32_t)enabledExtensions.size();
        vkici.ppEnabledExtensionNames = enabledExtensions.data();
        vkici.enabledLayerCount = (uint32_t)enabledLayers.size();
        vkici.ppEnabledLayerNames = enabledLayers.data();

        VK_CHECK(vkCreateInstance(&vkici, nullptr, &_instance));
        if (!_instance)
            throw std::runtime_error("instance create failed");

        volkLoadInstance(_instance);

        VkSurfaceKHR surface{};
#ifdef _WIN32
        VkWin32SurfaceCreateInfoKHR surfaceInfo = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR };
        surfaceInfo.hinstance = (HINSTANCE)GetModuleHandle(nullptr);
        surfaceInfo.hwnd = (HWND)windowHandle;
        VkResult result = vkCreateWin32SurfaceKHR(_instance, &surfaceInfo, nullptr, &surface);
        assert(result == VK_SUCCESS);
#endif
        if (!surface)
            throw std::runtime_error("invalid surface");

        auto pd = getPhysDevice();
        if (!pd)
            throw std::runtime_error("get physdev failed");

        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(pd, &props);
        LOG_D("using physdev: {}", props.deviceName);

        _device = std::make_unique<VkDevice>(_rm, _instance, pd, surface, _debug_utils);

        vkDestroySurfaceKHR(_instance, surface, nullptr);
    }

    RenderDevice* VkBackend::getRenderDevice() {
        return _device.get();
    }

    void VkBackend::printDeviceInfo() {

    }

    Swapchain* VkBackend::createSwapchainForWindow(const SwapchainDesc& swapchainDesc, RenderDevice* device, void* windowHandle) {

    }

    VkPhysicalDevice VkBackend::getPhysDevice() {
        uint32_t dc{};
        VK_CHECK(vkEnumeratePhysicalDevices(_instance, &dc, nullptr));
        std::vector<VkPhysicalDevice> physicalDevices(dc);
        VK_CHECK(vkEnumeratePhysicalDevices(_instance, &dc, physicalDevices.data()));

        // idk just grab first for now
        return dc > 0 ? physicalDevices[0] : nullptr;
    }
}