#pragma once

/**
 * @file app.hpp
 * @brief Interface dos apps selecionáveis na janela principal e utilidades comuns.
 *
 * A janela (main.cpp) controla câmera, mouse e menu; cada App fornece apenas
 * o painel ImGui e a cena 3D.
 */

#include "drawer_vulkan.hpp"

#include "algebric_vector.hpp"

#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <memory>

/** @brief App selecionável no menu "Apps" da janela principal. */
class App
{
public:
    virtual ~App() = default;

    /** @brief Nome exibido no menu. */
    virtual const char *name() const = 0;

    /** @brief Pose de câmera: alvo, distância e inclinação em graus a partir da rotação padrão. */
    struct CameraPose
    {
        geometry::Vec3f target{0.0f, 0.0f, 0.0f}; ///< Ponto observado.
        float distance = 4.0f;                    ///< Distância entre a câmera e o alvo.
        float pitch = 0.0f;                       ///< Inclinação em graus.
    };

    /** @brief Pose inicial da câmera, usada ao abrir o app e ao resetar a câmera. */
    virtual CameraPose initialCamera() const { return {}; }

    /** @brief false para apps sem cena 3D; nesse caso o mouse não controla a câmera. */
    virtual bool hasScene() const { return true; }

    /** @brief Desenha o painel ImGui; chamado a cada quadro. */
    virtual void ui() = 0;

    /** @brief Registra a cena 3D no drawer do quadro; chamado a cada quadro. */
    virtual void render(DrawerVulkan &) {}
};

/** @brief Cria o app de visualização da curvatura estimada, exata e do erro. */
std::unique_ptr<App> makeCurvatureApp();

/** @brief Cria o app de visualização das malhas degradadas sobre os patches paramétricos. */
std::unique_ptr<App> makeDegradationApp();

/** @brief Cria o app que executa o benchmark dos estimadores numa thread e mostra os resultados. */
std::unique_ptr<App> makeBenchmarkApp();

/**
 * @brief Executa o benchmark sem janela, mostrando o progresso no terminal.
 * @param outDir Pasta de saída dos CSVs.
 * @param writeVertices Também grava vertices.csv (um registro por vértice).
 * @return Código de saída do processo.
 */
int runBenchmarkCommandLine(const std::filesystem::path &outDir, bool writeVertices);

/**
 * @brief Mapa de cores divergente: azul (-range) -> branco (0) -> vermelho (+range).
 *
 * Valores fora de [-range, range] são saturados.
 */
inline Color divergingColor(double value, double range)
{
    const float t = static_cast<float>(std::clamp(value / range, -1.0, 1.0));
    if (t < 0.0f)
        return {1.0f + t, 1.0f + 0.6f * t, 1.0f, 1.0f};
    return {1.0f, 1.0f - 0.6f * t, 1.0f - t, 1.0f};
}

/** @brief Mapa de cores sequencial em [0, 1]: roxo escuro (0) -> amarelo claro (1). */
inline Color sequentialColor(double t)
{
    const float x = static_cast<float>(std::clamp(t, 0.0, 1.0));
    return {0.15f + 0.85f * x, 0.12f + 0.78f * x, 0.42f - 0.30f * x, 1.0f};
}

/** @brief Converte um ponto de double para float (formato dos vértices enviados à GPU). */
inline geometry::Vec3f toFloat(const geometry::Vec3d &p)
{
    return geometry::Vec3f{static_cast<float>(p[0]), static_cast<float>(p[1]), static_cast<float>(p[2])};
}

/**
 * @brief Decide quando um controle ImGui deve disparar a reconstrução da malha.
 *
 * Mede a duração da última reconstrução. Se ela passou de SlowMs, a reconstrução
 * só é disparada quando o controle é solto; caso contrário, a cada edição.
 *
 * @code
 * changed |= rebuild.apply(ImGui::SliderInt("Nivel", &level, 0, 6));
 * if (changed) { rebuild.start(); refazMalha(); rebuild.stop(); }
 * @endcode
 */
class RebuildControl
{
public:
    static constexpr double SlowMs = 30.0; ///< Limite, em ms, acima do qual a reconstrução é considerada lenta.

    /**
     * @brief Filtra o retorno do último controle ImGui.
     * @param edited Valor devolvido pelo controle (true se o valor mudou neste quadro).
     * @return true se a malha deve ser reconstruída agora.
     */
    bool apply(bool edited) const
    {
        if (!slow())
            return edited;
        return (edited && !ImGui::IsItemActive()) || ImGui::IsItemDeactivatedAfterEdit();
    }

    /** @brief true se a última reconstrução levou mais que SlowMs. */
    bool slow() const { return m_lastMs > SlowMs; }

    /** @brief Duração da última reconstrução, em ms. */
    double lastMs() const { return m_lastMs; }

    /** @brief Marca o início de uma reconstrução. */
    void start() { m_start = std::chrono::steady_clock::now(); }
    /** @brief Marca o fim de uma reconstrução e guarda sua duração. */
    void stop() { m_lastMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_start).count(); }

private:
    std::chrono::steady_clock::time_point m_start;
    double m_lastMs = 0.0;
};
