/**
 * @file degradation_app.cpp
 * @brief App que gera malhas degradadas sobre os patches paramétricos e pinta
 *        os indicadores de qualidade e a curvatura analítica de Dill.
 */

#include "app.hpp"

#include "degradations.hpp"
#include "mesh_utils.hpp"
#include "patches.hpp"
#include "quality.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

using namespace curvature;
using geometry::Vec3f;

namespace
{
    /** @brief Grandeza pintada na malha: as de triângulo têm cor constante por face; as de vértice são interpoladas. */
    enum class Display
    {
        MinAngle,      ///< Menor ângulo do triângulo.
        MaxAngle,      ///< Maior ângulo do triângulo.
        RadiusRatio,   ///< Razão de raios q do triângulo.
        Shape,         ///< Forma η do triângulo.
        Area,          ///< Área do triângulo relativa à maior.
        AreaVariation, ///< A_max / A_min no 1-anel do vértice.
        Valence,       ///< |valência - 6| do vértice.
        DillK,         ///< K analítica no vértice.
        DillH,         ///< H analítica no vértice.
        Plain,         ///< Cor única.
    };

    const char *DisplayNames[] = {
        "Angulo minimo (triangulo)",  "Angulo maximo (triangulo)", "Razao de raios q (triangulo)",
        "Forma eta (triangulo)",      "Area relativa (triangulo)", "Variacao de area (vertice)",
        "|valencia - 6| (vertice)",
        "K exata (Dill)",             "H exata (Dill)",            "Cor unica"};

    /** @brief Média e pior valor de um indicador nos vértices interiores. */
    struct Summary
    {
        double mean = 0.0, worst = 0.0;
    };

} // namespace

/** @brief App de visualização das malhas degradadas e de sua qualidade. */
class DegradationApp : public App
{
public:
    DegradationApp() { rebuild(); }

    const char *name() const override { return "Degradacao"; }

    // Vista oblíqua de cima, centrada no domínio [0, 1]² do modelo
    CameraPose initialCamera() const override { return {Vec3f{0.5f, 0.5f, 0.1f}, 2.2f, -60.0f}; }

    // A cena gravada é reutilizada; os buffers só são reenviados quando mudam
    void render(DrawerVulkan &drawer) override
    {
        drawer.draw(m_faces);
        if (m_showEdges)
            drawer.draw(m_edges);
        if (m_showPatches)
            drawer.draw(m_patches);
    }

    void ui() override
    {
        ImGui::SetNextWindowPos({10, 30}, ImGuiCond_Appearing); // abaixo do menu, ao abrir o app
        ImGui::SetNextWindowSize({400, 0}, ImGuiCond_FirstUseEver);
        ImGui::Begin("Degradacao controlada");

        bool changed = false;

        ImGui::SeparatorText("Modelo (patches de Sombra)");
        const char *models[] = {"Patch didatico (Bezier)", "Terreno (8x8 patches de Hermite)",
                                "Paraboloide (Bezier)"};
        changed |= m_rebuild.apply(ImGui::Combo("Modelo", &m_model, models, IM_ARRAYSIZE(models)));
        changed |= m_rebuild.apply(ImGui::SliderInt("Nivel", &m_level, 0, 6));

        ImGui::SeparatorText("Degradacao (cada fator sozinho)");
        changed |= m_rebuild.apply(
            ImGui::SliderFloat("Anisotropia", &m_anisotropy, 0.2f, 5.0f, "%.2f", ImGuiSliderFlags_Logarithmic));
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("> 1: agulhas   < 1: tampas   1: regular");
        changed |= m_rebuild.apply(ImGui::SliderFloat("Variacao de tamanho", &m_sizeRatio, 1.0f, 16.0f, "%.1f x",
                                                      ImGuiSliderFlags_Logarithmic));
        changed |= m_rebuild.apply(ImGui::SliderFloat("Jitter", &m_jitter, 0.0f, 0.45f, "%.2f passo"));
        changed |= m_rebuild.apply(ImGui::SliderFloat("Flips", &m_flips, 0.0f, 0.33f, "%.2f das arestas"));
        changed |= m_rebuild.apply(ImGui::SliderFloat("Ruido normal", &m_noise, 0.0f, 0.2f, "%.3f h"));
        changed |= m_rebuild.apply(ImGui::InputInt("Semente", &m_seed));
        if (ImGui::Button("Voltar a malha regular"))
        {
            m_anisotropy = m_sizeRatio = 1.0f;
            m_jitter = m_flips = m_noise = 0.0f;
            changed = true;
        }

        ImGui::SeparatorText("Exibicao");
        changed |= m_rebuild.apply(ImGui::Combo("Cor", &m_display, DisplayNames, IM_ARRAYSIZE(DisplayNames)));
        ImGui::Checkbox("Arestas", &m_showEdges);
        ImGui::SameLine();
        ImGui::Checkbox("Bordas dos patches", &m_showPatches);
        if (m_display == static_cast<int>(Display::Area))
            ImGui::TextDisabled("Claro = maior triangulo, escuro = menor");
        else if (m_display <= static_cast<int>(Display::Valence))
            ImGui::TextDisabled("Escuro = ruim, claro = ideal");

        if (m_rebuild.slow())
            ImGui::TextDisabled("Malha grande (%.0f ms): mudancas aplicadas ao soltar", m_rebuild.lastMs());

        if (changed)
            rebuild();

        ImGui::SeparatorText("Malha");
        ImGui::Text("Vertices: %zu   Triangulos: %zu   chi = %d", m_mesh.mesh.vertexCount(),
                    m_mesh.mesh.faceCount(), m_euler);
        ImGui::Text("Flips feitos: %d   Agulhas: %d   Tampas: %d", m_mesh.flipped, m_needles, m_caps);
        ImGui::TextDisabled("agulha: angulo minimo < 20   tampa: angulo maximo > 120");

        ImGui::SeparatorText("Indicadores (vertices interiores)");
        if (ImGui::BeginTable("indicadores", 4, ImGuiTableFlags_Borders))
        {
            ImGui::TableSetupColumn("Indicador");
            ImGui::TableSetupColumn("Ideal");
            ImGui::TableSetupColumn("Media");
            ImGui::TableSetupColumn("Pior");
            ImGui::TableHeadersRow();

            const char *names[] = {"Angulo minimo", "Angulo maximo", "Razao de raios q", "Forma eta",
                                   "Variacao de area", "|valencia - 6|"};
            const char *ideal[] = {"60", "60", "1", "1", "1", "0"};
            for (int i = 0; i < 6; ++i)
            {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(names[i]);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(ideal[i]);
                ImGui::TableNextColumn();
                ImGui::Text("%.3g", m_summary[i].mean);
                ImGui::TableNextColumn();
                ImGui::Text("%.3g", m_summary[i].worst);
            }
            ImGui::EndTable();
        }

        ImGui::End();
    }

private:
    PatchModel currentModel() const
    {
        switch (m_model)
        {
        case 1:
            return makeTerrain(8);
        case 2:
            return makeParaboloidPatch();
        default:
            return makeTeachingPatch();
        }
    }

