// Visualizador das malhas degradadas (etapa 2) sobre os patches paramétricos
// de Sombra (2016): mostra cada fator de degradação e os indicadores de
// qualidade (etapa 4) como mapa de cores. Ainda não estima curvatura.
//
// Câmera (trackball): botão direito arrasta para girar, roda do mouse para aproximar.

#include "renderer_glfw_vulkan.hpp"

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
    // Indicadores por triângulo são pintados triângulo a triângulo; os demais, por vértice
    enum class Display
    {
        MinAngle,      // triângulo
        MaxAngle,      // triângulo
        RadiusRatio,   // triângulo
        Shape,         // triângulo
        Area,          // triângulo (área relativa à maior)
        AreaVariation, // vértice
        Valence,       // vértice
        DillK,         // vértice
        DillH,         // vértice
        Plain,
    };

    const char *DisplayNames[] = {
        "Angulo minimo (triangulo)",  "Angulo maximo (triangulo)", "Razao de raios q (triangulo)",
        "Forma eta (triangulo)",      "Area relativa (triangulo)", "Variacao de area (vertice)",
        "|valencia - 6| (vertice)",
        "K exata (Dill)",             "H exata (Dill)",            "Cor unica"};

    // Qualidade: 0 = ruim (escuro) -> 1 = ideal (claro)
    Color qualityColor(double t)
    {
        const float x = static_cast<float>(std::clamp(t, 0.0, 1.0));
        return {0.15f + 0.85f * x, 0.10f + 0.80f * x, 0.40f - 0.25f * x, 1.0f};
    }

    // Valores com sinal: azul (negativo) -> branco (zero) -> vermelho (positivo)
    Color divergingColor(double value, double range)
    {
        const float t = static_cast<float>(std::clamp(value / range, -1.0, 1.0));
        if (t < 0.0f)
            return {1.0f + t, 1.0f + 0.6f * t, 1.0f, 1.0f};
        return {1.0f, 1.0f - 0.6f * t, 1.0f - t, 1.0f};
    }

    Vec3f toFloat(const Vec3d &p)
    {
        return Vec3f{static_cast<float>(p[0]), static_cast<float>(p[1]), static_cast<float>(p[2])};
    }

    struct Summary
    {
        double mean = 0.0, worst = 0.0;
    };

} // namespace

class DegradationViewer : public RendererGlfwVulkan
{
protected:
    void onInit(int, int, const std::string &) override
    {
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        // Vista oblíqua de cima, olhando para o centro do modelo
        camera().setTarget(Vec3f{0.5f, 0.5f, 0.1f});
        camera().setDistance(2.2f);
        camera().orbit(0.0f, -60.0f);

        m_initialRotation = camera().rotation();
        m_initialTarget = camera().target();
        m_initialDistance = camera().distance();
        rebuild();
    }

    void onUpdate(float) override
    {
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
        if (m_showPatches)
            drawer.rastLines(m_patchPoints.data(), m_patchPoints.size() / 2, Color{1.0f, 0.45f, 0.0f, 1.0f}, 2.0f);
    }

