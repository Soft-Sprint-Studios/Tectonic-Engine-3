/*
 * MIT License
 *
 * Copyright (c) 2025-2027 Soft Sprint Studios
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#include "baker_vulkan.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <unordered_map>
#include <vulkan/vulkan.h>

namespace Compiler
{
    namespace
    {
        struct LightGPU
        {
            glm::vec4 posType;
            glm::vec4 colorRadius;
            glm::vec4 dirInner;
            glm::vec4 outerPad;
        };

        struct PushData
        {
            uint32_t texelCount;
            uint32_t lightCount;
            uint32_t giSamples;
            uint32_t passMode;
            uint32_t lmWidth;
            uint32_t lmHeight;
            uint32_t bounceIndex;
            uint32_t csmSun;
            uint32_t albedoEnabled;
            uint32_t pad;
        };

        uint32_t FindMemoryType(const VkPhysicalDeviceMemoryProperties& memProps, uint32_t bits, VkMemoryPropertyFlags flags)
        {
            for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i)
                if ((bits & (1u << i)) && (memProps.memoryTypes[i].propertyFlags & flags) == flags)
                    return i;
            return UINT32_MAX;
        }

        struct Buffer
        {
            VkBuffer buf = VK_NULL_HANDLE;
            VkDeviceMemory mem = VK_NULL_HANDLE;
            VkDeviceAddress addr = 0;
        };

        struct TexRes
        {
            VkImage img = VK_NULL_HANDLE;
            VkImageView view = VK_NULL_HANDLE;
            VkDeviceMemory mem = VK_NULL_HANDLE;
        };

        bool CreateBuffer(VkDevice device, const VkPhysicalDeviceMemoryProperties& memProps, PFN_vkGetBufferDeviceAddress pfnGetAddr,
                          VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags props, Buffer& out)
        {
            if (size == 0)
                size = 16;

            VkBufferCreateInfo bi{};
            bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
            bi.size = size;
            bi.usage = usage;
            bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
            if (vkCreateBuffer(device, &bi, nullptr, &out.buf) != VK_SUCCESS)
                return false;

            VkMemoryRequirements req{};
            vkGetBufferMemoryRequirements(device, out.buf, &req);

            uint32_t typeIdx = FindMemoryType(memProps, req.memoryTypeBits, props);
            if (typeIdx == UINT32_MAX)
                return false;

            VkMemoryAllocateFlagsInfo flagsInfo{};
            flagsInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
            flagsInfo.flags = (usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) ? VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT : 0;

            VkMemoryAllocateInfo ai{};
            ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            ai.pNext = (flagsInfo.flags != 0) ? &flagsInfo : nullptr;
            ai.allocationSize = req.size;
            ai.memoryTypeIndex = typeIdx;
            if (vkAllocateMemory(device, &ai, nullptr, &out.mem) != VK_SUCCESS)
                return false;

            if (vkBindBufferMemory(device, out.buf, out.mem, 0) != VK_SUCCESS)
                return false;

            if (usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
            {
                VkBufferDeviceAddressInfo addrInfo{};
                addrInfo.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
                addrInfo.buffer = out.buf;
                out.addr = pfnGetAddr(device, &addrInfo);
            }
            return true;
        }

        void DestroyBuffer(VkDevice device, Buffer& b)
        {
            if (b.buf)
                vkDestroyBuffer(device, b.buf, nullptr);
            if (b.mem)
                vkFreeMemory(device, b.mem, nullptr);
            b = Buffer{};
        }

        bool UploadBuffer(VkDevice device, Buffer& b, const void* data, size_t bytes)
        {
            if (!data || bytes == 0)
                return true;
            void* mapped = nullptr;
            if (vkMapMemory(device, b.mem, 0, bytes, 0, &mapped) != VK_SUCCESS)
                return false;
            std::memcpy(mapped, data, bytes);
            vkUnmapMemory(device, b.mem);
            return true;
        }

        bool HasExtension(const std::vector<VkExtensionProperties>& exts, const char* name)
        {
            for (const auto& e : exts)
                if (std::strcmp(e.extensionName, name) == 0)
                    return true;
            return false;
        }

        std::vector<char> LoadSPV()
        {
            std::vector<std::filesystem::path> candidates = {"bake_lightmap.spv"};
#ifdef TECTONIC_BAKE_SPV_PATH
            candidates.emplace_back(TECTONIC_BAKE_SPV_PATH);
#endif
            for (const auto& p : candidates)
            {
                std::ifstream f(p, std::ios::binary | std::ios::ate);
                if (!f.is_open())
                    continue;
                auto sz = static_cast<size_t>(f.tellg());
                if (sz == 0 || (sz % 4) != 0)
                    continue;
                std::vector<char> buf(sz);
                f.seekg(0);
                f.read(buf.data(), static_cast<std::streamsize>(sz));
                return buf;
            }
            return {};
        }

        bool SubmitAndWait(VkDevice device, VkQueue queue, VkCommandBuffer cmd, const std::function<void(VkCommandBuffer)>& record)
        {
            VkCommandBufferBeginInfo bi{};
            bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
            if (vkBeginCommandBuffer(cmd, &bi) != VK_SUCCESS)
                return false;
            record(cmd);
            if (vkEndCommandBuffer(cmd) != VK_SUCCESS)
                return false;

            VkFence fence = VK_NULL_HANDLE;
            VkFenceCreateInfo fi{};
            fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
            if (vkCreateFence(device, &fi, nullptr, &fence) != VK_SUCCESS)
                return false;

            VkSubmitInfo si{};
            si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
            si.commandBufferCount = 1;
            si.pCommandBuffers = &cmd;
            bool ok = (vkQueueSubmit(queue, 1, &si, fence) == VK_SUCCESS) &&
                      (vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX) == VK_SUCCESS);
            vkDestroyFence(device, fence, nullptr);
            return ok;
        }
    } // namespace

    bool BakeWithVulkanRT(const std::vector<glm::vec3>& rayPositions, const std::vector<uint32_t>& rayIndices,
                          const std::vector<BakeTriData>& triData, uint32_t lmWidth, uint32_t lmHeight,
                          const std::vector<BakeTexelInput>& texels, const std::vector<BakeLight>& lights, const BakeOptions& opts,
                          const BakeTextureSet& textureSet, std::vector<glm::vec4>& outColor, std::vector<glm::vec4>& outDir,
                          std::vector<glm::vec4>& outAlbedo)
    {
        if (rayIndices.empty() || texels.empty() || triData.empty())
        {
            std::cerr << "Vulkan RT: Nothing to bake.\n";
            return false;
        }

        std::vector<char> spv = LoadSPV();
        if (spv.empty())
        {
            std::cerr << "Vulkan RT: bake_lightmap.spv not found.\n";
            return false;
        }

        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "TectonicBuild";
        appInfo.apiVersion = VK_API_VERSION_1_2;

        VkInstanceCreateInfo ici{};
        ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        ici.pApplicationInfo = &appInfo;

        VkInstance instance = VK_NULL_HANDLE;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS)
        {
            std::cerr << "Vulkan RT: vkCreateInstance failed.\n";
            return false;
        }

        uint32_t gpuCount = 0;
        vkEnumeratePhysicalDevices(instance, &gpuCount, nullptr);
        if (gpuCount == 0)
        {
            std::cerr << "Vulkan RT: No Vulkan GPU found.\n";
            vkDestroyInstance(instance, nullptr);
            return false;
        }

        std::vector<VkPhysicalDevice> gpus(gpuCount);
        vkEnumeratePhysicalDevices(instance, &gpuCount, gpus.data());

        const char* reqExts[] = {
            VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
            VK_KHR_RAY_QUERY_EXTENSION_NAME,
            VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME,
            VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
        };

        VkPhysicalDevice phys = VK_NULL_HANDLE;
        uint32_t queueFamily = UINT32_MAX;

        for (auto candidate : gpus)
        {
            uint32_t extCount = 0;
            vkEnumerateDeviceExtensionProperties(candidate, nullptr, &extCount, nullptr);
            std::vector<VkExtensionProperties> exts(extCount);
            vkEnumerateDeviceExtensionProperties(candidate, nullptr, &extCount, exts.data());

            bool allOk = true;
            for (const char* name : reqExts)
            {
                if (!HasExtension(exts, name))
                {
                    allOk = false;
                    break;
                }
            }
            if (!allOk)
                continue;

            uint32_t qCount = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &qCount, nullptr);
            std::vector<VkQueueFamilyProperties> qProps(qCount);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &qCount, qProps.data());

            for (uint32_t q = 0; q < qCount; ++q)
            {
                if (qProps[q].queueFlags & VK_QUEUE_COMPUTE_BIT)
                {
                    phys = candidate;
                    queueFamily = q;
                    break;
                }
            }
            if (phys)
                break;
        }

        if (!phys)
        {
            std::cerr << "Vulkan RT: No GPU supports VK_KHR_ray_query + VK_KHR_acceleration_structure.\n";
            vkDestroyInstance(instance, nullptr);
            return false;
        }

        VkPhysicalDeviceProperties devProps{};
        vkGetPhysicalDeviceProperties(phys, &devProps);
        std::cout << "Vulkan RT device: " << devProps.deviceName << "\n";

        VkPhysicalDeviceDescriptorIndexingFeatures diSupport{};
        diSupport.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
        VkPhysicalDeviceFeatures2 feat2{};
        feat2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        feat2.pNext = &diSupport;
        vkGetPhysicalDeviceFeatures2(phys, &feat2);
        const bool nonUniformSamplers = diSupport.shaderSampledImageArrayNonUniformIndexing == VK_TRUE;
        if (!nonUniformSamplers)
            std::cout << "Vulkan RT: non-uniform sampler indexing unavailable - GI albedo disabled.\n";

        VkPhysicalDeviceBufferDeviceAddressFeatures bdaFeat{};
        bdaFeat.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES;
        bdaFeat.bufferDeviceAddress = VK_TRUE;

        VkPhysicalDeviceDescriptorIndexingFeatures diFeat{};
        diFeat.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
        diFeat.shaderSampledImageArrayNonUniformIndexing = nonUniformSamplers ? VK_TRUE : VK_FALSE;
        bdaFeat.pNext = &diFeat;

        VkPhysicalDeviceAccelerationStructureFeaturesKHR asFeat{};
        asFeat.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
        asFeat.accelerationStructure = VK_TRUE;
        asFeat.pNext = &bdaFeat;

        VkPhysicalDeviceRayQueryFeaturesKHR rqFeat{};
        rqFeat.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
        rqFeat.rayQuery = VK_TRUE;
        rqFeat.pNext = &asFeat;

        float qPrio = 1.0f;
        VkDeviceQueueCreateInfo qci{};
        qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        qci.queueFamilyIndex = queueFamily;
        qci.queueCount = 1;
        qci.pQueuePriorities = &qPrio;

        VkDeviceCreateInfo dci{};
        dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        dci.pNext = &rqFeat;
        dci.queueCreateInfoCount = 1;
        dci.pQueueCreateInfos = &qci;
        dci.enabledExtensionCount = static_cast<uint32_t>(sizeof(reqExts) / sizeof(reqExts[0]));
        dci.ppEnabledExtensionNames = reqExts;

        VkDevice device = VK_NULL_HANDLE;
        if (vkCreateDevice(phys, &dci, nullptr, &device) != VK_SUCCESS)
        {
            std::cerr << "Vulkan RT: vkCreateDevice failed.\n";
            vkDestroyInstance(instance, nullptr);
            return false;
        }

        auto pfnGetAddr = reinterpret_cast<PFN_vkGetBufferDeviceAddress>(vkGetDeviceProcAddr(device, "vkGetBufferDeviceAddress"));
        auto pfnCreateAS =
            reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(vkGetDeviceProcAddr(device, "vkCreateAccelerationStructureKHR"));
        auto pfnDestroyAS =
            reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(vkGetDeviceProcAddr(device, "vkDestroyAccelerationStructureKHR"));
        auto pfnGetASSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(
            vkGetDeviceProcAddr(device, "vkGetAccelerationStructureBuildSizesKHR"));
        auto pfnCmdBuildAS =
            reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(vkGetDeviceProcAddr(device, "vkCmdBuildAccelerationStructuresKHR"));
        auto pfnGetASAddr = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(
            vkGetDeviceProcAddr(device, "vkGetAccelerationStructureDeviceAddressKHR"));

        if (!pfnGetAddr || !pfnCreateAS || !pfnDestroyAS || !pfnGetASSizes || !pfnCmdBuildAS || !pfnGetASAddr)
        {
            std::cerr << "Vulkan RT: Failed to load KHR acceleration structure functions.\n";
            vkDestroyDevice(device, nullptr);
            vkDestroyInstance(instance, nullptr);
            return false;
        }

        VkPhysicalDeviceMemoryProperties memProps{};
        vkGetPhysicalDeviceMemoryProperties(phys, &memProps);

        VkQueue queue = VK_NULL_HANDLE;
        vkGetDeviceQueue(device, queueFamily, 0, &queue);

        VkCommandPoolCreateInfo cpci{};
        cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        cpci.queueFamilyIndex = queueFamily;
        cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        VkCommandPool cmdPool = VK_NULL_HANDLE;
        vkCreateCommandPool(device, &cpci, nullptr, &cmdPool);

        VkCommandBufferAllocateInfo cbai{};
        cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        cbai.commandPool = cmdPool;
        cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cbai.commandBufferCount = 1;
        VkCommandBuffer cmd = VK_NULL_HANDLE;
        vkAllocateCommandBuffers(device, &cbai, &cmd);

        VkMemoryPropertyFlags hostFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        VkMemoryPropertyFlags devFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        VkBufferUsageFlags asInputUsage =
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;

        Buffer vertBuf, idxBuf, instBuf, blasBuf, tlasBuf, scratchBuf;
        Buffer texelBuf, lightBuf, triBuf, outColorBuf, outDirBuf, bounceBufA, bounceBufB, albedoBuf, texStaging;
        std::vector<TexRes> texRes;
        VkSampler texSampler = VK_NULL_HANDLE;
        bool albedoEnabled = false;
        VkAccelerationStructureKHR blas = VK_NULL_HANDLE, tlas = VK_NULL_HANDLE;
        VkShaderModule shader = VK_NULL_HANDLE;
        VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
        VkPipelineLayout pipeLayout = VK_NULL_HANDLE;
        VkPipeline pipeline = VK_NULL_HANDLE;
        VkDescriptorPool descPool = VK_NULL_HANDLE;

        bool ok = false;
        do
        {
            VkSamplerCreateInfo sampCI{};
            sampCI.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
            sampCI.magFilter = VK_FILTER_LINEAR;
            sampCI.minFilter = VK_FILTER_LINEAR;
            sampCI.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
            sampCI.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
            sampCI.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
            sampCI.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
            sampCI.maxLod = VK_LOD_CLAMP_NONE;
            if (vkCreateSampler(device, &sampCI, nullptr, &texSampler) != VK_SUCCESS)
            {
                std::cerr << "Vulkan RT: Failed to create bake sampler.\n";
                break;
            }

            const std::vector<BakeTexture>& texList = textureSet.textures;
            const bool wantAlbedo = texList.size() > 1;

            auto SetupTextures = [&](uint32_t count) -> bool
            {
                for (auto& t : texRes)
                {
                    if (t.view)
                        vkDestroyImageView(device, t.view, nullptr);
                    if (t.img)
                        vkDestroyImage(device, t.img, nullptr);
                    if (t.mem)
                        vkFreeMemory(device, t.mem, nullptr);
                }
                texRes.clear();
                DestroyBuffer(device, texStaging);
                if (count == 0)
                    return false;

                auto MapBakeFormat = [](BakeTexFormat f) -> VkFormat
                {
                    switch (f)
                    {
                    case BakeTexFormat::RGBA8:
                        return VK_FORMAT_R8G8B8A8_UNORM;
                    case BakeTexFormat::RGBA8_SRGB:
                        return VK_FORMAT_R8G8B8A8_SRGB;
                    case BakeTexFormat::BC1:
                        return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
                    case BakeTexFormat::BC1_SRGB:
                        return VK_FORMAT_BC1_RGBA_SRGB_BLOCK;
                    case BakeTexFormat::BC2:
                        return VK_FORMAT_BC2_UNORM_BLOCK;
                    case BakeTexFormat::BC2_SRGB:
                        return VK_FORMAT_BC2_SRGB_BLOCK;
                    case BakeTexFormat::BC3:
                        return VK_FORMAT_BC3_UNORM_BLOCK;
                    case BakeTexFormat::BC3_SRGB:
                        return VK_FORMAT_BC3_SRGB_BLOCK;
                    case BakeTexFormat::BC7:
                        return VK_FORMAT_BC7_UNORM_BLOCK;
                    case BakeTexFormat::BC7_SRGB:
                        return VK_FORMAT_BC7_SRGB_BLOCK;
                    }
                    return VK_FORMAT_R8G8B8A8_UNORM;
                };

                std::unordered_map<VkFormat, bool> fmtSupport;
                auto SupportsSample = [&](VkFormat f) -> bool
                {
                    auto it = fmtSupport.find(f);
                    if (it == fmtSupport.end())
                    {
                        VkFormatProperties props{};
                        vkGetPhysicalDeviceFormatProperties(phys, f, &props);
                        it = fmtSupport
                                 .emplace(f, (props.optimalTilingFeatures &
                                              (VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT)) ==
                                                 (VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT))
                                 .first;
                    }
                    return it->second;
                };

                struct StageTex
                {
                    uint32_t w = 1;
                    uint32_t h = 1;
                    VkFormat fmt = VK_FORMAT_R8G8B8A8_SRGB;
                    const uint8_t* data = nullptr;
                    size_t bytes = 0;
                };
                const uint8_t greyPx[4] = {188, 188, 188, 255};
                BakeTexture whiteLocal;
                whiteLocal.data = {255, 255, 255, 255};

                std::vector<StageTex> stage(count);
                std::vector<size_t> offsets(count, 0);
                size_t stagingTotal = 0;
                for (uint32_t i = 0; i < count; ++i)
                {
                    const BakeTexture& t = (i < texList.size()) ? texList[i] : whiteLocal;
                    VkFormat f = MapBakeFormat(t.format);
                    if (i > 0 && (!SupportsSample(f) || t.data.empty()))
                        stage[i] = {1, 1, VK_FORMAT_R8G8B8A8_SRGB, greyPx, 4};
                    else
                        stage[i] = {t.width, t.height, f, t.data.data(), t.data.size()};
                    offsets[i] = stagingTotal;
                    stagingTotal += stage[i].bytes;
                }

                if (!CreateBuffer(device, memProps, pfnGetAddr, stagingTotal, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, hostFlags, texStaging))
                    return false;

                bool texOk = true;
                if (stagingTotal > 0)
                {
                    void* mapped = nullptr;
                    if (vkMapMemory(device, texStaging.mem, 0, stagingTotal, 0, &mapped) == VK_SUCCESS)
                    {
                        for (uint32_t i = 0; i < count; ++i)
                            std::memcpy(static_cast<uint8_t*>(mapped) + offsets[i], stage[i].data, stage[i].bytes);
                        vkUnmapMemory(device, texStaging.mem);
                    }
                    else
                    {
                        texOk = false;
                    }
                }

                texRes.resize(count);
                for (uint32_t i = 0; texOk && i < count; ++i)
                {
                    const StageTex& st = stage[i];
                    VkImageCreateInfo ici2{};
                    ici2.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
                    ici2.imageType = VK_IMAGE_TYPE_2D;
                    ici2.format = st.fmt;
                    ici2.extent = {(st.w + 3u) & ~3u, (st.h + 3u) & ~3u, 1};
                    ici2.mipLevels = 1;
                    ici2.arrayLayers = 1;
                    ici2.samples = VK_SAMPLE_COUNT_1_BIT;
                    ici2.tiling = VK_IMAGE_TILING_OPTIMAL;
                    ici2.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
                    ici2.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                    if (vkCreateImage(device, &ici2, nullptr, &texRes[i].img) != VK_SUCCESS)
                    {
                        texOk = false;
                        break;
                    }
                    VkMemoryRequirements req{};
                    vkGetImageMemoryRequirements(device, texRes[i].img, &req);
                    uint32_t typeIdx = FindMemoryType(memProps, req.memoryTypeBits, devFlags);
                    if (typeIdx == UINT32_MAX)
                    {
                        texOk = false;
                        break;
                    }
                    VkMemoryAllocateInfo ai2{};
                    ai2.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
                    ai2.allocationSize = req.size;
                    ai2.memoryTypeIndex = typeIdx;
                    if (vkAllocateMemory(device, &ai2, nullptr, &texRes[i].mem) != VK_SUCCESS ||
                        vkBindImageMemory(device, texRes[i].img, texRes[i].mem, 0) != VK_SUCCESS)
                    {
                        texOk = false;
                        break;
                    }
                    VkImageViewCreateInfo vci{};
                    vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                    vci.image = texRes[i].img;
                    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
                    vci.format = st.fmt;
                    vci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
                    if (vkCreateImageView(device, &vci, nullptr, &texRes[i].view) != VK_SUCCESS)
                    {
                        texOk = false;
                        break;
                    }
                }
                if (!texOk)
                    return false;

                return SubmitAndWait(device, queue, cmd,
                                     [&](VkCommandBuffer cb)
                                     {
                                         for (uint32_t i = 0; i < count; ++i)
                                         {
                                             VkImageMemoryBarrier toDst{};
                                             toDst.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                                             toDst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                                             toDst.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                                             toDst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                                             toDst.image = texRes[i].img;
                                             toDst.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
                                             vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0,
                                                                  0, nullptr, 0, nullptr, 1, &toDst);
                                         }
                                         for (uint32_t i = 0; i < count; ++i)
                                         {
                                             VkBufferImageCopy cp{};
                                             cp.bufferOffset = offsets[i];
                                             cp.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                                             cp.imageExtent = {(stage[i].w + 3u) & ~3u, (stage[i].h + 3u) & ~3u, 1};
                                             vkCmdCopyBufferToImage(cb, texStaging.buf, texRes[i].img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                                                    1, &cp);
                                         }
                                         for (uint32_t i = 0; i < count; ++i)
                                         {
                                             VkImageMemoryBarrier toRead{};
                                             toRead.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                                             toRead.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                                             toRead.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
                                             toRead.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                                             toRead.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                                             toRead.image = texRes[i].img;
                                             toRead.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
                                             vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                                                  0, 0, nullptr, 0, nullptr, 1, &toRead);
                                         }
                                     });
            };

            if (!SetupTextures(wantAlbedo ? static_cast<uint32_t>(std::min<size_t>(texList.size(), kMaxBakeTextures)) : 1u))
            {
                if (wantAlbedo && !SetupTextures(1u))
                {
                    std::cerr << "Vulkan RT: Failed to upload bake textures.\n";
                    break;
                }
            }
            albedoEnabled = wantAlbedo && texRes.size() > 1;

            size_t vertBytes = rayPositions.size() * sizeof(glm::vec3);
            size_t idxBytes = rayIndices.size() * sizeof(uint32_t);
            if (!CreateBuffer(device, memProps, pfnGetAddr, vertBytes, asInputUsage, hostFlags, vertBuf))
                break;
            if (!CreateBuffer(device, memProps, pfnGetAddr, idxBytes, asInputUsage, hostFlags, idxBuf))
                break;
            if (!UploadBuffer(device, vertBuf, rayPositions.data(), vertBytes))
                break;
            if (!UploadBuffer(device, idxBuf, rayIndices.data(), idxBytes))
                break;

            VkAccelerationStructureGeometryKHR blasGeom{};
            blasGeom.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
            blasGeom.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
            blasGeom.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
            blasGeom.geometry.triangles.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
            blasGeom.geometry.triangles.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
            blasGeom.geometry.triangles.vertexData.deviceAddress = vertBuf.addr;
            blasGeom.geometry.triangles.vertexStride = sizeof(glm::vec3);
            blasGeom.geometry.triangles.maxVertex = static_cast<uint32_t>(rayPositions.size() - 1);
            blasGeom.geometry.triangles.indexType = VK_INDEX_TYPE_UINT32;
            blasGeom.geometry.triangles.indexData.deviceAddress = idxBuf.addr;

            VkAccelerationStructureBuildGeometryInfoKHR blasBuildInfo{};
            blasBuildInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
            blasBuildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
            blasBuildInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
            blasBuildInfo.geometryCount = 1;
            blasBuildInfo.pGeometries = &blasGeom;

            uint32_t primCount = static_cast<uint32_t>(rayIndices.size() / 3);
            VkAccelerationStructureBuildSizesInfoKHR blasSizes{};
            blasSizes.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            pfnGetASSizes(device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &blasBuildInfo, &primCount, &blasSizes);

            if (!CreateBuffer(device, memProps, pfnGetAddr, blasSizes.accelerationStructureSize,
                              VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, devFlags,
                              blasBuf))
            {
                break;
            }

            VkAccelerationStructureCreateInfoKHR blasCI{};
            blasCI.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
            blasCI.buffer = blasBuf.buf;
            blasCI.size = blasSizes.accelerationStructureSize;
            blasCI.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
            if (pfnCreateAS(device, &blasCI, nullptr, &blas) != VK_SUCCESS)
                break;

            VkAccelerationStructureDeviceAddressInfoKHR asAddrInfo{};
            asAddrInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
            asAddrInfo.accelerationStructure = blas;
            VkDeviceAddress blasAddr = pfnGetASAddr(device, &asAddrInfo);

            VkAccelerationStructureInstanceKHR inst{};
            inst.transform.matrix[0][0] = 1.0f;
            inst.transform.matrix[1][1] = 1.0f;
            inst.transform.matrix[2][2] = 1.0f;
            inst.mask = 0xFF;
            inst.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
            inst.accelerationStructureReference = blasAddr;

            if (!CreateBuffer(device, memProps, pfnGetAddr, sizeof(inst), asInputUsage, hostFlags, instBuf))
                break;
            if (!UploadBuffer(device, instBuf, &inst, sizeof(inst)))
                break;

            VkAccelerationStructureGeometryKHR tlasGeom{};
            tlasGeom.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
            tlasGeom.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
            tlasGeom.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
            tlasGeom.geometry.instances.arrayOfPointers = VK_FALSE;
            tlasGeom.geometry.instances.data.deviceAddress = instBuf.addr;

            VkAccelerationStructureBuildGeometryInfoKHR tlasBuildInfo{};
            tlasBuildInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
            tlasBuildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
            tlasBuildInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
            tlasBuildInfo.geometryCount = 1;
            tlasBuildInfo.pGeometries = &tlasGeom;

            uint32_t instCount = 1;
            VkAccelerationStructureBuildSizesInfoKHR tlasSizes{};
            tlasSizes.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            pfnGetASSizes(device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &tlasBuildInfo, &instCount, &tlasSizes);

            if (!CreateBuffer(device, memProps, pfnGetAddr, tlasSizes.accelerationStructureSize,
                              VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, devFlags,
                              tlasBuf))
            {
                break;
            }

            VkAccelerationStructureCreateInfoKHR tlasCI{};
            tlasCI.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
            tlasCI.buffer = tlasBuf.buf;
            tlasCI.size = tlasSizes.accelerationStructureSize;
            tlasCI.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
            if (pfnCreateAS(device, &tlasCI, nullptr, &tlas) != VK_SUCCESS)
                break;

            VkPhysicalDeviceAccelerationStructurePropertiesKHR asProps{};
            asProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR;
            VkPhysicalDeviceProperties2 props2{};
            props2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
            props2.pNext = &asProps;
            vkGetPhysicalDeviceProperties2(phys, &props2);
            VkDeviceSize align = std::max<VkDeviceSize>(asProps.minAccelerationStructureScratchOffsetAlignment, 1);

            VkDeviceSize scratchSize = std::max(blasSizes.buildScratchSize, tlasSizes.buildScratchSize) + align;
            if (!CreateBuffer(device, memProps, pfnGetAddr, scratchSize,
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, devFlags, scratchBuf))
            {
                break;
            }

            VkDeviceAddress scratchAddr = (scratchBuf.addr + align - 1) & ~(align - 1);

            blasBuildInfo.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
            blasBuildInfo.dstAccelerationStructure = blas;
            blasBuildInfo.scratchData.deviceAddress = scratchAddr;

            tlasBuildInfo.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
            tlasBuildInfo.dstAccelerationStructure = tlas;
            tlasBuildInfo.scratchData.deviceAddress = scratchAddr;

            VkAccelerationStructureBuildRangeInfoKHR blasRange{primCount, 0, 0, 0};
            VkAccelerationStructureBuildRangeInfoKHR tlasRange{instCount, 0, 0, 0};
            const VkAccelerationStructureBuildRangeInfoKHR* pBlasRange = &blasRange;
            const VkAccelerationStructureBuildRangeInfoKHR* pTlasRange = &tlasRange;

            if (!SubmitAndWait(device, queue, cmd,
                               [&](VkCommandBuffer cb)
                               {
                                   pfnCmdBuildAS(cb, 1, &blasBuildInfo, &pBlasRange);
                                   VkMemoryBarrier b{};
                                   b.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
                                   b.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
                                   b.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
                                   vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                                        VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, 0, 1, &b, 0, nullptr, 0,
                                                        nullptr);
                                   pfnCmdBuildAS(cb, 1, &tlasBuildInfo, &pTlasRange);
                               }))
            {
                break;
            }

            std::vector<LightGPU> gpuLights;
            gpuLights.reserve(lights.size());
            for (const auto& l : lights)
            {
                LightGPU g{};
                g.posType = glm::vec4(l.position, static_cast<float>(l.type));
                g.colorRadius = glm::vec4(l.color, l.radius);
                g.dirInner = glm::vec4(l.direction, l.innerCos);
                g.outerPad = glm::vec4(l.outerCos, 0.0f, 0.0f, 0.0f);
                gpuLights.push_back(g);
            }

            size_t texBytes = texels.size() * sizeof(BakeTexelInput);
            size_t lightBytes = gpuLights.size() * sizeof(LightGPU);
            size_t triBytes = triData.size() * sizeof(BakeTriData);
            size_t outBytes = texels.size() * sizeof(glm::vec4);

            if (!CreateBuffer(device, memProps, pfnGetAddr, texBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, hostFlags, texelBuf))
                break;
            if (!CreateBuffer(device, memProps, pfnGetAddr, lightBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, hostFlags, lightBuf))
                break;
            if (!CreateBuffer(device, memProps, pfnGetAddr, triBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, hostFlags, triBuf))
                break;
            if (!CreateBuffer(device, memProps, pfnGetAddr, outBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, hostFlags, outColorBuf))
                break;
            if (!CreateBuffer(device, memProps, pfnGetAddr, outBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, hostFlags, outDirBuf))
                break;
            if (!CreateBuffer(device, memProps, pfnGetAddr, outBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, devFlags, bounceBufA))
                break;
            if (!CreateBuffer(device, memProps, pfnGetAddr, outBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, devFlags, bounceBufB))
                break;
            if (!CreateBuffer(device, memProps, pfnGetAddr, outBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, hostFlags, albedoBuf))
                break;
            {
                std::vector<glm::vec4> zeros(texels.size(), glm::vec4(0.0f));
                UploadBuffer(device, albedoBuf, zeros.data(), outBytes);
            }

            if (!UploadBuffer(device, texelBuf, texels.data(), texBytes))
                break;
            if (!gpuLights.empty() && !UploadBuffer(device, lightBuf, gpuLights.data(), lightBytes))
                break;
            if (!UploadBuffer(device, triBuf, triData.data(), triBytes))
                break;

            VkShaderModuleCreateInfo smci{};
            smci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
            smci.codeSize = spv.size();
            smci.pCode = reinterpret_cast<const uint32_t*>(spv.data());
            if (vkCreateShaderModule(device, &smci, nullptr, &shader) != VK_SUCCESS)
                break;

            VkDescriptorSetLayoutBinding bindings[10]{};
            bindings[0] = {0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
            for (uint32_t b = 1; b < 9; ++b)
                bindings[b] = {b, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
            bindings[9] = {9, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kMaxBakeTextures, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};

            VkDescriptorSetLayoutCreateInfo dslci{};
            dslci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
            dslci.bindingCount = 10;
            dslci.pBindings = bindings;
            if (vkCreateDescriptorSetLayout(device, &dslci, nullptr, &dsl) != VK_SUCCESS)
                break;

            VkPushConstantRange pcr{VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(PushData)};
            VkPipelineLayoutCreateInfo plci{};
            plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
            plci.setLayoutCount = 1;
            plci.pSetLayouts = &dsl;
            plci.pushConstantRangeCount = 1;
            plci.pPushConstantRanges = &pcr;
            if (vkCreatePipelineLayout(device, &plci, nullptr, &pipeLayout) != VK_SUCCESS)
                break;

            VkComputePipelineCreateInfo cpci2{};
            cpci2.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
            cpci2.layout = pipeLayout;
            cpci2.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            cpci2.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
            cpci2.stage.module = shader;
            cpci2.stage.pName = "main";
            if (vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &cpci2, nullptr, &pipeline) != VK_SUCCESS)
                break;

            VkDescriptorPoolSize poolSizes[3]{
                {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 2},
                {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 16},
                {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kMaxBakeTextures},
            };
            VkDescriptorPoolCreateInfo dpci{};
            dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
            dpci.maxSets = 2;
            dpci.poolSizeCount = 3;
            dpci.pPoolSizes = poolSizes;
            if (vkCreateDescriptorPool(device, &dpci, nullptr, &descPool) != VK_SUCCESS)
                break;

            VkDescriptorSetLayout layouts[2] = {dsl, dsl};
            VkDescriptorSet sets[2] = {VK_NULL_HANDLE, VK_NULL_HANDLE};
            VkDescriptorSetAllocateInfo dsai{};
            dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
            dsai.descriptorPool = descPool;
            dsai.descriptorSetCount = 2;
            dsai.pSetLayouts = layouts;
            if (vkAllocateDescriptorSets(device, &dsai, sets) != VK_SUCCESS)
                break;

            auto UpdateSet = [&](VkDescriptorSet ds, VkBuffer readBounce, VkBuffer writeBounce)
            {
                VkWriteDescriptorSetAccelerationStructureKHR asWrite{};
                asWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR;
                asWrite.accelerationStructureCount = 1;
                asWrite.pAccelerationStructures = &tlas;

                VkDescriptorBufferInfo bufInfos[8]{
                    {texelBuf.buf, 0, VK_WHOLE_SIZE},    {lightBuf.buf, 0, VK_WHOLE_SIZE},  {triBuf.buf, 0, VK_WHOLE_SIZE},
                    {outColorBuf.buf, 0, VK_WHOLE_SIZE}, {outDirBuf.buf, 0, VK_WHOLE_SIZE}, {readBounce, 0, VK_WHOLE_SIZE},
                    {writeBounce, 0, VK_WHOLE_SIZE},     {albedoBuf.buf, 0, VK_WHOLE_SIZE},
                };

                VkWriteDescriptorSet writes[10]{};
                writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                writes[0].pNext = &asWrite;
                writes[0].dstSet = ds;
                writes[0].dstBinding = 0;
                writes[0].descriptorCount = 1;
                writes[0].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
                for (uint32_t b = 1; b < 9; ++b)
                {
                    writes[b].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                    writes[b].dstSet = ds;
                    writes[b].dstBinding = b;
                    writes[b].descriptorCount = 1;
                    writes[b].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
                    writes[b].pBufferInfo = &bufInfos[b - 1];
                }

                std::vector<VkDescriptorImageInfo> imgInfos(kMaxBakeTextures);
                for (size_t i = 0; i < kMaxBakeTextures; ++i)
                {
                    const TexRes& t = texRes[std::min<size_t>(i, texRes.size() - 1)];
                    imgInfos[i] = {texSampler, t.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
                }
                writes[9].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                writes[9].dstSet = ds;
                writes[9].dstBinding = 9;
                writes[9].descriptorCount = kMaxBakeTextures;
                writes[9].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
                writes[9].pImageInfo = imgInfos.data();

                vkUpdateDescriptorSets(device, 10, writes, 0, nullptr);
            };

            UpdateSet(sets[0], bounceBufB.buf, bounceBufA.buf);
            UpdateSet(sets[1], bounceBufA.buf, bounceBufB.buf);

            uint32_t groups = (static_cast<uint32_t>(texels.size()) + 63u) / 64u;
            if (!SubmitAndWait(device, queue, cmd,
                               [&](VkCommandBuffer cb)
                               {
                                   vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);

                                   PushData pc{};
                                   pc.texelCount = static_cast<uint32_t>(texels.size());
                                   pc.lightCount = static_cast<uint32_t>(gpuLights.size());
                                   pc.giSamples = opts.giSamples;
                                   pc.lmWidth = lmWidth;
                                   pc.lmHeight = lmHeight;
                                   pc.bounceIndex = 0u;
                                   pc.csmSun = opts.csmSun;
                                   pc.albedoEnabled = albedoEnabled ? 1u : 0u;

                                   // Fill the per-lightmap-texel GI albedo atlas
                                   if (albedoEnabled)
                                   {
                                       pc.passMode = 2u;
                                       vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeLayout, 0, 1, &sets[0], 0, nullptr);
                                       vkCmdPushConstants(cb, pipeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
                                       vkCmdDispatch(cb, groups, 1, 1);
                                       VkMemoryBarrier ab{};
                                       ab.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
                                       ab.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
                                       ab.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
                                       vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                                            0, 1, &ab, 0, nullptr, 0, nullptr);
                                   }

                                   // Direct lighting
                                   pc.passMode = 0u;
                                   vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeLayout, 0, 1, &sets[0], 0, nullptr);
                                   vkCmdPushConstants(cb, pipeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
                                   vkCmdDispatch(cb, groups, 1, 1);

                                   // Ping-pong diffuse GI bounces
                                   for (uint32_t bounce = 1; bounce <= opts.bounces; ++bounce)
                                   {
                                       VkMemoryBarrier bar{};
                                       bar.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
                                       bar.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
                                       bar.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
                                       vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                                            0, 1, &bar, 0, nullptr, 0, nullptr);

                                       pc.passMode = 1u;
                                       pc.bounceIndex = bounce;

                                       VkDescriptorSet ds = (bounce & 1u) ? sets[1] : sets[0];
                                       vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeLayout, 0, 1, &ds, 0, nullptr);
                                       vkCmdPushConstants(cb, pipeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
                                       vkCmdDispatch(cb, groups, 1, 1);
                                   }
                               }))
            {
                break;
            }

            outColor.resize(texels.size());
            outDir.resize(texels.size());
            outAlbedo.resize(texels.size());

            void* mapped = nullptr;
            if (vkMapMemory(device, outColorBuf.mem, 0, outBytes, 0, &mapped) != VK_SUCCESS)
                break;
            std::memcpy(outColor.data(), mapped, outBytes);
            vkUnmapMemory(device, outColorBuf.mem);

            if (vkMapMemory(device, outDirBuf.mem, 0, outBytes, 0, &mapped) != VK_SUCCESS)
                break;
            std::memcpy(outDir.data(), mapped, outBytes);
            vkUnmapMemory(device, outDirBuf.mem);

            if (vkMapMemory(device, albedoBuf.mem, 0, outBytes, 0, &mapped) != VK_SUCCESS)
                break;
            std::memcpy(outAlbedo.data(), mapped, outBytes);
            vkUnmapMemory(device, albedoBuf.mem);

            ok = true;
        } while (false);

        if (descPool)
            vkDestroyDescriptorPool(device, descPool, nullptr);
        if (pipeline)
            vkDestroyPipeline(device, pipeline, nullptr);
        if (pipeLayout)
            vkDestroyPipelineLayout(device, pipeLayout, nullptr);
        if (dsl)
            vkDestroyDescriptorSetLayout(device, dsl, nullptr);
        if (shader)
            vkDestroyShaderModule(device, shader, nullptr);
        if (tlas)
            pfnDestroyAS(device, tlas, nullptr);
        if (blas)
            pfnDestroyAS(device, blas, nullptr);
        for (auto& t : texRes)
        {
            if (t.view)
                vkDestroyImageView(device, t.view, nullptr);
            if (t.img)
                vkDestroyImage(device, t.img, nullptr);
            if (t.mem)
                vkFreeMemory(device, t.mem, nullptr);
        }
        texRes.clear();
        if (texSampler)
            vkDestroySampler(device, texSampler, nullptr);
        DestroyBuffer(device, texStaging);
        DestroyBuffer(device, albedoBuf);
        DestroyBuffer(device, bounceBufB);
        DestroyBuffer(device, bounceBufA);
        DestroyBuffer(device, outDirBuf);
        DestroyBuffer(device, outColorBuf);
        DestroyBuffer(device, triBuf);
        DestroyBuffer(device, lightBuf);
        DestroyBuffer(device, texelBuf);
        DestroyBuffer(device, scratchBuf);
        DestroyBuffer(device, tlasBuf);
        DestroyBuffer(device, instBuf);
        DestroyBuffer(device, blasBuf);
        DestroyBuffer(device, idxBuf);
        DestroyBuffer(device, vertBuf);
        vkDestroyCommandPool(device, cmdPool, nullptr);
        vkDestroyDevice(device, nullptr);
        vkDestroyInstance(instance, nullptr);

        return ok;
    }
} // namespace Compiler