    /** @brief Recalcula malha, indicadores e cores a partir dos parâmetros da interface. */
    void rebuild()
    {
        m_rebuild.start();
        const PatchModel model = currentModel();

        Degradation d;
        d.anisotropy = m_anisotropy;
        d.sizeRatio = m_sizeRatio;
        d.jitter = m_jitter;
        d.flips = m_flips;
        d.noise = m_noise;
        d.seed = static_cast<std::uint32_t>(m_seed);
        m_mesh = makeDegradedMesh(model, m_level, d);

        const Mesh3d &mesh = m_mesh.mesh;
        const auto &V = mesh.vertices();
        m_euler = eulerCharacteristic(mesh);
        const auto boundary = boundaryVertices(mesh);
        const auto quality = vertexQuality(mesh);

        summarize(quality, boundary);

        // ── Valor por triângulo (indicadores de forma) ────────────────────
        const double toDegrees = 180.0 / std::numbers::pi;
        std::vector<double> faceValue; // já em [0, 1], 1 = ideal
        m_needles = m_caps = 0;

        double largestArea = 0.0;
        for (const auto &f : mesh.faces())
            largestArea = std::max(largestArea, triangleArea(V[f.indices[0]], V[f.indices[1]], V[f.indices[2]]));
        for (const auto &f : mesh.faces())
        {
            const Vec3d &a = V[f.indices[0]], &b = V[f.indices[1]], &c = V[f.indices[2]];
            const double angles[3] = {cornerAngle(a, b, c) * toDegrees, cornerAngle(b, c, a) * toDegrees,
                                      cornerAngle(c, a, b) * toDegrees};
            const double minAngle = std::min({angles[0], angles[1], angles[2]});
            const double maxAngle = std::max({angles[0], angles[1], angles[2]});
            m_needles += minAngle < 20.0 && maxAngle <= 120.0;
            m_caps += maxAngle > 120.0;

            switch (static_cast<Display>(m_display))
            {
            case Display::MinAngle: faceValue.push_back(minAngle / 60.0); break;
            case Display::MaxAngle: faceValue.push_back((180.0 - maxAngle) / 120.0); break;
            case Display::RadiusRatio: faceValue.push_back(radiusRatio(a, b, c)); break;
            case Display::Shape: faceValue.push_back(shapeQuality(a, b, c)); break;
            case Display::Area: faceValue.push_back(triangleArea(a, b, c) / largestArea); break;
            default: faceValue.push_back(1.0); break;
            }
        }

        // ── Valor por vértice ──────────────────────────────────────────────
        std::vector<double> vertexValue(V.size(), 0.0);
        double range = 1e-12;
        for (std::size_t i = 0; i < V.size(); ++i)
        {
            const SurfacePoint x = evaluate(model, m_mesh.st[i][0], m_mesh.st[i][1]);
            switch (static_cast<Display>(m_display))
            {
            case Display::AreaVariation: vertexValue[i] = 1.0 / quality[i].areaVariation; break;
            case Display::Valence: vertexValue[i] = 1.0 - quality[i].valenceDeviation / 3.0; break;
            case Display::DillK: vertexValue[i] = dillGaussianCurvature(x); break;
            case Display::DillH: vertexValue[i] = dillMeanCurvature(x); break;
            default: break;
            }
            range = std::max(range, std::abs(vertexValue[i]));
        }

        const auto display = static_cast<Display>(m_display);
        const bool perFace = display <= Display::Area;
        const bool signedValue = display == Display::DillK || display == Display::DillH;

        // Regrava triângulos, arestas e bordas dos patches nos drawers da cena; a nova
        // versão dos drawers faz o renderer reenviar os vértices para a GPU
        std::vector<Vec3f> points;
        std::vector<Color> colors;
        for (std::size_t f = 0; f < mesh.faceCount(); ++f)
            for (std::size_t v : mesh.faces()[f].indices)
            {
                points.push_back(toFloat(V[v]));
                if (display == Display::Plain)
                    colors.push_back({0.75f, 0.75f, 0.8f, 1.0f});
                else if (perFace)
                    colors.push_back(sequentialColor(faceValue[f]));
                else if (signedValue)
                    colors.push_back(divergingColor(vertexValue[v], range));
                else
                    colors.push_back(sequentialColor(vertexValue[v]));
            }
        m_faces.clear();
        m_faces.rastColoredFaces(points.data(), colors.data(), points.size() / 3);

        points.clear();
        for (const auto &e : mesh.edges())
        {
            points.push_back(toFloat(V[e.v1]));
            points.push_back(toFloat(V[e.v2]));
        }
        m_edges.clear();
        m_edges.rastLines(points.data(), points.size() / 2, Color{0.1f, 0.1f, 0.1f, 1.0f}, 1.0f);

        // Curvas de borda de cada patch: s = i / nu e t = j / nv
        points.clear();
        const int samples = 64;
        auto addCurve = [&](auto point)
        {
            for (int k = 0; k < samples; ++k)
            {
                points.push_back(toFloat(point(double(k) / samples)));
                points.push_back(toFloat(point(double(k + 1) / samples)));
            }
        };
        for (int i = 0; i <= model.nu; ++i)
            addCurve([&](double t) { return evaluate(model, double(i) / model.nu, t).p; });
        for (int j = 0; j <= model.nv; ++j)
            addCurve([&](double s) { return evaluate(model, s, double(j) / model.nv).p; });
        m_patches.clear();
        m_patches.rastLines(points.data(), points.size() / 2, Color{1.0f, 0.45f, 0.0f, 1.0f}, 2.0f);

        m_rebuild.stop();
    }

