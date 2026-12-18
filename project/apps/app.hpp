#pragma once

// Cada "app" da dissertação (curvatura, degradação, benchmark) é uma classe App.
// O main.cpp abre uma janela só e deixa escolher o app no menu "Apps": câmera,
// mouse e menu ficam no main; cada app só desenha seu painel e sua cena.
//
// Para criar um app novo: escreva uma classe derivada de App num .cpp desta pasta,
// declare a função make...App() abaixo e acrescente-a na lista do main.cpp.

#include "drawer_vulkan.hpp"

#include "algebric_vector.hpp"

#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <memory>

class App
{
public:
    virtual ~App() = default;

    virtual const char *name() const = 0;

    // Pose inicial da câmera: alvo, distância e inclinação (graus) a partir da vista padrão
    struct CameraPose
    {
        geometry::Vec3f target{0.0f, 0.0f, 0.0f};
        float distance = 4.0f;
        float pitch = 0.0f;
    };
    virtual CameraPose initialCamera() const { return {}; }

    // false para apps sem cena 3D (o mouse não gira a câmera)
    virtual bool hasScene() const { return true; }

    // Painel ImGui do app (chamado todo quadro)
    virtual void ui() = 0;

    // Cena 3D do app (chamado todo quadro)
    virtual void render(DrawerVulkan &) {}
};

std::unique_ptr<App> makeCurvatureApp();
std::unique_ptr<App> makeDegradationApp();
std::unique_ptr<App> makeBenchmarkApp();

// Roda o benchmark sem janela (dissertacao --benchmark). Devolve o código de saída.
int runBenchmarkCommandLine(const std::filesystem::path &outDir, bool writeVertices);

// ── Utilidades comuns dos apps ──────────────────────────────────────────────

// Valores com sinal: azul (negativo) -> branco (zero) -> vermelho (positivo)
inline Color divergingColor(double value, double range)
{
    const float t = static_cast<float>(std::clamp(value / range, -1.0, 1.0));
    if (t < 0.0f)
        return {1.0f + t, 1.0f + 0.6f * t, 1.0f, 1.0f};
    return {1.0f, 1.0f - 0.6f * t, 1.0f - t, 1.0f};
}

// Valores de 0 a 1: escuro (0) -> claro (1)
inline Color sequentialColor(double t)
{
    const float x = static_cast<float>(std::clamp(t, 0.0, 1.0));
    return {0.15f + 0.85f * x, 0.12f + 0.78f * x, 0.42f - 0.30f * x, 1.0f};
}

inline geometry::Vec3f toFloat(const geometry::Vec3d &p)
{
    return geometry::Vec3f{static_cast<float>(p[0]), static_cast<float>(p[1]), static_cast<float>(p[2])};
}

// ── Reconstrução da malha pelos controles da interface ─────────────────────
//
// Uso, logo depois de cada controle que muda a malha:
//     changed |= rebuild.apply(ImGui::SliderInt("Nivel", &level, 0, 6));
//     ...
//     if (changed) { rebuild.start(); refazMalha(); rebuild.stop(); }
// Malha leve: aplica enquanto arrasta. Malha pesada (última reconstrução
// acima de SlowMs): só aplica quando o controle é solto, para a interface
// não travar a cada movimento do mouse.
class RebuildControl
{
public:
    static constexpr double SlowMs = 30.0;

    bool apply(bool edited) const
    {
        if (!slow())
            return edited;
        return (edited && !ImGui::IsItemActive()) || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool slow() const { return m_lastMs > SlowMs; }
    double lastMs() const { return m_lastMs; }

    void start() { m_start = std::chrono::steady_clock::now(); }
    void stop() { m_lastMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_start).count(); }

private:
    std::chrono::steady_clock::time_point m_start;
    double m_lastMs = 0.0;
};
