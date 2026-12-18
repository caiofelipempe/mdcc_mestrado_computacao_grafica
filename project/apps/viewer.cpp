// Visualizador interativo: mostra a curvatura estimada, a exata, o erro e a
// qualidade da malha como mapa de cores, para inspecionar onde os estimadores falham.
//
// Câmera (trackball): botão direito arrasta para girar, roda do mouse para aproximar.
//   - dentro do círculo: arraste reto gira em torno do eixo perpendicular ao movimento;
//   - fora do círculo: movimento circular gira em torno da frente da câmera.

#include "renderer_glfw_vulkan.hpp"

#include "estimators.hpp"
#include "mesh_utils.hpp"
#include "metrics.hpp"
#include "quality.hpp"
#include "surfaces.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace curvature;
using geometry::Vec3f;

namespace
{
    enum class Display
    {
        EstimatedK,
        ExactK,
        ErrorK,
        EstimatedH,
        ExactH,
        ErrorH,
        MinAngle,
    };

    const char *DisplayNames[] = {
        "K estimado (deficit angular)", "K exato", "Erro de K",
        "H estimado (Laplaciano cotangente)", "H exato", "Erro de H",
        "Angulo minimo (graus)"};

    // Valores com sinal: azul (negativo) -> branco (zero) -> vermelho (positivo)
    Color divergingColor(double value, double range)
    {
        const float t = static_cast<float>(std::clamp(value / range, -1.0, 1.0));
        if (t < 0.0f)
            return {1.0f + t, 1.0f + 0.6f * t, 1.0f, 1.0f};
        return {1.0f, 1.0f - 0.6f * t, 1.0f - t, 1.0f};
    }

    // Valores não negativos: azul escuro (0) -> amarelo (máximo)
    Color sequentialColor(double value, double range)
    {
        const float t = static_cast<float>(std::clamp(value / range, 0.0, 1.0));
        return {0.15f + 0.85f * t, 0.15f + 0.75f * t, 0.45f - 0.35f * t, 1.0f};
    }

    // Percentil 98 do valor absoluto: escala robusta a poucos vértices extremos
    double robustRange(const std::vector<double> &values, const std::vector<bool> &boundary)
    {
        std::vector<double> abs;
        for (std::size_t i = 0; i < values.size(); ++i)
            if (!boundary[i] && std::isfinite(values[i]))
                abs.push_back(std::abs(values[i]));

        if (abs.empty())
            return 1.0;

        const std::size_t k = abs.size() * 98 / 100;
        std::nth_element(abs.begin(), abs.begin() + k, abs.end());
        return std::max(abs[k], 1e-12);
    }

} // namespace

class Viewer : public RendererGlfwVulkan
{
protected:
    void onInit(int, int, const std::string &) override
    {
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        camera().setDistance(4.0f);

        // Guarda a pose inicial para o botão "Resetar camera"
        m_initialRotation = camera().rotation();
        m_initialTarget = camera().target();
        m_initialDistance = camera().distance();
        rebuild();
    }

    void onUpdate(float) override
    {
        // Câmera só responde quando o mouse não está sobre a interface
        const InputState &in = input();
        const bool overUI = ImGui::GetIO().WantCaptureMouse;

        const float x0 = static_cast<float>(m_lastMouseX), y0 = static_cast<float>(m_lastMouseY);
        const float x1 = static_cast<float>(in.m_mouseX), y1 = static_cast<float>(in.m_mouseY);
        m_lastMouseX = in.m_mouseX;
        m_lastMouseY = in.m_mouseY;

        m_rotating = in.rightMouse() && !overUI;
        if (overUI)
            return;

        if (m_rotating)
        {
            float cx, cy, radius;
            arcballCircle(cx, cy, radius);
            camera().arcball(x0, y0, x1, y1, cx, cy, radius);
        }

        if (in.scrollOffset() != 0.0)
            camera().zoom(static_cast<float>(in.scrollOffset()) * 0.3f);
    }

    void onRender(DrawerVulkan &drawer) override
    {
        drawer.rastColoredFaces(m_trianglePoints.data(), m_triangleColors.data(), m_trianglePoints.size() / 3);

        if (m_showEdges)
            drawer.rastLines(m_edgePoints.data(), m_edgePoints.size() / 2, Color{0.1f, 0.1f, 0.1f, 1.0f}, 1.0f);
    }

