#pragma once

// Etapa 4: indicadores de qualidade local da malha, por vértice (hipótese H1).
//
// Assim como os estimadores, só olham para a malha (nunca para a superfície
// exata): servem para testar H1 e como entrada da estratégia adaptativa.
//
//   indicador              definição                         ideal   agregação no 1-anel
//   ângulo mínimo          θ_min de cada triângulo           60°     pior triângulo
//   ângulo máximo          θ_max (tampas, obtusos)           60°     pior triângulo
//   razão de raios         q = 2 r_inscrito / r_circunscrito 1       mínimo e média
//   forma                  η = 4√3 A / Σ ℓ²                  1       mínimo e média
//   variação de tamanho    A_max / A_min das faces vizinhas  1       valor do 1-anel
//   valência               |grau(v) - 6|                     0       valor do vértice
//   estabilidade           variação de K̂ ao perturbar        ≈ 0     por estimador
//
// q e η valem 1 no triângulo equilátero e 0 no degenerado. q pune mais as tampas;
// η trata agulhas e tampas de forma parecida.

#include "mesh.hpp"

#include <cstdint>
#include <vector>

namespace curvature
{
    using geometry::Mesh3d;
    using geometry::Vec3d;

    struct VertexQuality
    {
        double minAngle = 0.0;        // graus
        double maxAngle = 0.0;        // graus
        double radiusRatioMin = 0.0;  // q
        double radiusRatioMean = 0.0; // q
        double shapeMin = 0.0;        // η
        double shapeMean = 0.0;       // η
        double areaVariation = 0.0;   // A_max / A_min
        int valence = 0;              // número de vértices vizinhos
        int valenceDeviation = 0;     // |valência - 6|
    };

    // Indicadores de um triângulo
    double radiusRatio(const Vec3d &a, const Vec3d &b, const Vec3d &c);
    double shapeQuality(const Vec3d &a, const Vec3d &b, const Vec3d &c);

    std::vector<VertexQuality> vertexQuality(const Mesh3d &mesh);

    // Estabilidade da vizinhança: |K̂(v) na malha perturbada - K̂(v) na original|,
    // movendo todos os vértices numa direção aleatória por `epsilon * h`
    // (h = aresta média). Mede quanto o estimador amplifica pequenos erros de posição.
    std::vector<double> neighborhoodStability(const Mesh3d &mesh,
                                              std::vector<double> (*estimator)(const Mesh3d &),
                                              std::uint32_t seed = 1, double epsilon = 1e-3);

} // namespace curvature
