#include "VkDevice.h"
#include "VkDebug.h"

#include <stdexcept>

namespace gfx {
    VkDevice::VkDevice(ResourceManager* rm, VkInstance instance, VkPhysicalDevice physdev, VkSurfaceKHR surface, bool debug_utils) : _rm(rm), _physdev(physdev) {
        uint32_t physicalDeviceExtensionPropertyCount = 0;
        VK_CHECK(vkEnumerateDeviceExtensionProperties(_physdev, nullptr, &physicalDeviceExtensionPropertyCount, nullptr));
        std::vector<VkExtensionProperties> pdep{ physicalDeviceExtensionPropertyCount };
        VK_CHECK(vkEnumerateDeviceExtensionProperties(_physdev, nullptr, &physicalDeviceExtensionPropertyCount, pdep.data()));

        auto c = std::ranges::find_if(pdep, [](const auto& c) {
            return strcmp(c.extensionName, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME) == 0;
            });
        if (c == pdep.end())
            throw std::runtime_error("no mem budget ext");
        c = std::ranges::find_if(pdep, [](const auto& c) {
            return strcmp(c.extensionName, VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME) == 0;
            });
        if (c == pdep.end())
            throw std::runtime_error("no mem prio ext");

        auto pnextpushfront = [](auto mainStruct, auto newStruct) {
            newStruct->pNext = mainStruct->pNext;
            mainStruct->pNext = newStruct;
            };

        VkPhysicalDeviceProperties2 props2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };

        VkPhysicalDeviceVulkan11Properties pdv11props = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_PROPERTIES };
        VkPhysicalDeviceVulkan12Properties pdv12props = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES };
        pnextpushfront(&props2, &pdv11props);
        pnextpushfront(&props2, &pdv12props);
        vkGetPhysicalDeviceProperties2(_physdev, &props2);

        VkPhysicalDeviceFeatures2 pdef = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };

        VkPhysicalDeviceBufferDeviceAddressFeaturesKHR pdebdaf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_KHR };
        pnextpushfront(&pdef, &pdebdaf);
        VkPhysicalDeviceMemoryPriorityFeaturesEXT pdevpf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PRIORITY_FEATURES_EXT };
        pnextpushfront(&pdef, &pdevpf);
        VkPhysicalDeviceMaintenance5FeaturesKHR pdem5 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_5_FEATURES_KHR };
        pnextpushfront(&pdef, &pdem5);
        auto fdi = VkPhysicalDeviceDescriptorIndexingFeatures{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES };
        pnextpushfront(&pdef, &fdi);
        vkGetPhysicalDeviceFeatures2(_physdev, &pdef);

        if (!pdef.features.sparseBinding)
            throw std::runtime_error("no sparse binding");
        if (!pdebdaf.bufferDeviceAddress)
            throw std::runtime_error("no bda");
        if (!pdevpf.memoryPriority)
            throw std::runtime_error("no memprio");
        if (!pdem5.maintenance5)
            throw std::runtime_error("no m5");

        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(_physdev, &queueFamilyCount, nullptr);
        assert(queueFamilyCount > 0);
        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(_physdev, &queueFamilyCount, queueFamilies.data());

        for (uint32_t i = 0; i < queueFamilyCount; ++i) {
            if (queueFamilies[i].queueCount > 0) {
                const uint32_t flagsForGraphicsQueue = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
                if ((_gpuQueueIdx == UINT32_MAX) &&
                    ((queueFamilies[i].queueFlags & flagsForGraphicsQueue) == flagsForGraphicsQueue))
                {
                    _gpuQueueIdx = i;
                }

                if ((_transQueueIdx == UINT32_MAX) && ((queueFamilies[i].queueFlags & VK_QUEUE_TRANSFER_BIT) != 0))
                {
                    _transQueueIdx = i;
                }

                VkBool32 surfaceSupported = 0;
                VkResult res = vkGetPhysicalDeviceSurfaceSupportKHR(_physdev, i, surface, &surfaceSupported);
                if ((res >= 0) && (surfaceSupported == VK_TRUE))
                {
                    _presQueueIdx = i;
                }

                if (_sparseQueueIdx == UINT32_MAX &&
                    (queueFamilies[i].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT) != 0)
                {
                    _sparseQueueIdx = i;
                }
                if (_transQueueIdx == UINT32_MAX &&
                    (queueFamilies[i].queueFlags & VK_QUEUE_TRANSFER_BIT) != 0)
                    _transQueueIdx = i;
            }
        }

        assert(_gpuQueueIdx != UINT32_MAX);

        // Create logical device

        const float queuePriority = 1.f;

        VkDeviceQueueCreateInfo queueCreateInfo[4] = {};
        uint32_t queueCount = 1;
        queueCreateInfo[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfo[0].queueFamilyIndex = _gpuQueueIdx;
        queueCreateInfo[0].queueCount = 1;
        queueCreateInfo[0].pQueuePriorities = &queuePriority;

        if (_presQueueIdx != _gpuQueueIdx)
        {

            queueCreateInfo[queueCount].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueCreateInfo[queueCount].queueFamilyIndex = _presQueueIdx;
            queueCreateInfo[queueCount].queueCount = 1;
            queueCreateInfo[queueCount].pQueuePriorities = &queuePriority;
            ++queueCount;
        }

        if (_sparseQueueIdx != _gpuQueueIdx &&
            _sparseQueueIdx != _presQueueIdx)
        {

            queueCreateInfo[queueCount].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueCreateInfo[queueCount].queueFamilyIndex = _sparseQueueIdx;
            queueCreateInfo[queueCount].queueCount = 1;
            queueCreateInfo[queueCount].pQueuePriorities = &queuePriority;
            ++queueCount;
        }
        if (_transQueueIdx != _gpuQueueIdx)
        {
            queueCreateInfo[queueCount].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueCreateInfo[queueCount].queueFamilyIndex = _transQueueIdx;
            queueCreateInfo[queueCount].queueCount = 1;
            queueCreateInfo[queueCount].pQueuePriorities = &queuePriority;
            ++queueCount;
        }

        std::vector<const char*> deviceExts;
        deviceExts.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
        deviceExts.push_back(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
        deviceExts.push_back(VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME);

        VkPhysicalDeviceFeatures2 deviceFeatures = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
        deviceFeatures.features.samplerAnisotropy = VK_TRUE;
        deviceFeatures.features.sparseBinding = VK_TRUE;

        pdebdaf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_KHR };
        pdebdaf.bufferDeviceAddress = VK_TRUE;
        pnextpushfront(&deviceFeatures, &pdebdaf);
        pnextpushfront(&deviceFeatures, &pdevpf);
        pdem5 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_5_FEATURES_KHR };
        pdem5.maintenance5 = VK_TRUE;
        pnextpushfront(&deviceFeatures, &pdem5);
        pnextpushfront(&deviceFeatures, &fdi);

        VkDeviceCreateInfo deviceCreateInfo = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
        deviceCreateInfo.pNext = &deviceFeatures;
        deviceCreateInfo.enabledLayerCount = 0;
        deviceCreateInfo.ppEnabledLayerNames = nullptr;
        deviceCreateInfo.enabledExtensionCount = (uint32_t)deviceExts.size();
        deviceCreateInfo.ppEnabledExtensionNames = !deviceExts.empty() ? deviceExts.data() : nullptr;
        deviceCreateInfo.queueCreateInfoCount = queueCount;
        deviceCreateInfo.pQueueCreateInfos = queueCreateInfo;

        VK_CHECK(vkCreateDevice(_physdev, &deviceCreateInfo, nullptr, &_dev));
        volkLoadDevice(_dev);

        _du = std::make_unique<VkDebugUtils>(_dev, debug_utils);
        _du->setObjectName(VK_OBJECT_TYPE_DEVICE, (uint64_t)_dev, "device");
        _du->setObjectName(VK_OBJECT_TYPE_INSTANCE, (uint64_t)instance, "instance");
        _du->setObjectName(VK_OBJECT_TYPE_PHYSICAL_DEVICE, (uint64_t)_physdev, "physDevice");

        VmaAllocatorCreateInfo ai{};
        ai.physicalDevice = _physdev;
        ai.device = _dev;
        ai.instance = instance;
        ai.vulkanApiVersion = VK_API_VERSION_1_4;
        ai.flags =
            VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT |
            VMA_ALLOCATOR_CREATE_EXT_MEMORY_PRIORITY_BIT |
            VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT |
            VMA_ALLOCATOR_CREATE_KHR_MAINTENANCE5_BIT;

        vmaImportVulkanFunctionsFromVolk(&ai, &_vmafuncs);

        VK_CHECK(vmaCreateAllocator(&ai, &_vma));

        vkGetDeviceQueue(_dev, _gpuQueueIdx, 0, &_graphicsQueue);
        vkGetDeviceQueue(_dev, _presQueueIdx, 0, &_presentQueue);
        vkGetDeviceQueue(_dev, _sparseQueueIdx, 0, &_sparseQueue);
        _du->setObjectName(VK_OBJECT_TYPE_QUEUE, (uint64_t)_graphicsQueue, "graphicsQueue");
        _du->setObjectName(VK_OBJECT_TYPE_QUEUE, (uint64_t)_presentQueue, "presentQueue");
        _du->setObjectName(VK_OBJECT_TYPE_QUEUE, (uint64_t)_sparseQueue, "sparseQueue");

        VkCommandPoolCreateInfo commandPoolInfo = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
        commandPoolInfo.queueFamilyIndex = _transQueueIdx;
        commandPoolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        VK_CHECK(vkCreateCommandPool(_dev, &commandPoolInfo, nullptr, &_transCmdPool));
        _du->setObjectName(VK_OBJECT_TYPE_COMMAND_POOL, (uint64_t)_transCmdPool, "_transCmdPool");

        VkCommandBufferAllocateInfo commandBufferInfo = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
        commandBufferInfo.commandPool = _transCmdPool;
        commandBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commandBufferInfo.commandBufferCount = 1;
        VK_CHECK(vkAllocateCommandBuffers(_dev, &commandBufferInfo, &_transCmdBuf));
        _du->setObjectName(VK_OBJECT_TYPE_COMMAND_BUFFER, (uint64_t)_transCmdBuf, "_transCmdBuf");

        VkFenceCreateInfo fenceInfo = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        VK_CHECK(vkCreateFence(_dev, &fenceInfo, nullptr, &_transFence));
        _du->setObjectName(VK_OBJECT_TYPE_FENCE, (uint64_t)_transFence, "_transFence");

        std::vector<VkDescriptorPoolSize> poolsizes = {
            { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 100 },
            { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 100 },
            { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 100 },
            { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 100 },
        };

        /*VkDescriptorPoolCreateInfo dpci = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .pNext = nullptr,
            .flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,
            .maxSets = 1,
            .poolSizeCount = poolsizes.size(),
            .pPoolSizes = poolsizes.data(),
        };
        VK_CHECK(vkCreateDescriptorPool(_dev, &dpci, nullptr, &_descpool));

        std::vector<VkDescriptorBindingFlags> bindingflags;
        std::vector<VkDescriptorSetLayoutBinding> bindings;
        for (uint32_t i = 0; i < poolsizes.size(); ++i) {
            const auto& ci = poolsizes.at(i);
            bindings.push_back(VkDescriptorSetLayoutBinding{
                .binding = i,
                .descriptorType = ci.type,
                .descriptorCount = ci.descriptorCount,
                .stageFlags = VK_SHADER_STAGE_ALL,
            });
            bindingflags.push_back(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT);
        }

        VkDescriptorSetLayoutBindingFlagsCreateInfo setlayoutbindingsflags{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
            .pNext = nullptr,
            .bindingCount = bindingflags.size(),
            .pBindingFlags = bindingflags.data(),
        };

        VkDescriptorSetLayoutCreateInfo vkslci{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .pNext = &setlayoutbindingsflags,
            .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
            .bindingCount = bindings.size(),
            .pBindings = bindings.data(),
        };
        VK_CHECK(vkCreateDescriptorSetLayout(_dev, &vkslci, nullptr, &_desclayout));*/
        VkDescriptorPoolCreateInfo dpci = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .maxSets = 128,
            .poolSizeCount = (uint32_t)poolsizes.size(),
            .pPoolSizes = poolsizes.data(),
        };
        VK_CHECK(vkCreateDescriptorPool(_dev, &dpci, nullptr, &_descpool));
        _du->setObjectName(VK_OBJECT_TYPE_DESCRIPTOR_POOL, reinterpret_cast<std::uint64_t>(_descpool), "_descpool");

        VkSamplerCreateInfo sci{};
        sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        sci.pNext = nullptr;
        sci.flags = 0;
        sci.magFilter = VK_FILTER_LINEAR;
        sci.minFilter = VK_FILTER_LINEAR;
        sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sci.mipLodBias = 0.0f;
        sci.anisotropyEnable = VK_FALSE;
        sci.maxAnisotropy = 1.0f; // Must be >= 1.0f when anisotropy is enabled; 1.0f is safe when disabled
        sci.compareEnable = VK_FALSE;
        sci.compareOp = VK_COMPARE_OP_ALWAYS;
        sci.minLod = 0.0f;
        sci.maxLod = VK_LOD_CLAMP_NONE; // Or 0.0f if you aren't using mipmaps
        sci.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        sci.unnormalizedCoordinates = VK_FALSE;

        VK_CHECK(vkCreateSampler(_dev, &sci, nullptr, &_defaultSampler));

        SlangGlobalSessionDesc gdesc = {};
        if (!slang::createGlobalSession(&gdesc, _slangGlobalSesh.writeRef()))
            throw new std::runtime_error("slang gsesh errord");

        slang::TargetDesc targetDesc = {};
        targetDesc.format = SLANG_SPIRV;
        targetDesc.profile = _slangGlobalSesh->findProfile("spirv_1_6");

        slang::SessionDesc sessionDesc = {};
        sessionDesc.targets = &targetDesc;
        sessionDesc.targetCount = 1;
        if (!_slangGlobalSesh->createSession(sessionDesc, _slangSesh.writeRef()))
            throw new std::runtime_error("slang createsesh error");

    }

    VkDevice::~VkDevice() {
        vkDestroyDescriptorPool(_dev, _descpool, nullptr);

        vkDestroyFence(_dev, _transFence, nullptr);
        vkFreeCommandBuffers(_dev, _transCmdPool, 1, &_transCmdBuf);
        vkDestroyCommandPool(_dev, _transCmdPool, nullptr);

        vmaDestroyAllocator(_vma);
        vkDestroyDevice(_dev, nullptr);
    }

    BufferId VkDevice::AllocateBuffer(const BufferDesc& desc, const void* initialData) {
        VkBufferUsageFlags flags{};
        if (desc.usageFlags & BufferUsageFlags::VertexBufferBit)
            flags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        if (desc.usageFlags & BufferUsageFlags::IndexBufferBit)
            flags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
        if (desc.usageFlags & BufferUsageFlags::ConstantBufferBit)
            flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;

        VkBufferCreateInfo bci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bci.size = desc.size;
        bci.usage = flags | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

        VmaAllocationCreateInfo allocCreateInfo = {};
        allocCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;
        allocCreateInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT;

        VkBuffer buf;
        VmaAllocation alloc;
        VmaAllocationInfo allocInfo;
        VK_CHECK(vmaCreateBuffer(_vma, &bci, &allocCreateInfo, &buf, &alloc, &allocInfo));
        vmaSetAllocationName(_vma, alloc, desc.debugName.data());
        _du->setObjectName(VK_OBJECT_TYPE_BUFFER, (uint64_t)buf, desc.debugName.data());

        VkMemoryPropertyFlags memPropFlags;
        vmaGetAllocationMemoryProperties(_vma, alloc, &memPropFlags);

        VkBuffer stagingBuf{};

        if (memPropFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
            // The Allocation ended up in a mappable memory.
            // Calling vmaCopyMemoryToAllocation() does vmaMapMemory(), memcpy(), vmaUnmapMemory(), and vmaFlushAllocation().
            VK_CHECK(vmaCopyMemoryToAllocation(_vma, initialData, alloc, 0, desc.size));

            VkBufferMemoryBarrier bufMemBarrier = { VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER };
            bufMemBarrier.srcAccessMask = VK_ACCESS_HOST_WRITE_BIT;
            bufMemBarrier.dstAccessMask = VK_ACCESS_UNIFORM_READ_BIT;
            bufMemBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            bufMemBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            bufMemBarrier.buffer = buf;
            bufMemBarrier.offset = 0;
            bufMemBarrier.size = VK_WHOLE_SIZE;

            // It's important to insert a buffer memory barrier here to ensure writing to the buffer has finished.
            vkCmdPipelineBarrier(_transCmdBuf, VK_PIPELINE_STAGE_HOST_BIT, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,
                0, 0, nullptr, 1, &bufMemBarrier, 0, nullptr);
        }
        else {
            // have to use staging buffer :(
                // Allocation ended up in a non-mappable memory - a transfer using a staging buffer is required.
            VkBufferCreateInfo stagingBufCreateInfo = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
            stagingBufCreateInfo.size = desc.size;
            stagingBufCreateInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

            VmaAllocationCreateInfo stagingAllocCreateInfo = {};
            stagingAllocCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;
            stagingAllocCreateInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                VMA_ALLOCATION_CREATE_MAPPED_BIT;

            VmaAllocation stagingAlloc;
            VmaAllocationInfo stagingAllocInfo;
            VK_CHECK(vmaCreateBuffer(_vma, &stagingBufCreateInfo, &stagingAllocCreateInfo,
                &stagingBuf, &stagingAlloc, &stagingAllocInfo));

            if (initialData) {

                // Calling vmaCopyMemoryToAllocation() does vmaMapMemory(), memcpy(), vmaUnmapMemory(), and vmaFlushAllocation().
                VK_CHECK(vmaCopyMemoryToAllocation(_vma, initialData, stagingAlloc, 0, desc.size));

                VkBufferMemoryBarrier bufMemBarrier = { VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER };
                bufMemBarrier.srcAccessMask = VK_ACCESS_HOST_WRITE_BIT;
                bufMemBarrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
                bufMemBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                bufMemBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                bufMemBarrier.buffer = stagingBuf;
                bufMemBarrier.offset = 0;
                bufMemBarrier.size = VK_WHOLE_SIZE;

                // Insert a buffer memory barrier to make sure writing to the staging buffer has finished.
                vkCmdPipelineBarrier(_transCmdBuf, VK_PIPELINE_STAGE_HOST_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                    0, 0, nullptr, 1, &bufMemBarrier, 0, nullptr);

                VkBufferCopy bufCopy = {
                    0, // srcOffset
                    0, // dstOffset,
                    desc.size, // size
                };

                vkCmdCopyBuffer(_transCmdBuf, stagingBuf, buf, 1, &bufCopy);

                VkBufferMemoryBarrier bufMemBarrier2 = { VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER };
                bufMemBarrier2.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                bufMemBarrier2.dstAccessMask = VK_ACCESS_UNIFORM_READ_BIT; // We created a uniform buffer
                bufMemBarrier2.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                bufMemBarrier2.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                bufMemBarrier2.buffer = buf;
                bufMemBarrier2.offset = 0;
                bufMemBarrier2.size = VK_WHOLE_SIZE;

                // Make sure copying from staging buffer to the actual buffer has finished by inserting a buffer memory barrier.
                vkCmdPipelineBarrier(_transCmdBuf, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,
                    0, 0, nullptr, 1, &bufMemBarrier2, 0, nullptr);
            }
        }

        auto* bufvk = new BufferVk();
        bufvk->accessFlags = desc.accessFlags;
        bufvk->usageFlags = desc.usageFlags;
        bufvk->size = desc.size;
        bufvk->buf = buf;
        bufvk->alloc = alloc;
        bufvk->stagingBuf = stagingBuf;

        return _rm->AddResource(bufvk);
    }

    ShaderId VkDevice::GetShader(ShaderType type, const std::string& functionName) {
        return _shaderLibrary.GetShader(type, functionName);
    }

    void VkDevice::AddOrUpdateShaders(const std::vector<ShaderData>& shaderData) {
        for (const ShaderData& shaderData : shaderData) {
            assert(shaderData.type == ShaderDataType::Source);

            std::string funcName = shaderData.name.substr(0, shaderData.name.length() - 6);
            if (_shaderLibrary.GetShader(ShaderType::PixelShader, funcName) != 0) {
                assert(false);
                continue;
            }
            if (_shaderLibrary.GetShader(ShaderType::VertexShader, funcName) != 0) {
                assert(false);
                continue;
            }

            {
                auto vksfdps = CreateShader(ShaderType::PixelShader, std::string(reinterpret_cast<const char*>(shaderData.data), shaderData.len), funcName);
                assert(vksfdps.smodule);
                _shaderLibrary.AddShader(_rm->AddResource(new ShaderVk()), std::move(vksfdps));
            }
            {
                auto vksfdvs = CreateShader(ShaderType::VertexShader, std::string(reinterpret_cast<const char*>(shaderData.data), shaderData.len), funcName);
                assert(vksfdvs.smodule);
                _shaderLibrary.AddShader(_rm->AddResource(new ShaderVk()), std::move(vksfdvs));
            }
        }
    }

    VkShaderFunctionDesc VkDevice::CreateShader(ShaderType type, const std::string& source, const std::string& name) {
        VkShaderFunctionDesc ret{};
        ret.type = type;
        ret.functionName = name;
        {
            Slang::ComPtr<slang::IBlob> diagnosticsBlob;
            const auto path = name + ".slang";
            ret.smodule = _slangSesh->loadModuleFromSourceString(name.data(), path.data(), source.data(), diagnosticsBlob.writeRef());
            if (diagnosticsBlob) {
                LOG_E("Diag info for {}: {}", name, (const char*)diagnosticsBlob->getBufferPointer());
            }
            if (!ret.smodule)
            {
                throw new std::runtime_error("module error");
            }
        }
        Slang::ComPtr<slang::IEntryPoint> entryPoint;
        ret.entryPoint = name;
        switch (type) {
        case ShaderType::PixelShader:
            ret.entryPoint += "PS";
            break;
        case ShaderType::VertexShader:
            ret.entryPoint += "VS";
            break;
        default:
            assert(false);
        }

        {
            ret.smodule->findEntryPointByName(ret.entryPoint.data(), entryPoint.writeRef());
            if (!entryPoint)
            {
                LOG_E("Error getting entry point: {}", ret.entryPoint);
                return ret;
            }
        }

        std::array<slang::IComponentType*, 2> componentTypes =
        {
            ret.smodule,
            entryPoint
        };

        Slang::ComPtr<slang::IComponentType> composedProgram;
        {
            Slang::ComPtr<slang::IBlob> diagnosticsBlob;
            SlangResult result = _slangSesh->createCompositeComponentType(
                componentTypes.data(),
                componentTypes.size(),
                composedProgram.writeRef(),
                diagnosticsBlob.writeRef());
            if (diagnosticsBlob) {
                LOG_E("Diag info for {}: {}", name, (const char*)diagnosticsBlob->getBufferPointer());
            }
            if (!result)
            {
                throw new std::runtime_error(fmt::format("slang createCompositeComponentType failed: {}", result));
            }
        }
        Slang::ComPtr<slang::IComponentType> linkedProgram;
        {
            Slang::ComPtr<slang::IBlob> diagnosticsBlob;
            SlangResult result = composedProgram->link(
                linkedProgram.writeRef(),
                diagnosticsBlob.writeRef());
            if (diagnosticsBlob) {
                LOG_E("Diag info for {}: {}", name, (const char*)diagnosticsBlob->getBufferPointer());
            }
            if (!result)
            {
                throw new std::runtime_error(fmt::format("slang link failed: {}", result));
            }
        }

        {
            Slang::ComPtr<slang::IBlob> diagnosticsBlob;
            SlangResult result = linkedProgram->getEntryPointCode(
                0,
                0,
                ret.spirvCode.writeRef(),
                diagnosticsBlob.writeRef());
            if (diagnosticsBlob) {
                LOG_E("Diag info for {}: {}", name, (const char*)diagnosticsBlob->getBufferPointer());
            }
            if (!result)
            {
                throw new std::runtime_error(fmt::format("slang spirv code failed: {}", result));
            }
        }

        GetShaderLayout(type, linkedProgram, ret);
        return ret;
    }

    void VkDevice::GetShaderLayout(ShaderType stype, Slang::ComPtr<slang::IComponentType> program, VkShaderFunctionDesc& desc) {
        auto slangtovktype = [](slang::BindingType t) -> VkDescriptorType {
            switch (t) {
            case slang::BindingType::Sampler:
                return VK_DESCRIPTOR_TYPE_SAMPLER;
            case slang::BindingType::Texture:
                return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
            case slang::BindingType::ConstantBuffer:
                return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            default:
                assert(false);
                return VK_DESCRIPTOR_TYPE_MAX_ENUM;
            }
        };

        auto getStageFlag = [](ShaderType t) -> VkShaderStageFlags {
            switch (t) {
            case ShaderType::PixelShader:
                return VK_SHADER_STAGE_FRAGMENT_BIT;
            case ShaderType::VertexShader:
                return VK_SHADER_STAGE_VERTEX_BIT;
            default:
                assert(false);
                return VK_SHADER_STAGE_ALL;
            }
        };

        auto programlayout = program->getLayout();
        auto typelayout = programlayout->getGlobalParamsTypeLayout();

        std::vector<VkDescriptorSetLayoutBinding> bindings;

        for (int i = 0; i < typelayout->getBindingRangeCount(); ++i) {
            auto rangetype = typelayout->getBindingRangeType(i);
            if (rangetype == slang::BindingType::VaryingInput)
                continue;

            VkDescriptorSetLayoutBinding lbinding{};
            auto vktype = slangtovktype(rangetype);
            if (vktype == VK_DESCRIPTOR_TYPE_SAMPLER)
                continue;
            if (vktype == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE) {
                lbinding.pImmutableSamplers = &_defaultSampler;
            }
            lbinding.binding = i;
            lbinding.descriptorType = vktype;
            lbinding.descriptorCount = typelayout->getBindingRangeBindingCount(i);
            lbinding.stageFlags = getStageFlag(stype);

            bindings.push_back(lbinding);
        }

        VkDescriptorSetLayoutCreateInfo ci{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .bindingCount = bindings.size(),
            .pBindings = bindings.data(),
        };
        VK_CHECK(vkCreateDescriptorSetLayout(_dev, &ci, nullptr, &desc.vkLayout));
    }

    PipelineStateId VkDevice::CreatePipelineState(const PipelineStateDesc& desc) {
        asdkljaskld
    }
}