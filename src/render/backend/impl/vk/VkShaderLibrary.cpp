#include "VkShaderLibrary.h"

#include <ranges>

namespace gfx {
    void VkShaderLibrary::AddShader(ShaderId shaderId, VkShaderFunctionDesc&& desc) {
        auto [it, inserted] = _shaders.try_emplace(shaderId, std::move(desc));
        if (!inserted) {
            throw new std::runtime_error("insert failed");
        }

    }

    ShaderId VkShaderLibrary::GetShader(ShaderType type, const std::string& functionName) {
        for (const auto& [key,value] : _shaders) {
            if (value.type == type && value.functionName == functionName)
                return key;
        }
        return 0;
    }
}