    void onUI() override
    {
        // Mostra o círculo do trackball enquanto gira
        if (m_rotating)
        {
            float cx, cy, radius;
            arcballCircle(cx, cy, radius);
            ImGui::GetBackgroundDrawList()->AddCircle({cx, cy}, radius, IM_COL32(255, 255, 255, 60), 96, 1.5f);
        }

        ImGui::SetNextWindowPos({10, 10}, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize({380, 0}, ImGuiCond_FirstUseEver);
        ImGui::Begin("Curvatura");

        bool changed = false;

        ImGui::SeparatorText("Malha");
        int kind = static_cast<int>(m_surface.kind);
        const char *names[] = {surfaceName(SurfaceKind::Sphere), surfaceName(SurfaceKind::Torus),
                               surfaceName(SurfaceKind::Saddle), surfaceName(SurfaceKind::Ellipsoid)};
        if (ImGui::Combo("Superficie", &kind, names, 4))
        {
            m_surface.kind = static_cast<SurfaceKind>(kind);
            changed = true;
        }
        changed |= ImGui::SliderInt("Nivel", &m_level, 0, 6);
        changed |= ImGui::SliderFloat("Jitter tangencial", &m_jitter, 0.0f, 0.45f, "%.2f h");
        changed |= ImGui::SliderFloat("Ruido normal", &m_noise, 0.0f, 0.2f, "%.3f h");
        changed |= ImGui::InputInt("Semente", &m_seed);

        ImGui::SeparatorText("Exibicao");
        changed |= ImGui::Combo("Valor", &m_display, DisplayNames, IM_ARRAYSIZE(DisplayNames));
        changed |= ImGui::Checkbox("Escala automatica", &m_autoRange);
        if (!m_autoRange)
            changed |= ImGui::DragFloat("Escala", &m_range, 0.01f, 1e-4f, 1e4f, "%.4f", ImGuiSliderFlags_Logarithmic);
        ImGui::Checkbox("Arestas", &m_showEdges);

        if (changed)
            rebuild();

        ImGui::SeparatorText("Estatisticas (vertices interiores)");
        ImGui::Text("Vertices: %zu   Faces: %zu   chi = %d", m_mesh.vertexCount(), m_mesh.faceCount(), m_euler);
        ImGui::Text("h medio: %.4g", m_h);
        ImGui::Text("Escala de cor: +/- %.4g", m_range);

        if (ImGui::BeginTable("erros", 4, ImGuiTableFlags_Borders))
        {
            ImGui::TableSetupColumn("Estimador");
            ImGui::TableSetupColumn("RMSE");
            ImGui::TableSetupColumn("Erro max");
            ImGui::TableSetupColumn("Invalidos");
            ImGui::TableHeadersRow();

            const ErrorStats *stats[] = {&m_errorK, &m_errorH};
            const char *labels[] = {"K deficit", "H cotangente"};
            for (int i = 0; i < 2; ++i)
            {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(labels[i]);
                ImGui::TableNextColumn();
                ImGui::Text("%.3g", stats[i]->rmse);
                ImGui::TableNextColumn();
                ImGui::Text("%.3g", stats[i]->maxAbs);
                ImGui::TableNextColumn();
                ImGui::Text("%d", stats[i]->invalid);
            }
            ImGui::EndTable();
        }

        ImGui::SeparatorText("Camera");
        if (ImGui::Button("Resetar camera"))
            resetCamera();
        ImGui::TextDisabled("Botao direito: girar (fora do circulo: rolar)");
        ImGui::TextDisabled("Roda: zoom");
        ImGui::End();
    }

private:
    // Círculo do trackball: centro da janela, raio de 45% do menor lado
    static void arcballCircle(float &cx, float &cy, float &radius)
    {
        const ImVec2 size = ImGui::GetIO().DisplaySize; // mesmas coordenadas do mouse
        cx = 0.5f * size.x;
        cy = 0.5f * size.y;
        radius = 0.45f * std::min(size.x, size.y);
    }

    // Volta à pose inicial (rotação, alvo e distância). Não recria a Camera
    // inteira para não perder a proporção da janela.
    void resetCamera()
    {
        camera().setRotation(m_initialRotation);
        camera().setTarget(m_initialTarget);
        camera().setDistance(m_initialDistance);
    }

    // Refaz malha, estimativas e cores a partir dos parâmetros da interface
    void rebuild()
    {
        m_mesh = makeMesh(m_surface, m_level);
        jitterTangential(m_mesh, m_surface, m_jitter, static_cast<std::uint32_t>(m_seed));
        addNormalNoise(m_mesh, m_surface, m_noise, static_cast<std::uint32_t>(m_seed) + 1000);

        m_h = meanEdgeLength(m_mesh);
        m_euler = eulerCharacteristic(m_mesh);
        const auto boundary = boundaryVertices(m_mesh);

        const auto estimatedK = gaussianAngleDefect(m_mesh);
        const auto exactK = exactValues(m_surface, m_mesh, Quantity::Gaussian);
        const auto estimatedH = meanCotangentLaplacian(m_mesh);
        const auto exactH = exactValues(m_surface, m_mesh, Quantity::Mean);
        m_errorK = computeErrors(estimatedK, exactK, boundary);
        m_errorH = computeErrors(estimatedH, exactH, boundary);

        // Valor exibido em cada vértice
        std::vector<double> value(m_mesh.vertexCount());
        const auto quality = vertexQuality(m_mesh);
        for (std::size_t i = 0; i < value.size(); ++i)
        {
            switch (static_cast<Display>(m_display))
            {
            case Display::EstimatedK: value[i] = estimatedK[i]; break;
            case Display::ExactK: value[i] = exactK[i]; break;
            case Display::ErrorK: value[i] = std::abs(estimatedK[i] - exactK[i]); break;
            case Display::EstimatedH: value[i] = estimatedH[i]; break;
            case Display::ExactH: value[i] = exactH[i]; break;
            case Display::ErrorH: value[i] = std::abs(estimatedH[i] - exactH[i]); break;
            case Display::MinAngle: value[i] = quality[i].minAngle; break;
            }
        }

        const auto display = static_cast<Display>(m_display);
        const bool signedValue = display == Display::EstimatedK || display == Display::ExactK ||
                                 display == Display::EstimatedH || display == Display::ExactH;

        if (m_autoRange)
            m_range = static_cast<float>(display == Display::MinAngle ? 60.0 : robustRange(value, boundary));

        auto colorOf = [&](std::size_t i) -> Color
        {
            if (boundary[i] || !std::isfinite(value[i]))
                return {0.5f, 0.5f, 0.5f, 1.0f}; // indefinido: cinza
            return signedValue ? divergingColor(value[i], m_range) : sequentialColor(value[i], m_range);
        };

        // Triângulos e arestas no formato do drawer (float)
        auto toFloat = [](const Vec3d &p)
        { return Vec3f{static_cast<float>(p[0]), static_cast<float>(p[1]), static_cast<float>(p[2])}; };

        m_trianglePoints.clear();
        m_triangleColors.clear();
        for (const auto &f : m_mesh.faces())
            for (std::size_t v : f.indices)
            {
                m_trianglePoints.push_back(toFloat(m_mesh.vertices()[v]));
                m_triangleColors.push_back(colorOf(v));
            }

        m_edgePoints.clear();
        for (const auto &e : m_mesh.edges())
        {
            m_edgePoints.push_back(toFloat(m_mesh.vertices()[e.v1]));
            m_edgePoints.push_back(toFloat(m_mesh.vertices()[e.v2]));
        }
    }

    // Parâmetros da interface
    Surface m_surface;
    int m_level = 3;
    float m_jitter = 0.0f;
    float m_noise = 0.0f;
    int m_seed = 1;
    int m_display = static_cast<int>(Display::ErrorH);
    bool m_autoRange = true;
    float m_range = 1.0f;
    bool m_showEdges = true;

    // Dados calculados
    Mesh3d m_mesh;
    double m_h = 0.0;
    int m_euler = 0;
    ErrorStats m_errorK, m_errorH;
    std::vector<Vec3f> m_trianglePoints;
    std::vector<Color> m_triangleColors;
    std::vector<Vec3f> m_edgePoints;

    double m_lastMouseX = 0.0;
    double m_lastMouseY = 0.0;
    bool m_rotating = false;

    geometry::Rot3f m_initialRotation;
    Vec3f m_initialTarget;
    float m_initialDistance = 4.0f;
};

int main()
{
    Viewer viewer;
    viewer.run(1280, 800, "Dissertacao - Curvatura Discreta");
}
