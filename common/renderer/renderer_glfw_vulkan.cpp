#include "renderer_glfw_vulkan.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <thread>

/**
 * @file renderer_glfw_vulkan.cpp
 * @brief Implementação do RendererGlfwVulkan.
 */

// SPIR-V dos shaders, gerado pelo CMake a partir de shaders/basic.vert e basic.frag
#include "basic_vert.h"
#include "basic_frag.h"

// ─────────────────────────────────────────────────────────────────────────────
//  Auxiliares
// ─────────────────────────────────────────────────────────────────────────────
namespace
{

    /** @brief Layout idêntico ao bloco push_constant dos shaders. */
    struct PushConstants
    {
        float viewProj[16];
        float cameraPos[4];
        float params[4]; // x = usa iluminação, y = tamanho do ponto
    };

    void check(VkResult result, const char *what)
    {
        if (result != VK_SUCCESS)
            throw std::runtime_error(std::string("Vulkan: falha em ") + what +
                                     " (codigo " + std::to_string(result) + ")");
    }

    /**
     * @brief Índice de um tipo de memória permitido por @p typeBits que tenha todas as @p properties.
     * @return Índice encontrado, ou UINT32_MAX se nenhum servir.
     */
    std::uint32_t findMemoryType(VkPhysicalDevice gpu, std::uint32_t typeBits,
                                 VkMemoryPropertyFlags properties)
    {
        VkPhysicalDeviceMemoryProperties mem;
        vkGetPhysicalDeviceMemoryProperties(gpu, &mem);

        for (std::uint32_t i = 0; i < mem.memoryTypeCount; ++i)
        {
            const bool allowed = typeBits & (1u << i);
            const bool hasProps = (mem.memoryTypes[i].propertyFlags & properties) == properties;
            if (allowed && hasProps)
                return i;
        }
        throw std::runtime_error("Vulkan: nenhum tipo de memoria adequado");
    }

    /**
     * @brief Matriz de perspectiva coluna-maior com profundidade em [0, 1] (convenção Vulkan).
     *
     * O eixo y não é invertido aqui: a inversão é feita pelo viewport de altura negativa.
     */
    void perspective(float out[16], float fovDegrees, float aspect, float n, float f)
    {
        const float t = 1.0f / std::tan(fovDegrees * 3.14159265f / 360.0f);
        std::fill(out, out + 16, 0.0f);
        out[0] = t / aspect;
        out[5] = t;
        out[10] = f / (n - f);
        out[11] = -1.0f;
        out[14] = n * f / (n - f);
    }

    /** @brief Matriz de vista coluna-maior equivalente a gluLookAt. */
    void lookAt(float out[16], const geometry::Vec3f &eye,
                const geometry::Vec3f &target, const geometry::Vec3f &up)
    {
        const geometry::Vec3f f = (target - eye).normalized();
        const geometry::Vec3f s = f.cross(up).normalized();
        const geometry::Vec3f u = s.cross(f);

        out[0] = s[0], out[4] = s[1], out[8] = s[2], out[12] = -s.dot(eye);
        out[1] = u[0], out[5] = u[1], out[9] = u[2], out[13] = -u.dot(eye);
        out[2] = -f[0], out[6] = -f[1], out[10] = -f[2], out[14] = f.dot(eye);
        out[3] = 0.0f, out[7] = 0.0f, out[11] = 0.0f, out[15] = 1.0f;
    }

    /** @brief out = a·b para matrizes 4x4 coluna-maior. */
    void multiply(float out[16], const float a[16], const float b[16])
    {
        for (int col = 0; col < 4; ++col)
            for (int row = 0; row < 4; ++row)
            {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k)
                    sum += a[k * 4 + row] * b[col * 4 + k];
                out[col * 4 + row] = sum;
            }
    }

    VkShaderModule createShaderModule(VkDevice device, const std::uint32_t *code, std::size_t sizeBytes)
    {
        VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        info.codeSize = sizeBytes;
        info.pCode = code;

        VkShaderModule module;
        check(vkCreateShaderModule(device, &info, nullptr, &module), "vkCreateShaderModule");
        return module;
    }

    VkImageView createImageView(VkDevice device, VkImage image, VkFormat format, VkImageAspectFlags aspect)
    {
        VkImageViewCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        info.image = image;
        info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        info.format = format;
        info.subresourceRange = {aspect, 0, 1, 0, 1};

        VkImageView view;
        check(vkCreateImageView(device, &info, nullptr, &view), "vkCreateImageView");
        return view;
    }

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
//  Ctor / Dtor
// ─────────────────────────────────────────────────────────────────────────────
RendererGlfwVulkan::RendererGlfwVulkan() = default;
RendererGlfwVulkan::~RendererGlfwVulkan() = default;

