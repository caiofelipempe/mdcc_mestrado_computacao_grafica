/**
 * @file curvature_app.cpp
 * @brief App que pinta sobre as superfícies analíticas a curvatura estimada, a exata,
 *        o erro absoluto e os indicadores de qualidade da malha.
 */

#include "app.hpp"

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

    /** @brief Percentil 98 de |valor| nos vértices interiores: escala de cores pouco sensível a extremos isolados. */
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

/** @brief App de visualização da curvatura e do erro dos estimadores. */
class CurvatureApp : public App
{
public:
    CurvatureApp() { rebuild(); }

    const char *name() const override { return "Curvatura"; }

    // A cena gravada em m_faces e m_edges é reutilizada; os buffers só são reenviados quando mudam
    void render(DrawerVulkan &drawer) override
    {
        drawer.draw(m_faces);
        if (m_showEdges)
            drawer.draw(m_edges);
    }

    void ui() override
    {
        ImGui::SetNextWindowPos({10, 30}, ImGuiCond_Appearing); // abaixo do menu, ao abrir o app
        ImGui::SetNextWindowSize({380, 0}, ImGuiCond_FirstUseEver);
        ImGui::Begin("Curvatura");

        bool changed = false;

        ImGui::SeparatorText("Malha");
        int kind = static_cast<int>(m_surface.kind);
        const char *names[] = {surfaceName(SurfaceKind::Sphere), surfaceName(SurfaceKind::Torus),
                               surfaceName(SurfaceKind::Saddle), surfaceName(SurfaceKind::Ellipsoid)};
        const bool kindChanged = ImGui::Combo("Superficie", &kind, names, 4);
        m_surface.kind = static_cast<SurfaceKind>(kind);
        changed |= m_rebuild.apply(kindChanged);
        changed |= m_rebuild.apply(ImGui::SliderInt("Nivel", &m_level, 0, 6));
        changed |= m_rebuild.apply(ImGui::SliderFloat("Jitter tangencial", &m_jitter, 0.0f, 0.45f, "%.2f h"));
        changed |= m_rebuild.apply(ImGui::SliderFloat("Ruido normal", &m_noise, 0.0f, 0.2f, "%.3f h"));
        changed |= m_rebuild.apply(ImGui::InputInt("Semente", &m_seed));

        ImGui::SeparatorText("Exibicao");
        changed |= m_rebuild.apply(ImGui::Combo("Valor", &m_display, DisplayNames, IM_ARRAYSIZE(DisplayNames)));
        changed |= m_rebuild.apply(ImGui::Checkbox("Escala automatica", &m_autoRange));
        if (!m_autoRange)
            changed |= m_rebuild.apply(
                ImGui::DragFloat("Escala", &m_range, 0.01f, 1e-4f, 1e4f, "%.4f", ImGuiSliderFlags_Logarithmic));
        ImGui::Checkbox("Arestas", &m_showEdges);
        if (m_rebuild.slow())
            ImGui::TextDisabled("Malha grande (%.0f ms): mudancas aplicadas ao soltar", m_rebuild.lastMs());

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

        ImGui::End();
    }

private:
    /** @brief Recalcula malha, estimativas, erros e cores a partir dos parâmetros da interface. */
    void rebuild()
    {
        m_rebuild.start();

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
            return signedValue ? divergingColor(value[i], m_range) : sequentialColor(value[i] / m_range);
        };

        // Regrava triângulos e arestas nos drawers da cena; a nova versão dos drawers
        // faz o renderer reenviar os vértices para a GPU
        std::vector<Vec3f> points;
        std::vector<Color> colors;
        for (const auto &f : m_mesh.faces())
            for (std::size_t v : f.indices)
            {
                points.push_back(toFloat(m_mesh.vertices()[v]));
                colors.push_back(colorOf(v));
            }
        m_faces.clear();
        m_faces.rastColoredFaces(points.data(), colors.data(), points.size() / 3);

        points.clear();
        for (const auto &e : m_mesh.edges())
        {
            points.push_back(toFloat(m_mesh.vertices()[e.v1]));
            points.push_back(toFloat(m_mesh.vertices()[e.v2]));
        }
        m_edges.clear();
        m_edges.rastLines(points.data(), points.size() / 2, Color{0.1f, 0.1f, 0.1f, 1.0f}, 1.0f);

        m_rebuild.stop();
    }

    Surface m_surface;
    int m_level = 3;
    float m_jitter = 0.0f;
    float m_noise = 0.0f;
    int m_seed = 1;
    int m_display = static_cast<int>(Display::ErrorH);
    bool m_autoRange = true;
    float m_range = 1.0f;
    bool m_showEdges = true;

    Mesh3d m_mesh;
    double m_h = 0.0;
    int m_euler = 0;
    ErrorStats m_errorK, m_errorH;

    DrawerVulkan m_faces; ///< Triângulos coloridos (cena gravada).
    DrawerVulkan m_edges; ///< Arestas da malha (cena gravada).
    RebuildControl m_rebuild;
};

std::unique_ptr<App> makeCurvatureApp()
{
    return std::make_unique<CurvatureApp>();
}
