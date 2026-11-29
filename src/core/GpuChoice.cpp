#include "GpuChoice.h"

#include "Log.h"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <tuple>

namespace core {

namespace {

bool hasExtension(const std::vector<VkExtensionProperties>& ext, const char* name)
{
    return std::any_of(ext.begin(), ext.end(), [name](const VkExtensionProperties& e) {
        return std::strcmp(e.extensionName, name) == 0;
    });
}

GpuKind kindOf(VkPhysicalDeviceType t)
{
    switch (t) {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        return GpuKind::Discrete;
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        return GpuKind::Integrated;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        return GpuKind::Virtual;
    case VK_PHYSICAL_DEVICE_TYPE_CPU:
        return GpuKind::Processor;
    default:
        return GpuKind::Other;
    }
}

const char* kindName(GpuKind k)
{
    switch (k) {
    case GpuKind::Discrete:
        return "discrete";
    case GpuKind::Integrated:
        return "integrated";
    case GpuKind::Virtual:
        return "virtual";
    case GpuKind::Processor:
        return "processor";
    default:
        return "other";
    }
}

GpuInfo query(VkPhysicalDevice phys)
{
    GpuInfo g;
    uint32_t n = 0;
    std::vector<VkExtensionProperties> ext;
    if (vkEnumerateDeviceExtensionProperties(phys, nullptr, &n, nullptr) == VK_SUCCESS) {
        ext.resize(n);
        if (vkEnumerateDeviceExtensionProperties(phys, nullptr, &n, ext.data()) != VK_SUCCESS)
            ext.clear();
        ext.resize(std::min<size_t>(ext.size(), n));
    }
    const bool drm = hasExtension(ext, VK_EXT_PHYSICAL_DEVICE_DRM_EXTENSION_NAME);
    g.externalMemoryFd = hasExtension(ext, VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME);

    VkPhysicalDeviceDrmPropertiesEXT drmProps{};
    drmProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRM_PROPERTIES_EXT;
    VkPhysicalDeviceIDProperties id{};
    id.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
    id.pNext = drm ? &drmProps : nullptr;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    p2.pNext = &id;
    vkGetPhysicalDeviceProperties2(phys, &p2);
    g.name = p2.properties.deviceName;
    g.vendorId = p2.properties.vendorID;
    g.deviceId = p2.properties.deviceID;
    g.kind = kindOf(p2.properties.deviceType);
    std::memcpy(g.uuid.data(), id.deviceUUID, g.uuid.size());
    if (drm && drmProps.hasRender) {
        g.hasRenderNode = true;
        g.renderMajor = drmProps.renderMajor;
        g.renderMinor = drmProps.renderMinor;
    }

    // A codec counts only with its extension and a queue family that
    // decodes it; the video properties can be asked only with video queues.
    const bool h265 = hasExtension(ext, VK_KHR_VIDEO_DECODE_H265_EXTENSION_NAME);
    const bool h264 = hasExtension(ext, VK_KHR_VIDEO_DECODE_H264_EXTENSION_NAME);
    if ((h265 || h264) && hasExtension(ext, VK_KHR_VIDEO_QUEUE_EXTENSION_NAME)) {
        uint32_t nq = 0;
        vkGetPhysicalDeviceQueueFamilyProperties2(phys, &nq, nullptr);
        std::vector<VkQueueFamilyVideoPropertiesKHR> video(nq);
        std::vector<VkQueueFamilyProperties2> qf(nq);
        for (uint32_t i = 0; i < nq; ++i) {
            video[i].sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_VIDEO_PROPERTIES_KHR;
            qf[i].sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2;
            qf[i].pNext = &video[i];
        }
        vkGetPhysicalDeviceQueueFamilyProperties2(phys, &nq, qf.data());
        for (uint32_t i = 0; i < nq; ++i) {
            if (!(qf[i].queueFamilyProperties.queueFlags & VK_QUEUE_VIDEO_DECODE_BIT_KHR))
                continue;
            const VkVideoCodecOperationFlagsKHR ops = video[i].videoCodecOperations;
            g.decodeH265 |= h265 && (ops & VK_VIDEO_CODEC_OPERATION_DECODE_H265_BIT_KHR);
            g.decodeH264 |= h264 && (ops & VK_VIDEO_CODEC_OPERATION_DECODE_H264_BIT_KHR);
        }
    }
    return g;
}

std::vector<VkPhysicalDevice> physicalDevices(VkInstance instance)
{
    uint32_t n = 0;
    if (vkEnumeratePhysicalDevices(instance, &n, nullptr) != VK_SUCCESS || n == 0)
        return {};
    std::vector<VkPhysicalDevice> devs(n);
    // VK_INCOMPLETE if a device went away in between: keep what came.
    if (vkEnumeratePhysicalDevices(instance, &n, devs.data()) < 0)
        return {};
    devs.resize(n);
    return devs;
}

GpuChoice makeChoice()
{
    GpuChoice c;
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "orbis-reframe-gpu-choice";
    app.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) {
        std::fprintf(stderr, "[gpu] Vulkan couldn't be started; no GPU chosen\n");
        return c;
    }
    c.gpus = listGpus(instance);
    vkDestroyInstance(instance, nullptr);