// ─────────────────────────────────────────────────────────────────────────────
//  GLFW
// ─────────────────────────────────────────────────────────────────────────────
void RendererGlfwVulkan::initGLFW(const int w, const int h, const std::string &t)
{
    if (!glfwInit())
        throw std::runtime_error("Erro ao iniciar GLFW");

    if (!glfwVulkanSupported())
    {
        glfwTerminate();
        throw std::runtime_error("Vulkan nao suportado neste sistema");
    }

    // Sem contexto OpenGL: quem desenha é o Vulkan
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    m_window = glfwCreateWindow(w, h, t.c_str(), nullptr, nullptr);
    if (!m_window)
    {
        glfwTerminate();
        throw std::runtime_error("Erro ao criar janela");
    }

    glfwSetWindowUserPointer(m_window, this);
    glfwSetKeyCallback(m_window, keyCallback);
    glfwSetMouseButtonCallback(m_window, mouseButtonCallback);
    glfwSetCursorPosCallback(m_window, cursorPosCallback);
    glfwSetScrollCallback(m_window, scrollCallback);
    glfwSetWindowSizeCallback(m_window, windowSizeCallback);
    glfwSetFramebufferSizeCallback(m_window, framebufferSizeCallback);
    glfwSetWindowRefreshCallback(m_window, windowRefreshCallback);
    glfwGetFramebufferSize(m_window, &m_lastFbW, &m_lastFbH);
}

void RendererGlfwVulkan::updateCamera()
{
    // Recalcula projeção * câmera só quando algo mudou
    if (!m_camera.projectionDirty() && !m_camera.viewDirty())
        return;

    float projection[16];
    perspective(projection, m_camera.fov(), m_camera.aspect(),
                m_camera.nearPlane(), m_camera.farPlane());

    float view[16];
    lookAt(view, m_camera.position(), m_camera.target(), m_camera.up());

    multiply(m_viewProj, projection, view);

    m_camera.clearProjectionDirty();
    m_camera.clearViewDirty();
}

void RendererGlfwVulkan::updateGamepad()
{
    auto &in = inputMutable();

    in.m_gamepadConnected = glfwJoystickPresent(GLFW_JOYSTICK_1);

    if (!in.m_gamepadConnected)
    {
        in.m_gamepadButtons.fill(false);
        in.m_gamepadAxes.fill(0.0f);
        return;
    }

    GLFWgamepadstate state;
    if (!glfwGetGamepadState(GLFW_JOYSTICK_1, &state))
        return;

    for (int i = 0; i < 15; ++i)
        in.m_gamepadButtons[i] = state.buttons[i] == GLFW_PRESS;

    for (int i = 0; i < 6; ++i)
        in.m_gamepadAxes[i] = state.axes[i];
}

// ─────────────────────────────────────────────────────────────────────────────
//  Vulkan — inicialização
// ─────────────────────────────────────────────────────────────────────────────
void RendererGlfwVulkan::initVulkan()
{
    createInstance();
    check(glfwCreateWindowSurface(m_instance, m_window, nullptr, &m_surface), "glfwCreateWindowSurface");
    pickPhysicalDevice();
    createDevice();
    createRenderPass();
    createSwapchain();
    createPipelines();
    createCommandsAndSync();
}

void RendererGlfwVulkan::createInstance()
{
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "mdcc";
    app.apiVersion = VK_API_VERSION_1_1; // 1.1: permite viewport com altura negativa

    // Extensões que o GLFW precisa para criar a superfície da janela
    std::uint32_t glfwExtCount = 0;
    const char **glfwExts = glfwGetRequiredInstanceExtensions(&glfwExtCount);

    VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    info.pApplicationInfo = &app;
    info.enabledExtensionCount = glfwExtCount;
    info.ppEnabledExtensionNames = glfwExts;

#ifndef NDEBUG
    // Em Debug, liga a camada de validação se ela estiver instalada
    const char *validation = "VK_LAYER_KHRONOS_validation";
    std::uint32_t layerCount = 0;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> layers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
    for (const auto &layer : layers)
        if (std::strcmp(layer.layerName, validation) == 0)
        {
            info.enabledLayerCount = 1;
            info.ppEnabledLayerNames = &validation;
        }
#endif

    check(vkCreateInstance(&info, nullptr, &m_instance), "vkCreateInstance");
}

/**
 * @brief Escolhe o dispositivo físico e a família de filas com gráficos e apresentação.
 *
 * Ordem de preferência: GPU dedicada > integrada > outras > CPU (llvmpipe/lavapipe).
 */
