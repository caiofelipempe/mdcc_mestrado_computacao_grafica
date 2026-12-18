#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

#include "renderer.hpp"

#include "drawer_vulkan.hpp"

struct GLFWwindow;

// Renderer com janela GLFW e desenho em Vulkan.
//
// O ImGui também é gerenciado aqui: o contexto já existe quando onInit() é
// chamado (dá para mudar estilo e flags), e dentro de onUI() basta chamar as
// funções ImGui::... normalmente — sem NewFrame()/Render().
class RendererGlfwVulkan : public Renderer<DrawerVulkan>
{
public:
    RendererGlfwVulkan();

    ~RendererGlfwVulkan() override;

    void run(
        int width,
        int height,
        const std::string &title) override;

protected:
    virtual void onInit(
        int initialWidth,
        int initialHeight,
        const std::string &initialTitle) override {};

    virtual void onUpdate(
        float dt) override {};

    virtual void onRender(DrawerVulkan &drawer) override {};

    virtual void onUI() override {};

    virtual void onShutdown() override {};

    virtual void onWindowResize(int width, int height);

    // O sistema pediu para redesenhar a janela (conteúdo perdido). Quem sobrescreve
    // shouldRender() deve usar isto para forçar um novo quadro.
    virtual void onWindowRefresh() {}

private:
    // ── Janela ───────────────────────────────────────────────────────
    void initGLFW(
        int width,
        int height,
        const std::string &title);

    void updateCamera();

    void updateGamepad();

    // ── Vulkan ───────────────────────────────────────────────────────
    void initVulkan();
    void createInstance();
    void pickPhysicalDevice();
    void createDevice();
    void createRenderPass();
    void createSwapchain();
    void destroySwapchain();
    void recreateSwapchain();
    void createPipelines();
    void createCommandsAndSync();
    void uploadVertices(const DrawerVulkan &drawer);
    void freeUnusedBuffers();
    void recordCommands(VkCommandBuffer cmd, const DrawerVulkan &drawer, std::uint32_t imageIndex);
    void drawFrame(DrawerVulkan &drawer);
    void cleanupVulkan();

    // ── ImGui ────────────────────────────────────────────────────────
    void initImGui();
    void shutdownImGui();

    // ── Callbacks GLFW ───────────────────────────────────────────────
    static void keyCallback(
        GLFWwindow *window,
        int key,
        int scancode,
        int action,
        int mods);

    static void mouseButtonCallback(
        GLFWwindow *window,
        int button,
        int action,
        int mods);

    static void cursorPosCallback(
        GLFWwindow *window,
        double x,
        double y);

    static void scrollCallback(
        GLFWwindow *window,
        double dx,
        double dy);

    static void windowSizeCallback(
        GLFWwindow *window,
        int width,
        int height);

    static void framebufferSizeCallback(GLFWwindow *, int, int);

    static void windowRefreshCallback(GLFWwindow *window);

    void onFramebufferResize(int width, int height);

private:
    GLFWwindow *m_window{};
    int m_lastFbW = 0;
    int m_lastFbH = 0;

    // Matriz projeção * câmera (coluna-maior, como no GLSL)
    float m_viewProj[16]{};

    // ── Objetos Vulkan ───────────────────────────────────────────────
    VkInstance m_instance = VK_NULL_HANDLE;
    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    std::uint32_t m_queueFamily = 0; // gráfica e apresentação na mesma fila
    VkQueue m_queue = VK_NULL_HANDLE;
    bool m_wideLines = false;

    // Swapchain: as imagens que vão para a tela
    VkSurfaceFormatKHR m_surfaceFormat{};
    VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
    VkExtent2D m_extent{};
    std::uint32_t m_minImageCount = 2;
    std::vector<VkImage> m_images;
    std::vector<VkImageView> m_imageViews;
    std::vector<VkFramebuffer> m_framebuffers;
    std::vector<VkSemaphore> m_renderFinished; // um por imagem da swapchain
    bool m_swapchainDirty = false;

    // Buffer de profundidade (z-buffer)
    VkFormat m_depthFormat = VK_FORMAT_D32_SFLOAT;
    VkImage m_depthImage = VK_NULL_HANDLE;
    VkDeviceMemory m_depthMemory = VK_NULL_HANDLE;
    VkImageView m_depthView = VK_NULL_HANDLE;

    VkRenderPass m_renderPass = VK_NULL_HANDLE;

    // Um pipeline por primitiva (triângulos, linhas, pontos), mesmos shaders
    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_trianglePipeline = VK_NULL_HANDLE;
    VkPipeline m_linePipeline = VK_NULL_HANDLE;
    VkPipeline m_pointPipeline = VK_NULL_HANDLE;

    // Comandos e sincronização (um quadro em voo por vez, para simplificar)
    VkCommandPool m_commandPool = VK_NULL_HANDLE;
    VkCommandBuffer m_commandBuffer = VK_NULL_HANDLE;
    VkSemaphore m_imageAvailable = VK_NULL_HANDLE;
    VkFence m_frameFence = VK_NULL_HANDLE;

    // Um buffer de vértices por drawer (o do quadro e cada cena gravada com
    // DrawerVulkan::draw). Os vértices só são copiados quando a versão do
    // drawer muda; buffers de drawers que deixaram de ser desenhados são liberados.
    struct VertexBuffer
    {
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        void *mapped = nullptr;
        VkDeviceSize capacity = 0;
        std::uint64_t version = ~0ull; // versão do drawer copiada por último
        bool used = false;             // desenhado neste quadro
    };
    std::map<std::uint64_t, VertexBuffer> m_vertexBuffers; // chave: id do drawer

    std::string m_deviceName; // GPU escolhida

    VkDescriptorPool m_imguiDescriptorPool = VK_NULL_HANDLE;

protected:
    GLFWwindow *const window()
    {
        return m_window;
    }

    // Nome da GPU usada (ex.: para saber se é a placa de vídeo ou o llvmpipe, na CPU)
    const std::string &gpuName() const
    {
        return m_deviceName;
    }
};