    c.overrideVariable = gpuOverrideVariable();
    if (c.overrideVariable) {
        for (int i = 0; i < static_cast<int>(c.gpus.size()); ++i)
            c.order.push_back(i);
    } else {
        c.order = rankGpus(c.gpus);
    }

    const GpuInfo* best = c.best();
    if (!best) {
        std::fprintf(stderr, "[gpu] Vulkan lists no GPU\n");
        return c;
    }
    const auto realGpus = std::count_if(c.gpus.begin(), c.gpus.end(), [](const GpuInfo& g) {
        return g.kind != GpuKind::Processor;
    });
    if (realGpus < 2 && !c.overrideVariable && !log::Verbose())
        return c;
    std::string why;
    if (c.overrideVariable)
        why = std::string("the first one listed, as ") + c.overrideVariable + " asks";
    else if (best->decodeH265 || best->decodeH264)
        why = best->kind == GpuKind::Discrete ? "decodes video, discrete"
                                                                 : "decodes video";
    else
        why = "none decodes video; the most capable kind";
    std::fprintf(stderr, "[gpu] running on %s: %s\n", describeGpu(*best).c_str(), why.c_str());
    for (int i : c.order)
        if (&c.gpus[i] != best)
            std::fprintf(stderr, "[gpu]   also found %s\n", describeGpu(c.gpus[i]).c_str());
    return c;
}

} // namespace

std::vector<int> rankGpus(const std::vector<GpuInfo>& gpus)
{
    std::vector<int> order(gpus.size());
    for (int i = 0; i < static_cast<int>(gpus.size()); ++i)
        order[i] = i;
    const auto key = [&gpus](int i) {
        const GpuInfo& g = gpus[i];
        const int decode = g.decodeH265 ? 0 : g.decodeH264 ? 1 : 2;
        return std::make_tuple(decode, g.externalMemoryFd ? 0 : 1, static_cast<int>(g.kind), i);
    };
    std::sort(order.begin(), order.end(), [&key](int a, int b) { return key(a) < key(b); });
    return order;
}

const char* gpuOverrideVariable()
{
    for (const char* v : {"DRI_PRIME", "MESA_VK_DEVICE_SELECT", "__NV_PRIME_RENDER_OFFLOAD",
                          "__VK_LAYER_NV_optimus"}) {
        const char* value = std::getenv(v);
        if (value && *value)
            return v;
    }
    return nullptr;
}

const GpuChoice& gpuChoice()
{
    static const GpuChoice choice = makeChoice();
    return choice;
}

std::vector<GpuInfo> listGpus(VkInstance instance)
{
    std::vector<GpuInfo> out;
    for (VkPhysicalDevice phys : physicalDevices(instance))
        out.push_back(query(phys));
    return out;
}

std::vector<VkPhysicalDevice> rankedDevices(VkInstance instance)
{
    std::vector<VkPhysicalDevice> devs = physicalDevices(instance);
    std::vector<GpuUuid> uuids;
    for (VkPhysicalDevice d : devs)
        uuids.push_back(deviceUuid(d));
    std::vector<VkPhysicalDevice> out;
    std::vector<bool> taken(devs.size(), false);
    const GpuChoice& c = gpuChoice();
    for (int i : c.order)
        for (size_t j = 0; j < devs.size(); ++j)
            if (!taken[j] && uuids[j] == c.gpus[i].uuid) {
                out.push_back(devs[j]);
                taken[j] = true;
                break;
            }
    for (size_t j = 0; j < devs.size(); ++j)
        if (!taken[j])
            out.push_back(devs[j]);
    return out;
}

GpuUuid deviceUuid(VkPhysicalDevice phys)
{
    VkPhysicalDeviceIDProperties id{};
    id.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    p2.pNext = &id;
    vkGetPhysicalDeviceProperties2(phys, &p2);
    GpuUuid out{};
    static_assert(sizeof out == VK_UUID_SIZE);
    std::memcpy(out.data(), id.deviceUUID, out.size());
    return out;
}

std::string describeGpu(const GpuInfo& gpu)
{
    std::string s = gpu.name + " (" + kindName(gpu.kind);
    if (gpu.decodeH265 && gpu.decodeH264)
        s += ", decodes H.264 and H.265";
    else if (gpu.decodeH265)
        s += ", decodes H.265";
    else if (gpu.decodeH264)
        s += ", decodes H.264";
    else
        s += ", no video decode";
    return s + ")";
}

} // namespace core