    void onUI() override
    {
        if (m_rotating)
        {
            float cx, cy, radius;
            arcballCircle(cx, cy, radius);
            ImGui::GetBackgroundDrawList()->AddCircle({cx, cy}, radius, IM_COL32(255, 255, 255, 60), 96, 1.5f);
        }

        ImGui::SetNextWindowPos({10, 10}, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize({400, 0}, ImGuiCond_FirstUseEver);
        ImGui::Begin("Degradacao controlada");

        bool changed = false;

        ImGui::SeparatorText("Modelo (patches de Sombra)");
        const char *models[] = {"Patch didatico (Bezier)", "Terreno (8x8 patches de Hermite)",
                                "Paraboloide (Bezier)"};
        changed |= ImGui::Combo("Modelo", &m_model, models, IM_ARRAYSIZE(models));
        changed |= ImGui::SliderInt("Nivel", &m_level, 0, 6);

        ImGui::SeparatorText("Degradacao (cada fator sozinho)");
        changed |= ImGui::SliderFloat("Anisotropia", &m_anisotropy, 0.2f, 5.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("> 1: agulhas   < 1: tampas   1: regular");
        changed |= ImGui::SliderFloat("Variacao de tamanho", &m_sizeRatio, 1.0f, 16.0f, "%.1f x",
                                      ImGuiSliderFlags_Logarithmic);
        changed |= ImGui::SliderFloat("Jitter", &m_jitter, 0.0f, 0.45f, "%.2f passo");
        changed |= ImGui::SliderFloat("Flips", &m_flips, 0.0f, 0.33f, "%.2f das arestas");
        changed |= ImGui::SliderFloat("Ruido normal", &m_noise, 0.0f, 0.2f, "%.3f h");
        changed |= ImGui::InputInt("Semente", &m_seed);
        if (ImGui::Button("Voltar a malha regular"))
        {
            m_anisotropy = m_sizeRatio = 1.0f;
            m_jitter = m_flips = m_noise = 0.0f;
            changed = true;
        }

        ImGui::SeparatorText("Exibicao");
        changed |= ImGui::Combo("Cor", &m_display, DisplayNames, IM_ARRAYSIZE(DisplayNames));
        ImGui::Checkbox("Arestas", &m_showEdges);
        ImGui::SameLine();
        ImGui::Checkbox("Bordas dos patches", &m_showPatches);
        if (m_display == static_cast<int>(Display::Area))
            ImGui::TextDisabled("Claro = maior triangulo, escuro = menor");
        else if (m_display <= static_cast<int>(Display::Valence))
            ImGui::TextDisabled("Escuro = ruim, claro = ideal");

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

        ImGui::SeparatorText("Camera");
        if (ImGui::Button("Resetar camera"))
            resetCamera();
        ImGui::TextDisabled("Botao direito: girar (fora do circulo: rolar)   Roda: zoom");
        ImGui::End();
    }

private:
    static void arcballCircle(float &cx, float &cy, float &radius)
    {
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        cx = 0.5f * size.x;
        cy = 0.5f * size.y;
        radius = 0.45f * std::min(size.x, size.y);
    }

    void resetCamera()
    {
        camera().setRotation(m_initialRotation);
        camera().setTarget(m_initialTarget);
        camera().setDistance(m_initialDistance);
    }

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

    // Refaz a malha, os indicadores e as cores a partir dos parâmetros da interface
    void rebuild()
    {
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

        m_trianglePoints.clear();
        m_triangleColors.clear();
        for (std::size_t f = 0; f < mesh.faceCount(); ++f)
            for (std::size_t v : mesh.faces()[f].indices)
            {
                m_trianglePoints.push_back(toFloat(V[v]));
                if (display == Display::Plain)
                    m_triangleColors.push_back({0.75f, 0.75f, 0.8f, 1.0f});
                else if (perFace)
                    m_triangleColors.push_back(qualityColor(faceValue[f]));
                else if (signedValue)
                    m_triangleColors.push_back(divergingColor(vertexValue[v], range));
                else
                    m_triangleColors.push_back(qualityColor(vertexValue[v]));
            }

        m_edgePoints.clear();
        for (const auto &e : mesh.edges())
        {
            m_edgePoints.push_back(toFloat(V[e.v1]));
            m_edgePoints.push_back(toFloat(V[e.v2]));
        }

        // Curvas de borda de cada patch: s = i / nu e t = j / nv
        m_patchPoints.clear();
        const int samples = 64;
        auto addCurve = [&](auto point)
        {
            for (int k = 0; k < samples; ++k)
            {
                m_patchPoints.push_back(toFloat(point(double(k) / samples)));
                m_patchPoints.push_back(toFloat(point(double(k + 1) / samples)));
            }
        };
        for (int i = 0; i <= model.nu; ++i)
            addCurve([&](double t) { return evaluate(model, double(i) / model.nu, t).p; });
        for (int j = 0; j <= model.nv; ++j)
            addCurve([&](double s) { return evaluate(model, s, double(j) / model.nv).p; });
    }

    // Média e pior valor de cada indicador nos vértices interiores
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

    // Parâmetros da interface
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

    // Dados calculados
    PatchMesh m_mesh;
    int m_euler = 0;
    int m_needles = 0, m_caps = 0;
    Summary m_summary[6];
    std::vector<Vec3f> m_trianglePoints;
    std::vector<Color> m_triangleColors;
    std::vector<Vec3f> m_edgePoints;
    std::vector<Vec3f> m_patchPoints;

    double m_lastMouseX = 0.0;
    double m_lastMouseY = 0.0;
    bool m_rotating = false;

    geometry::Rot3f m_initialRotation;
    Vec3f m_initialTarget;
    float m_initialDistance = 2.2f;
};

int main()
{
    DegradationViewer viewer;
    viewer.run(1280, 800, "Dissertacao - Degradacao controlada");
}