void RendererGlfwVulkan::pickPhysicalDevice()
{
    std::uint32_t count = 0;
    vkEnumeratePhysicalDevices(m_instance, &count, nullptr);
    std::vector<VkPhysicalDevice> gpus(count);
    vkEnumeratePhysicalDevices(m_instance, &count, gpus.data());

    // Nota de preferência: placa dedicada > integrada > outras > CPU (llvmpipe)
    auto score = [](VkPhysicalDeviceType type)
    {
        switch (type)
        {
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return 4;
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return 3;
        case VK_PHYSICAL_DEVICE_TYPE_CPU: return 1;
        default: return 2;
        }
    };

    int best = 0;
    for (VkPhysicalDevice gpu : gpus)
    {
        std::uint32_t familyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &familyCount, nullptr);
        std::vector<VkQueueFamilyProperties> families(familyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &familyCount, families.data());

        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(gpu, &props);

        for (std::uint32_t i = 0; i < familyCount; ++i)
        {
            VkBool32 canPresent = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(gpu, i, m_surface, &canPresent);

            if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && canPresent)
            {
                if (score(props.deviceType) > best)
                {
                    best = score(props.deviceType);
                    m_physicalDevice = gpu;
                    m_queueFamily = i;
                    m_deviceName = props.deviceName;
                }
                break;
            }
        }
    }

    if (m_physicalDevice == VK_NULL_HANDLE)
        throw std::runtime_error("Vulkan: nenhuma GPU capaz de desenhar na janela");

    std::printf("Vulkan: usando %s\n", m_deviceName.c_str());
    std::fflush(stdout);
}

void RendererGlfwVulkan::createDevice()
{
    const float priority = 1.0f;
    VkDeviceQueueCreateInfo queueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queueInfo.queueFamilyIndex = m_queueFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;

    // Linhas com largura != 1 e pontos com tamanho != 1 são recursos opcionais
    VkPhysicalDeviceFeatures supported;
    vkGetPhysicalDeviceFeatures(m_physicalDevice, &supported);
    VkPhysicalDeviceFeatures enabled{};
    enabled.wideLines = supported.wideLines;
    enabled.largePoints = supported.largePoints;
    m_wideLines = supported.wideLines;

    const char *swapchainExt = VK_KHR_SWAPCHAIN_EXTENSION_NAME;

    VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    info.queueCreateInfoCount = 1;
    info.pQueueCreateInfos = &queueInfo;
    info.enabledExtensionCount = 1;
    info.ppEnabledExtensionNames = &swapchainExt;
    info.pEnabledFeatures = &enabled;

    check(vkCreateDevice(m_physicalDevice, &info, nullptr, &m_device), "vkCreateDevice");
    vkGetDeviceQueue(m_device, m_queueFamily, 0, &m_queue);

    // Formato das imagens da janela: BGRA 8 bits sem sRGB (igual ao OpenGL)
    std::uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, m_surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, m_surface, &formatCount, formats.data());

    m_surfaceFormat = formats[0];
    for (const auto &f : formats)
        if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM)
        {
            m_surfaceFormat = f;
            break;
        }
}