    /** @brief Média e pior valor de cada indicador nos vértices interiores. */
    void summarize(const std::vector<VertexQuality> &q, const std::vector<bool> &boundary)
    {
        std::vector<double> values[6];
        for (std::size_t i = 0; i < q.size(); ++i)
        {
            if (boundary[i])
                continue;
            values[0].push_back(q[i].minAngle);
            values[1].push_back(q[i].maxAngle);
            values[2].push_back(q[i].radiusRatioMin);
            values[3].push_back(q[i].shapeMin);
            values[4].push_back(q[i].areaVariation);
            values[5].push_back(q[i].valenceDeviation);
        }

        // Para ângulo mínimo, q e η o pior é o menor; para os outros, o maior
        const bool lowerIsWorse[6] = {true, false, true, true, false, false};
        for (int k = 0; k < 6; ++k)
        {
            if (values[k].empty())
            {
                m_summary[k] = {};
                continue;
            }
            double sum = 0.0;
            for (double v : values[k])
                sum += v;
            m_summary[k].mean = sum / values[k].size();
            m_summary[k].worst = lowerIsWorse[k] ? *std::min_element(values[k].begin(), values[k].end())
                                                 : *std::max_element(values[k].begin(), values[k].end());
        }
    }

    int m_model = 1;
    int m_level = 3;
    float m_anisotropy = 1.0f;
    float m_sizeRatio = 1.0f;
    float m_jitter = 0.0f;
    float m_flips = 0.0f;
    float m_noise = 0.0f;
    int m_seed = 1;
    int m_display = static_cast<int>(Display::MinAngle);
    bool m_showEdges = true;
    bool m_showPatches = true;

    PatchMesh m_mesh;
    int m_euler = 0;
    int m_needles = 0, m_caps = 0;
    Summary m_summary[6];

    DrawerVulkan m_faces;   ///< Triângulos coloridos (cena gravada).
    DrawerVulkan m_edges;   ///< Arestas da malha (cena gravada).
    DrawerVulkan m_patches; ///< Bordas dos patches (cena gravada).
    RebuildControl m_rebuild;
};

std::unique_ptr<App> makeDegradationApp()
{
    return std::make_unique<DegradationApp>();
}
