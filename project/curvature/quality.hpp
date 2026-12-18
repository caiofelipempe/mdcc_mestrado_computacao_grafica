#pragma once

/**
 * @file quality.hpp
 * @brief Indicadores de qualidade local da malha, por vértice.
 *
 * Os indicadores dependem apenas da malha. Cada indicador de triângulo é agregado
 * sobre o 1-anel do vértice:
 *
 * | Indicador           | Definição                            | Ideal | Agregação       |
 * |---------------------|--------------------------------------|-------|-----------------|
 * | Ângulo mínimo       | θ_min de cada triângulo              | 60°   | pior triângulo  |
 * | Ângulo máximo       | θ_max de cada triângulo              | 60°   | pior triângulo  |
 * | Razão de raios      | q = 2 r_inscrito / r_circunscrito    | 1     | mínimo e média  |
 * | Forma               | η = 4√3 A / Σ ℓ²                     | 1     | mínimo e média  |
 * | Variação de tamanho | A_max / A_min das faces incidentes   | 1     | valor do 1-anel |
 * | Valência            | \|grau(v) - 6\|                      | 0     | valor do vértice|
 *
 * q e η valem 1 no triângulo equilátero e 0 no degenerado. q penaliza mais os
 * triângulos com ângulo próximo de 180° (tampas) do que η.
 */

#include "mesh.hpp"

#include <cstdint>
#include <vector>

namespace curvature
{
    using geometry::Mesh3d;
    using geometry::Vec3d;

    /** @brief Indicadores de qualidade do 1-anel de um vértice. */
    struct VertexQuality
    {
        double minAngle = 0.0;        ///< Menor ângulo dos triângulos incidentes (graus).
        double maxAngle = 0.0;        ///< Maior ângulo dos triângulos incidentes (graus).
        double radiusRatioMin = 0.0;  ///< Menor razão de raios q dos triângulos incidentes.
        double radiusRatioMean = 0.0; ///< Razão de raios q média dos triângulos incidentes.
        double shapeMin = 0.0;        ///< Menor forma η dos triângulos incidentes.
        double shapeMean = 0.0;       ///< Forma η média dos triângulos incidentes.
        double areaVariation = 0.0;   ///< A_max / A_min das faces incidentes (infinito se houver área nula).
        int valence = 0;              ///< Número de vértices vizinhos.
        int valenceDeviation = 0;     ///< |valência - 6|.
    };

    /**
     * @brief Razão de raios q = 2 r_inscrito / r_circunscrito = 8A² / (s ℓ1 ℓ2 ℓ3).
     * @return 1 no triângulo equilátero, 0 no degenerado.
     */
    double radiusRatio(const Vec3d &a, const Vec3d &b, const Vec3d &c);

    /**
     * @brief Forma η = 4√3 A / (ℓ1² + ℓ2² + ℓ3²).
     * @return 1 no triângulo equilátero, 0 no degenerado.
     */
    double shapeQuality(const Vec3d &a, const Vec3d &b, const Vec3d &c);

    /** @brief Indicadores de qualidade de todos os vértices. */
    std::vector<VertexQuality> vertexQuality(const Mesh3d &mesh);

    /**
     * @brief Estabilidade da vizinhança de um estimador.
     *
     * Desloca todos os vértices numa direção aleatória uniforme por epsilon·h
     * (h = comprimento médio das arestas) e devolve |K̂(v) perturbado - K̂(v) original|:
     * mede quanto o estimador amplifica pequenos erros de posição.
     *
     * @param estimator Estimador avaliado.
     * @param seed Semente das direções aleatórias.
     * @param epsilon Deslocamento, em frações de h.
     */
    std::vector<double> neighborhoodStability(const Mesh3d &mesh,
                                              std::vector<double> (*estimator)(const Mesh3d &),
                                              std::uint32_t seed = 1, double epsilon = 1e-3);

} // namespace curvature