/** @brief Render pass com um anexo de cor (apresentado) e um de profundidade, numa única subpass. */
void RendererGlfwVulkan::createRenderPass()
{
    VkAttachmentDescription color{};
    color.format = m_surfaceFormat.format;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentDescription depth{};
    depth.format = m_depthFormat;
    depth.samples = VK_SAMPLE_COUNT_1_BIT;
    depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depth.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depth.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference colorRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference depthRef{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;
    subpass.pDepthStencilAttachment = &depthRef;

    // Espera a imagem estar livre e o z-buffer do quadro anterior terminar
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                              VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                              VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                               VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    VkAttachmentDescription attachments[] = {color, depth};

    VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    info.attachmentCount = 2;
    info.pAttachments = attachments;
    info.subpassCount = 1;
    info.pSubpasses = &subpass;
    info.dependencyCount = 1;
    info.pDependencies = &dependency;

    check(vkCreateRenderPass(m_device, &info, nullptr, &m_renderPass), "vkCreateRenderPass");
}

/**
 * @brief Cria a swapchain, o z-buffer, as image views, os framebuffers e os semáforos por imagem.
 *
 * Refeita sempre que o tamanho do framebuffer muda.
 */
void RendererGlfwVulkan::createSwapchain()
{
    VkSurfaceCapabilitiesKHR caps;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physicalDevice, m_surface, &caps);

    m_extent = caps.currentExtent;
    if (m_extent.width == 0xFFFFFFFF) // a superfície deixa a aplicação escolher
    {
        int w = 0, h = 0;
        glfwGetFramebufferSize(m_window, &w, &h);
        m_extent.width = std::clamp<std::uint32_t>(w, caps.minImageExtent.width, caps.maxImageExtent.width);
        m_extent.height = std::clamp<std::uint32_t>(h, caps.minImageExtent.height, caps.maxImageExtent.height);
    }

    m_minImageCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && m_minImageCount > caps.maxImageCount)
        m_minImageCount = caps.maxImageCount;

    VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    info.surface = m_surface;
    info.minImageCount = m_minImageCount;
    info.imageFormat = m_surfaceFormat.format;
    info.imageColorSpace = m_surfaceFormat.colorSpace;
    info.imageExtent = m_extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR; // vsync, sempre disponível
    info.clipped = VK_TRUE;

    check(vkCreateSwapchainKHR(m_device, &info, nullptr, &m_swapchain), "vkCreateSwapchainKHR");

    std::uint32_t imageCount = 0;
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &imageCount, nullptr);
    m_images.resize(imageCount);
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &imageCount, m_images.data());

    // Z-buffer
    VkImageCreateInfo depthInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    depthInfo.imageType = VK_IMAGE_TYPE_2D;
    depthInfo.format = m_depthFormat;
    depthInfo.extent = {m_extent.width, m_extent.height, 1};
    depthInfo.mipLevels = 1;
    depthInfo.arrayLayers = 1;
    depthInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    depthInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    depthInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    check(vkCreateImage(m_device, &depthInfo, nullptr, &m_depthImage), "vkCreateImage (profundidade)");

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(m_device, m_depthImage, &req);
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = findMemoryType(m_physicalDevice, req.memoryTypeBits,
                                           VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    check(vkAllocateMemory(m_device, &alloc, nullptr, &m_depthMemory), "vkAllocateMemory (profundidade)");
    vkBindImageMemory(m_device, m_depthImage, m_depthMemory, 0);
    m_depthView = createImageView(m_device, m_depthImage, m_depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);

    // Uma view, um framebuffer e um semáforo para cada imagem da swapchain
    for (VkImage image : m_images)
    {
        VkImageView view = createImageView(m_device, image, m_surfaceFormat.format, VK_IMAGE_ASPECT_COLOR_BIT);
        m_imageViews.push_back(view);

        VkImageView attachments[] = {view, m_depthView};
        VkFramebufferCreateInfo fbInfo{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fbInfo.renderPass = m_renderPass;
        fbInfo.attachmentCount = 2;
        fbInfo.pAttachments = attachments;
        fbInfo.width = m_extent.width;
        fbInfo.height = m_extent.height;
        fbInfo.layers = 1;

        VkFramebuffer framebuffer;
        check(vkCreateFramebuffer(m_device, &fbInfo, nullptr, &framebuffer), "vkCreateFramebuffer");
        m_framebuffers.push_back(framebuffer);

        VkSemaphoreCreateInfo semInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VkSemaphore semaphore;
        check(vkCreateSemaphore(m_device, &semInfo, nullptr, &semaphore), "vkCreateSemaphore");
        m_renderFinished.push_back(semaphore);
    }
}

void RendererGlfwVulkan::destroySwapchain()
{
    for (VkSemaphore s : m_renderFinished)
        vkDestroySemaphore(m_device, s, nullptr);
    for (VkFramebuffer fb : m_framebuffers)
        vkDestroyFramebuffer(m_device, fb, nullptr);
    for (VkImageView v : m_imageViews)
        vkDestroyImageView(m_device, v, nullptr);
    m_renderFinished.clear();
    m_framebuffers.clear();
    m_imageViews.clear();
    m_images.clear();

    vkDestroyImageView(m_device, m_depthView, nullptr);
    vkDestroyImage(m_device, m_depthImage, nullptr);
    vkFreeMemory(m_device, m_depthMemory, nullptr);
    m_depthView = VK_NULL_HANDLE;
    m_depthImage = VK_NULL_HANDLE;
    m_depthMemory = VK_NULL_HANDLE;

    vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);
    m_swapchain = VK_NULL_HANDLE;
}

void RendererGlfwVulkan::recreateSwapchain()
{
    vkDeviceWaitIdle(m_device);
    destroySwapchain();
    createSwapchain();
    ImGui_ImplVulkan_SetMinImageCount(m_minImageCount);
    m_swapchainDirty = false;
}

