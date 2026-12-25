#pragma once

#include "RenderDevice.h"
#include "VkContext.h"
#include "VkShaderLibrary.h"
#include "VkResources.h"
#include "ResourceManager.h"
#include "ResourceTypes.h"
#include "VkCache.h"
#include "VkDebug.h"

#include <slang.h>
#include <slang-com-ptr.h>
#include <vma/vk_mem_alloc.h>

#include <memory>

namespace gfx {
    class VkDevice final : public RenderDevice {
    private:
        ResourceManager* _rm{};
        std::unique_ptr<VkDebugUtils> _du;
        VmaAllocator _vma{};
        VkPhysicalDevice _physdev{};
        ::VkDevice _dev{};
        VmaVulkanFunctions _vmafuncs;

        uint32_t _gpuQueueIdx{UINT32_MAX};
        uint32_t _presQueueIdx{UINT32_MAX};
        uint32_t _sparseQueueIdx{UINT32_MAX};
        uint32_t _transQueueIdx{UINT32_MAX};

        VkQueue _graphicsQueue{};
        VkQueue _presentQueue{};
        VkQueue _sparseQueue{};

        VkCommandPool _transCmdPool{};
        VkCommandBuffer _transCmdBuf{};
        VkFence _transFence{};

        VkDescriptorPool _descpool{};
        VkDescriptorSetLayout _desclayout{};

        Slang::ComPtr<slang::IGlobalSession> _slangGlobalSesh;
        Slang::ComPtr<slang::ISession> _slangSesh;
        VkShaderLibrary _shaderLibrary;
        VkSampler _defaultSampler{};
    public:
        VkDevice() = delete;
        VkDevice(ResourceManager* resourceManager, VkInstance instance, VkPhysicalDevice physdev, VkSurfaceKHR surface, bool debug_utils);
        ~VkDevice();

        RenderDeviceApi GetDeviceApi() final { return RenderDeviceApi::Vulkan; };

        BufferId AllocateBuffer(const BufferDesc& desc, const void* initialData) final;

        ShaderId GetShader(ShaderType type, const std::string& functionName) final;
        void AddOrUpdateShaders(const std::vector<ShaderData>& shaderData) final;

        PipelineStateId CreatePipelineState(const PipelineStateDesc& desc) final;

        TextureId CreateTexture2D(PixelFormat format, TextureUsageFlags usage, uint32_t width, uint32_t height, void* data, const std::string& debugName = "") final;
        TextureId CreateTextureArray(PixelFormat format, uint32_t levels, uint32_t width, uint32_t height,
            uint32_t depth, const std::string& debugName) final;

        TextureId CreateTextureCube(PixelFormat format, uint32_t width, uint32_t height, void** data, const std::string& debugName) final;
        VertexLayoutId CreateVertexLayout(const VertexLayoutDesc& layoutDesc) final;

        RenderPassId CreateRenderPass(const RenderPassInfo& renderPassInfo) final;
        CommandBuffer* CreateCommandBuffer() final;
        void UpdateTexture(TextureId textureId, uint32_t slice, const void* srcData) final;
        void Submit(const std::vector<CommandBuffer*>& cmdBuffers) final;

        uint8_t* MapMemory(BufferId buffer, BufferAccess) final;
        void UnmapMemory(BufferId buffer) final;

        void DestroyResource(ResourceId resourceId) final {};

    private:
        VkShaderFunctionDesc CreateShader(ShaderType type, const std::string& source, const std::string& name);
        void GetShaderLayout(ShaderType stype, Slang::ComPtr<slang::IComponentType>, VkShaderFunctionDesc& desc);
    };
}