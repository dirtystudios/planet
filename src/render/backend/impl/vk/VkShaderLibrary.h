#pragma once

#include "RenderDevice.h"

#include <slang.h>
#include <slang-com-ptr.h>

#include <volk.h>

#include <cstdint>
#include <unordered_map>

namespace gfx {
    struct VkShaderFunctionDesc : public ShaderFunctionDesc {
        Slang::ComPtr<slang::IModule> smodule;
        Slang::ComPtr<slang::IBlob> spirvCode;
        VkDescriptorSetLayout vkLayout{};
        std::unordered_map<uint32_t, uint32_t> textobind;
    };

    class VkShaderLibrary : public ShaderLibrary {
    private:
        std::unordered_map<ShaderId, VkShaderFunctionDesc> _shaders;
    public:
        void AddShader(ShaderId shaderId, VkShaderFunctionDesc&& desc);
        ShaderId GetShader(ShaderType type, const std::string& functionName) override;
    };
}