void RendererGlfwVulkan::createPipelines()
{
    VkPushConstantRange range{};
    range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    range.size = sizeof(PushConstants);

    VkPipelineLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &range;
    check(vkCreatePipelineLayout(m_device, &layoutInfo, nullptr, &m_pipelineLayout), "vkCreatePipelineLayout");

    VkShaderModule vert = createShaderModule(m_device, basic_vert, sizeof(basic_vert));
    VkShaderModule frag = createShaderModule(m_device, basic_frag, sizeof(basic_frag));

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName = "main";

    // Vértice = posição (location 0) + normal (location 1) + cor (location 2)
    VkVertexInputBindingDescription binding{0, sizeof(DrawerVulkan::Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attributes[3] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(DrawerVulkan::Vertex, position)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(DrawerVulkan::Vertex, normal)},
        {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(DrawerVulkan::Vertex, color)},
    };
    VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = 3;
    vertexInput.pVertexAttributeDescriptions = attributes;

    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};

    // Viewport e scissor são definidos na hora de desenhar (mudam com a janela)
    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = 1;
    viewport.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_NONE;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisample{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depth{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depth.depthTestEnable = VK_TRUE;
    depth.depthWriteEnable = VK_TRUE;
    depth.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL; // igual passa: arestas sobre faces

    VkPipelineColorBlendAttachmentState blendAttachment{};
    blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                     VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = 1;
    blend.pAttachments = &blendAttachment;

    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_LINE_WIDTH};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 3;
    dynamic.pDynamicStates = dynamicStates;

    VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.stageCount = 2;
    info.pStages = stages;
    info.pVertexInputState = &vertexInput;
    info.pInputAssemblyState = &assembly;
    info.pViewportState = &viewport;
    info.pRasterizationState = &raster;
    info.pMultisampleState = &multisample;
    info.pDepthStencilState = &depth;
    info.pColorBlendState = &blend;
    info.pDynamicState = &dynamic;
    info.layout = m_pipelineLayout;
    info.renderPass = m_renderPass;

    // Os três pipelines só diferem na topologia. Nos triângulos, a profundidade é
    // empurrada um pouco para trás para que arestas e vértices desenhados por cima
    // não "briguem" com a face (z-fighting).
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    raster.depthBiasEnable = VK_TRUE;
    raster.depthBiasConstantFactor = 1.0f;
    raster.depthBiasSlopeFactor = 1.0f;
    check(vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &info, nullptr, &m_trianglePipeline), "pipeline de triangulos");
    raster.depthBiasEnable = VK_FALSE;

    assembly.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    check(vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &info, nullptr, &m_linePipeline), "pipeline de linhas");

    assembly.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    check(vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &info, nullptr, &m_pointPipeline), "pipeline de pontos");

    vkDestroyShaderModule(m_device, vert, nullptr);
    vkDestroyShaderModule(m_device, frag, nullptr);
}

void RendererGlfwVulkan::createCommandsAndSync()
{
    VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = m_queueFamily;
    check(vkCreateCommandPool(m_device, &poolInfo, nullptr, &m_commandPool), "vkCreateCommandPool");

    VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    alloc.commandPool = m_commandPool;
    alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc.commandBufferCount = 1;
    check(vkAllocateCommandBuffers(m_device, &alloc, &m_commandBuffer), "vkAllocateCommandBuffers");

    VkSemaphoreCreateInfo semInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    check(vkCreateSemaphore(m_device, &semInfo, nullptr, &m_imageAvailable), "vkCreateSemaphore");

    // Nasce sinalizada para o primeiro quadro não ficar esperando para sempre
    VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    check(vkCreateFence(m_device, &fenceInfo, nullptr, &m_frameFence), "vkCreateFence");
}

// ─────────────────────────────────────────────────────────────────────────────
//  Vulkan — por quadro
// ─────────────────────────────────────────────────────────────────────────────

/**
 * Chamado depois da espera pela fence do quadro anterior: a GPU não está lendo
 * nenhum buffer, então a cópia e a realocação são seguras.
 */
void RendererGlfwVulkan::uploadVertices(const DrawerVulkan &drawer)
{
    VertexBuffer &vb = m_vertexBuffers[drawer.m_id];
    vb.used = true;

    const VkDeviceSize needed = drawer.m_vertices.size() * sizeof(DrawerVulkan::Vertex);
    if (needed == 0 || vb.version == drawer.m_version)
        return; // nada a copiar

    if (needed > vb.capacity)
    {
        if (vb.buffer != VK_NULL_HANDLE)
        {
            vkDestroyBuffer(m_device, vb.buffer, nullptr);
            vkFreeMemory(m_device, vb.memory, nullptr);
        }

        vb.capacity = std::max<VkDeviceSize>(needed * 2, 64 * 1024);

        VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        info.size = vb.capacity;
        info.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateBuffer(m_device, &info, nullptr, &vb.buffer), "vkCreateBuffer");

        // Prefere memória da GPU que a CPU consegue escrever direto; senão, memória da CPU
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(m_device, vb.buffer, &req);
        const VkMemoryPropertyFlags hostVisible =
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        alloc.allocationSize = req.size;
        try
        {
            alloc.memoryTypeIndex = findMemoryType(m_physicalDevice, req.memoryTypeBits,
                                                   hostVisible | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        }
        catch (const std::runtime_error &)
        {
            alloc.memoryTypeIndex = findMemoryType(m_physicalDevice, req.memoryTypeBits, hostVisible);
        }
        check(vkAllocateMemory(m_device, &alloc, nullptr, &vb.memory), "vkAllocateMemory (vertices)");
        vkBindBufferMemory(m_device, vb.buffer, vb.memory, 0);

        // Fica mapeado o tempo todo: basta copiar com memcpy
        vkMapMemory(m_device, vb.memory, 0, VK_WHOLE_SIZE, 0, &vb.mapped);
    }

    std::memcpy(vb.mapped, drawer.m_vertices.data(), needed);
    vb.version = drawer.m_version;
}

