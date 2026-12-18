#pragma once

/**
 * @file renderer_glfw_vulkan.hpp
 * @brief Renderer com janela GLFW, desenho em Vulkan e interface ImGui.
 */

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

#include "renderer.hpp"

#include "drawer_vulkan.hpp"

struct GLFWwindow;

/**
 * @brief Renderer com janela GLFW e desenho em Vulkan.
 *
 * Usa um quadro em voo, present mode FIFO, um render pass com cor e profundidade
 * e um pipeline por primitiva (triângulos, linhas e pontos) com os mesmos shaders.
 * O contexto ImGui já existe em onInit(); NewFrame() e Render() são chamados pelo
 * renderer em volta de onUI().
 */
class RendererGlfwVulkan : public Renderer<DrawerVulkan>
{
public:
    RendererGlfwVulkan();

    ~RendererGlfwVulkan() override;

    /** @brief Cria a janela e os recursos Vulkan e executa o laço principal até a janela fechar. */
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

    /** @brief Tamanho da janela alterado (em coordenadas de tela). */
    virtual void onWindowResize(int width, int height);

    /**
     * @brief O sistema de janelas pediu redesenho (conteúdo perdido).
     *
     * Classes que sobrescrevem shouldRender() devem forçar um novo quadro aqui.
     */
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
    /** @brief Copia os vértices do drawer para seu buffer, se a versão mudou; realoca se a capacidade não basta. */
    void uploadVertices(const DrawerVulkan &drawer);
    /** @brief Libera os buffers de drawers que não foram desenhados no quadro. */
    void freeUnusedBuffers();
    /** @brief Grava o render pass: comandos do drawer do quadro, das cenas gravadas e do ImGui. */
    void recordCommands(VkCommandBuffer cmd, const DrawerVulkan &drawer, std::uint32_t imageIndex);
    /** @brief Adquire a imagem da swapchain, grava e submete os comandos e apresenta. */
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

    float m_viewProj[16]{}; ///< Projeção x vista, em ordem coluna-maior (layout do GLSL).

    // ── Objetos Vulkan ───────────────────────────────────────────────
    VkInstance m_instance = VK_NULL_HANDLE;
    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    std::uint32_t m_queueFamily = 0; ///< Família com suporte a gráficos e apresentação.
    VkQueue m_queue = VK_NULL_HANDLE;
    bool m_wideLines = false; ///< Dispositivo suporta linhas com largura diferente de 1.

    VkSurfaceFormatKHR m_surfaceFormat{};
    VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
    VkExtent2D m_extent{};
    std::uint32_t m_minImageCount = 2;
    std::vector<VkImage> m_images;
    std::vector<VkImageView> m_imageViews;
    std::vector<VkFramebuffer> m_framebuffers;
    std::vector<VkSemaphore> m_renderFinished; ///< Um por imagem da swapchain (sinalizado ao fim da renderização).
    bool m_swapchainDirty = false;            ///< Swapchain precisa ser recriada (redimensionamento ou VK_SUBOPTIMAL_KHR).

    VkFormat m_depthFormat = VK_FORMAT_D32_SFLOAT;
    VkImage m_depthImage = VK_NULL_HANDLE;
    VkDeviceMemory m_depthMemory = VK_NULL_HANDLE;
    VkImageView m_depthView = VK_NULL_HANDLE;

    VkRenderPass m_renderPass = VK_NULL_HANDLE;

    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_trianglePipeline = VK_NULL_HANDLE;
    VkPipeline m_linePipeline = VK_NULL_HANDLE;
    VkPipeline m_pointPipeline = VK_NULL_HANDLE;

    VkCommandPool m_commandPool = VK_NULL_HANDLE;
    VkCommandBuffer m_commandBuffer = VK_NULL_HANDLE;
    VkSemaphore m_imageAvailable = VK_NULL_HANDLE;
    VkFence m_frameFence = VK_NULL_HANDLE; ///< Sinalizada quando a GPU termina o quadro em voo.

    /** @brief Buffer de vértices persistente de um drawer, mapeado na memória do host. */
    struct VertexBuffer
    {
        VkBuffer buffer = VK_NULL_HANDLE;       ///< Buffer de vértices.
        VkDeviceMemory memory = VK_NULL_HANDLE; ///< Memória host-visible e coerente.
        void *mapped = nullptr;                 ///< Ponteiro persistente para a memória mapeada.
        VkDeviceSize capacity = 0;              ///< Tamanho alocado, em bytes.
        std::uint64_t version = ~0ull;          ///< Versão do drawer copiada por último.
        bool used = false;                      ///< Desenhado no quadro atual.
    };
    std::map<std::uint64_t, VertexBuffer> m_vertexBuffers; ///< Buffers indexados por DrawerVulkan::m_id.

    std::string m_deviceName; ///< Nome do dispositivo físico escolhido.

    VkDescriptorPool m_imguiDescriptorPool = VK_NULL_HANDLE;

protected:
    GLFWwindow *const window()
    {
        return m_window;
    }

    /** @brief Nome do dispositivo físico em uso (por exemplo, distingue GPU de llvmpipe). */
    const std::string &gpuName() const
    {
        return m_deviceName;
    }
};
