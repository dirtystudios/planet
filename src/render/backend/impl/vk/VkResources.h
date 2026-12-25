#pragma once

#include "BufferAccessFlags.h"
#include "BufferUsageFlags.h"
#include "PrimitiveType.h"
#include "ShaderType.h"
#include "RenderPassInfo.h"
#include "TextureUsage.h"
#include "Resource.h"

#include "volk.h"

#include <vma/vk_mem_alloc.h>

namespace gfx {
    struct BufferVk : public Resource {
        BufferAccessFlags accessFlags;
        BufferUsageFlags usageFlags;
        size_t size{};
        VkBuffer buf{};
        VmaAllocation alloc{};
        VkBuffer stagingBuf{};
    };

    struct ShaderVk : public Resource {};
}