/** Remove buffers de drawers destruídos ou de cenas não desenhadas no quadro (por exemplo, de um app inativo). */
void RendererGlfwVulkan::freeUnusedBuffers()
{
    for (auto it = m_vertexBuffers.begin(); it != m_vertexBuffers.end();)
    {
        VertexBuffer &vb = it->second;
        if (vb.used)
        {
            vb.used = false;
            ++it;
            continue;
        }
        if (vb.buffer != VK_NULL_HANDLE)
        {
            vkDestroyBuffer(m_device, vb.buffer, nullptr);
            vkFreeMemory(m_device, vb.memory, nullptr);
        }
        it = m_vertexBuffers.erase(it);
    }
}

void RendererGlfwVulkan::recordCommands(VkCommandBuffer cmd, const DrawerVulkan &drawer, std::uint32_t imageIndex)
{
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer");

    VkClearValue clears[2]{};
    clears[0].color = {{0.05f, 0.05f, 0.05f, 1.0f}};
    clears[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    pass.renderPass = m_renderPass;
    pass.framebuffer = m_framebuffers[imageIndex];
    pass.renderArea.extent = m_extent;
    pass.clearValueCount = 2;
    pass.pClearValues = clears;
    vkCmdBeginRenderPass(cmd, &pass, VK_SUBPASS_CONTENTS_INLINE);

    // Altura negativa: o Y da tela cresce para cima, como no OpenGL
    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = static_cast<float>(m_extent.height);
    viewport.width = static_cast<float>(m_extent.width);
    viewport.height = -static_cast<float>(m_extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    VkRect2D scissor{{0, 0}, m_extent};

    PushConstants pc{};
    std::memcpy(pc.viewProj, m_viewProj, sizeof(m_viewProj));
    const auto &eye = m_camera.position();
    pc.cameraPos[0] = eye[0];
    pc.cameraPos[1] = eye[1];
    pc.cameraPos[2] = eye[2];

    // O drawer do quadro e as cenas gravadas pedidas com draw(), cada um no seu buffer
    std::vector<const DrawerVulkan *> sources{&drawer};
    sources.insert(sources.end(), drawer.m_scenes.begin(), drawer.m_scenes.end());

    for (const DrawerVulkan *source : sources)
    {
        if (source->m_commands.empty())
            continue;

        VkDeviceSize offset = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &m_vertexBuffers.at(source->m_id).buffer, &offset);

        for (const auto &c : source->m_commands)
        {
            VkPipeline pipeline = m_trianglePipeline;
            if (c.primitive == DrawerVulkan::Primitive::Lines)
                pipeline = m_linePipeline;
            else if (c.primitive == DrawerVulkan::Primitive::Points)
                pipeline = m_pointPipeline;

            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
            vkCmdSetViewport(cmd, 0, 1, &viewport);
            vkCmdSetScissor(cmd, 0, 1, &scissor);
            vkCmdSetLineWidth(cmd, m_wideLines ? c.size : 1.0f);

            pc.params[0] = c.primitive == DrawerVulkan::Primitive::Triangles ? 1.0f : 0.0f;
            pc.params[1] = c.size;

            vkCmdPushConstants(cmd, m_pipelineLayout,
                               VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                               0, sizeof(pc), &pc);
            vkCmdDraw(cmd, c.vertexCount, 1, c.firstVertex, 0);
        }
    }

    // Interface (ImGui) por cima da cena, no mesmo render pass
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);

    vkCmdEndRenderPass(cmd);
    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");
}

void RendererGlfwVulkan::drawFrame(DrawerVulkan &drawer)
{
    // 1. Espera a GPU terminar o quadro anterior
    vkWaitForFences(m_device, 1, &m_frameFence, VK_TRUE, UINT64_MAX);

    if (m_swapchainDirty)
        recreateSwapchain();

    // 2. Pede uma imagem da swapchain para desenhar
    std::uint32_t imageIndex = 0;
    VkResult result = vkAcquireNextImageKHR(m_device, m_swapchain, UINT64_MAX,
                                            m_imageAvailable, VK_NULL_HANDLE, &imageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR)
    {
        recreateSwapchain();
        return;
    }
    if (result != VK_SUBOPTIMAL_KHR)
        check(result, "vkAcquireNextImageKHR");

    vkResetFences(m_device, 1, &m_frameFence);

    // 3. Copia os vértices e grava os comandos
    uploadVertices(drawer);
    for (const DrawerVulkan *scene : drawer.m_scenes)
        uploadVertices(*scene);
    freeUnusedBuffers();
    vkResetCommandBuffer(m_commandBuffer, 0);
    recordCommands(m_commandBuffer, drawer, imageIndex);

    // 4. Envia para a GPU: espera a imagem ficar livre, avisa quando terminar
    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &m_imageAvailable;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &m_commandBuffer;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &m_renderFinished[imageIndex];
    check(vkQueueSubmit(m_queue, 1, &submit, m_frameFence), "vkQueueSubmit");

    // 5. Mostra a imagem na janela
    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &m_renderFinished[imageIndex];
    present.swapchainCount = 1;
    present.pSwapchains = &m_swapchain;
    present.pImageIndices = &imageIndex;
    result = vkQueuePresentKHR(m_queue, &present);

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
        m_swapchainDirty = true;
    else
        check(result, "vkQueuePresentKHR");
}

