// Programa único da dissertação. Os apps (curvatura, degradação, benchmark)
// são escolhidos no menu "Apps" da janela, como se fossem programas separados.
//
// Uso:
//   dissertacao                                     abre a janela
//   dissertacao --benchmark [pasta] [--vertices]    roda o benchmark sem janela
//
// Câmera (trackball), igual em todos os apps com cena 3D:
//   botão direito arrastando dentro do círculo: gira em torno do eixo perpendicular ao movimento;
//   fora do círculo: movimento circular gira em torno da frente da câmera;
//   roda do mouse: zoom.

#include "renderer_glfw_vulkan.hpp"

#include "app.hpp"

#include <imgui.h>

#include <algorithm>
#include <string>
#include <vector>

class Dissertacao : public RendererGlfwVulkan
{
protected:
    void onInit(int, int, const std::string &) override
    {
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        m_apps.push_back(makeCurvatureApp());
        m_apps.push_back(makeDegradationApp());
        m_apps.push_back(makeBenchmarkApp());

        // Cada app guarda a própria pose de câmera, começando pela inicial
        m_defaultRotation = camera().rotation();
        for (const auto &app : m_apps)
            m_poses.push_back(initialPose(*app));
        applyPose(m_poses[m_current]);
    }

    void onUpdate(float) override
    {
        const InputState &in = input();
        const bool overUI = ImGui::GetIO().WantCaptureMouse;

        const float x0 = static_cast<float>(m_lastMouseX), y0 = static_cast<float>(m_lastMouseY);
        const float x1 = static_cast<float>(in.m_mouseX), y1 = static_cast<float>(in.m_mouseY);
        m_lastMouseX = in.m_mouseX;
        m_lastMouseY = in.m_mouseY;

        m_rotating = in.rightMouse() && !overUI && app().hasScene();
        if (overUI || !app().hasScene())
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
        if (app().hasScene())
            app().render(drawer);
    }

    void onUI() override
    {
        menuBar();

        // Círculo do trackball enquanto gira
        if (m_rotating)
        {
            float cx, cy, radius;
            arcballCircle(cx, cy, radius);
            ImGui::GetBackgroundDrawList()->AddCircle({cx, cy}, radius, IM_COL32(255, 255, 255, 60), 96, 1.5f);
        }

        app().ui();
    }

private:
    struct Pose
    {
        geometry::Rot3f rotation;
        geometry::Vec3f target;
        float distance;
    };

    App &app() { return *m_apps[m_current]; }

    void menuBar()
    {
        if (!ImGui::BeginMainMenuBar())
            return;

        if (ImGui::BeginMenu("Apps"))
        {
            for (int i = 0; i < static_cast<int>(m_apps.size()); ++i)
                if (ImGui::MenuItem(m_apps[i]->name(), nullptr, i == m_current))
                    switchTo(i);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Camera"))
        {
            if (ImGui::MenuItem("Resetar camera", nullptr, false, app().hasScene()))
                applyPose(initialPose(app()));
            ImGui::Separator();
            ImGui::TextDisabled("Botao direito: girar (fora do circulo: rolar)");
            ImGui::TextDisabled("Roda: zoom");
            ImGui::EndMenu();
        }

        // Nome do app atual, à direita do menu
        ImGui::Separator();
        ImGui::TextDisabled("%s", app().name());
        ImGui::EndMainMenuBar();
    }

    void switchTo(int index)
    {
        if (index == m_current)
            return;
        m_poses[m_current] = currentPose(); // guarda a vista do app que sai
        m_current = index;
        applyPose(m_poses[m_current]);
    }

    Pose initialPose(const App &app)
    {
        const App::CameraPose p = app.initialCamera();
        camera().setRotation(m_defaultRotation);
        camera().orbit(0.0f, p.pitch);
        return {camera().rotation(), p.target, p.distance};
    }

    Pose currentPose() { return {camera().rotation(), camera().target(), camera().distance()}; }

    void applyPose(const Pose &pose)
    {
        camera().setRotation(pose.rotation);
        camera().setTarget(pose.target);
        camera().setDistance(pose.distance);
    }

    // Círculo do trackball: centro da janela, raio de 45% do menor lado
    static void arcballCircle(float &cx, float &cy, float &radius)
    {
        const ImVec2 size = ImGui::GetIO().DisplaySize; // mesmas coordenadas do mouse
        cx = 0.5f * size.x;
        cy = 0.5f * size.y;
        radius = 0.45f * std::min(size.x, size.y);
    }

    std::vector<std::unique_ptr<App>> m_apps;
    std::vector<Pose> m_poses;
    int m_current = 0;
    geometry::Rot3f m_defaultRotation;

    double m_lastMouseX = 0.0;
    double m_lastMouseY = 0.0;
    bool m_rotating = false;
};

int main(int argc, char **argv)
{
    const std::vector<std::string> args(argv + 1, argv + argc);

    if (!args.empty() && args[0] == "--benchmark")
    {
        std::filesystem::path outDir = "results";
        bool writeVertices = false;
        for (std::size_t i = 1; i < args.size(); ++i)
        {
            if (args[i] == "--vertices")
                writeVertices = true;
            else
                outDir = args[i];
        }
        return runBenchmarkCommandLine(outDir, writeVertices);
    }

    Dissertacao window;
    window.run(1280, 800, "Dissertacao - Curvatura Discreta");
    return 0;
}