void RendererGlfwVulkan::cleanupVulkan()
{
    if (m_device != VK_NULL_HANDLE)
    {
        vkDeviceWaitIdle(m_device);

        for (auto &[id, vb] : m_vertexBuffers)
            if (vb.buffer != VK_NULL_HANDLE)
            {
                vkDestroyBuffer(m_device, vb.buffer, nullptr);
                vkFreeMemory(m_device, vb.memory, nullptr);
            }
        m_vertexBuffers.clear();

        vkDestroyFence(m_device, m_frameFence, nullptr);
        vkDestroySemaphore(m_device, m_imageAvailable, nullptr);
        vkDestroyCommandPool(m_device, m_commandPool, nullptr);

        vkDestroyPipeline(m_device, m_trianglePipeline, nullptr);
        vkDestroyPipeline(m_device, m_linePipeline, nullptr);
        vkDestroyPipeline(m_device, m_pointPipeline, nullptr);
        vkDestroyPipelineLayout(m_device, m_pipelineLayout, nullptr);

        if (m_swapchain != VK_NULL_HANDLE)
            destroySwapchain();

        vkDestroyRenderPass(m_device, m_renderPass, nullptr);
        vkDestroyDevice(m_device, nullptr);
    }

    if (m_instance != VK_NULL_HANDLE)
    {
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
        vkDestroyInstance(m_instance, nullptr);
    }

    m_device = VK_NULL_HANDLE;
    m_instance = VK_NULL_HANDLE;
}

// ─────────────────────────────────────────────────────────────────────────────
//  ImGui
// ─────────────────────────────────────────────────────────────────────────────
void RendererGlfwVulkan::initImGui()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    // O ImGui precisa de descritores para a textura da fonte
    VkDescriptorPoolSize poolSize{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 16};
    VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets = 16;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    check(vkCreateDescriptorPool(m_device, &poolInfo, nullptr, &m_imguiDescriptorPool), "vkCreateDescriptorPool");

    ImGui_ImplGlfw_InitForVulkan(m_window, true);

    ImGui_ImplVulkan_InitInfo info{};
    info.ApiVersion = VK_API_VERSION_1_1;
    info.Instance = m_instance;
    info.PhysicalDevice = m_physicalDevice;
    info.Device = m_device;
    info.QueueFamily = m_queueFamily;
    info.Queue = m_queue;
    info.DescriptorPool = m_imguiDescriptorPool;
    info.RenderPass = m_renderPass;
    info.MinImageCount = m_minImageCount;
    info.ImageCount = static_cast<std::uint32_t>(m_images.size());
    info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    ImGui_ImplVulkan_Init(&info);
}

void RendererGlfwVulkan::shutdownImGui()
{
    if (!ImGui::GetCurrentContext())
        return;

    vkDeviceWaitIdle(m_device);
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    vkDestroyDescriptorPool(m_device, m_imguiDescriptorPool, nullptr);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Loop principal
// ─────────────────────────────────────────────────────────────────────────────
void RendererGlfwVulkan::run(const int w, const int h, const std::string &t)
{
    // Garante shutdown correto mesmo se algo lançar exceção.
    struct ShutdownGuard
    {
        RendererGlfwVulkan *self;
        bool initialized = false;
        ~ShutdownGuard()
        {
            if (initialized)
                self->onShutdown();
            self->shutdownImGui();
            self->cleanupVulkan();
            if (self->m_window)
            {
                glfwDestroyWindow(self->m_window);
                self->m_window = nullptr;
            }
            glfwTerminate();
        }
    } guard{this};

    initGLFW(w, h, t);
    initVulkan();
    initImGui();

    m_camera.resize(m_lastFbW, m_lastFbH);
    onInit(w, h, t);
    guard.initialized = true;

    using clock = std::chrono::steady_clock;
    auto lastTime = clock::now();
    DrawerVulkan drawer;

    while (!glfwWindowShouldClose(m_window))
    {
        const auto frameBegin = clock::now();
        const float dt = std::chrono::duration<float>(frameBegin - lastTime).count();
        lastTime = frameBegin;

        glfwPollEvents();
        updateGamepad();
        int fbW = 0, fbH = 0;

        glfwGetFramebufferSize(m_window, &fbW, &fbH);
        if (fbW != m_lastFbW || fbH != m_lastFbH)
        {
            onFramebufferResize(fbW, fbH);
        }

        onUpdate(dt);

        // Janela minimizada: não há imagem para desenhar
        const bool minimized = (fbW == 0 || fbH == 0);

        if (!minimized && shouldRender())
        {
            // Cena: o drawer só coleta os vértices
            drawer.frameBegin();
            updateCamera();
            onRender(drawer);

            // Interface
            ImGui_ImplVulkan_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            onUI();
            ImGui::Render();

            // Envia tudo para a GPU e mostra na tela
            drawFrame(drawer);
        }

        // Nota: com present mode FIFO (vsync), a apresentação já trava na taxa
        // do monitor. Esse sleep só tem efeito quando targetFPS() < taxa do
        // monitor; acima disso quem manda é o vsync, não o cap manual.
        const int fpsTarg = targetFPS();
        if (fpsTarg > 0)
        {
            const auto targetFrameTime = std::chrono::duration<float>(1.0f / static_cast<float>(fpsTarg));
            const auto frameDuration = clock::now() - frameBegin;

            if (frameDuration < targetFrameTime)
                std::this_thread::sleep_for(targetFrameTime - frameDuration);
        }
        else if (minimized)
        {
            // Evita ocupar 100% da CPU enquanto minimizado
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }

        inputMutable().resetFrameData();
    }
}

void RendererGlfwVulkan::onWindowResize(int width, int height)
{
    m_camera.resize(width, height);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Callbacks GLFW (estáticos)
// ─────────────────────────────────────────────────────────────────────────────
void RendererGlfwVulkan::keyCallback(GLFWwindow *window, int key, int, int action, int)
{
    auto *self = static_cast<RendererGlfwVulkan *>(glfwGetWindowUserPointer(window));
    if (!self || key < 0 || key >= 512)
        return;
    self->inputMutable().m_keys[key] = (action != GLFW_RELEASE);
}

void RendererGlfwVulkan::mouseButtonCallback(GLFWwindow *window, int button, int action, int)
{
    auto *self = static_cast<RendererGlfwVulkan *>(glfwGetWindowUserPointer(window));
    if (!self || button < 0 || button >= 8)
        return;
    self->inputMutable().m_mouseButtons[button] = (action == GLFW_PRESS);
}

void RendererGlfwVulkan::cursorPosCallback(GLFWwindow *window, double x, double y)
{
    auto *self = static_cast<RendererGlfwVulkan *>(glfwGetWindowUserPointer(window));
    if (!self)
        return;
    self->inputMutable().m_mouseX = x;
    self->inputMutable().m_mouseY = y;
}

void RendererGlfwVulkan::scrollCallback(GLFWwindow *window, double /*dx*/, double dy)
{
    auto *self = static_cast<RendererGlfwVulkan *>(glfwGetWindowUserPointer(window));
    if (!self)
        return;
    self->inputMutable().m_scrollOffset = dy;
}

void RendererGlfwVulkan::windowSizeCallback(GLFWwindow *window, int width, int height)
{
    auto *self = static_cast<RendererGlfwVulkan *>(glfwGetWindowUserPointer(window));
    if (!self)
        return;
    self->onWindowResize(width, height);
}

/** @brief Conteúdo da janela perdido (por exemplo, ao ser descoberta): repassa a onWindowRefresh(). */
void RendererGlfwVulkan::windowRefreshCallback(GLFWwindow *window)
{
    auto *self = static_cast<RendererGlfwVulkan *>(glfwGetWindowUserPointer(window));
    if (!self)
        return;
    self->onWindowRefresh();
}

void RendererGlfwVulkan::framebufferSizeCallback(GLFWwindow *window, int /*w*/, int /*h*/)
{
    auto *self = static_cast<RendererGlfwVulkan *>(glfwGetWindowUserPointer(window));
    if (!self)
        return;

    // Ignora o w/h do callback — no Windows ao maximizar eles podem vir
    // desatualizados. Sempre consulte o framebuffer.
    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    self->onFramebufferResize(fbW, fbH);
}

void RendererGlfwVulkan::onFramebufferResize(int width, int height)
{
    if (width <= 0)
        width = 1;
    if (height <= 0)
        height = 1;

    m_lastFbW = width;
    m_lastFbH = height;

    // A swapchain é refeita no próximo quadro, com o tamanho novo
    m_swapchainDirty = true;
    m_camera.resize(width, height);
}
