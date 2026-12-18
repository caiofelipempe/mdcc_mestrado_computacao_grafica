#pragma once

/**
 * @file degradations.hpp
 * @brief Malhas com degradação controlada sobre patches paramétricos.
 *
 * A malha é gerada no domínio (s, t) ∈ [0, 1]² do modelo e levada para 3D por Φ.
 * Cada fator altera um aspecto da malha e é neutro no valor indicado:
 *
 * | Fator               | Efeito                                  | Neutro |
 * |---------------------|-----------------------------------------|--------|
 * | Anisotropia         | agulhas (> 1) ou tampas (< 1)           | 1      |
 * | Variação de tamanho | razão entre a maior e a menor área      | 1      |
 * | Jitter              | posição dos vértices em (s, t)          | 0      |
 * | Flips de aresta     | conectividade (valência e ângulos)      | 0      |
 * | Ruído normal        | vértices fora da superfície             | 0      |
 *
 * Exceto com ruído, os vértices são Φ(s, t) exatos. A geração é determinística
 * para uma mesma semente.
 */

#include "patches.hpp"

#include <cstdint>
#include <vector>

namespace curvature
{
    using geometry::Mesh3d;
    using geometry::Vec2d;

    /** @brief Intensidade de cada fator de degradação. */
    struct Degradation
    {
        double anisotropy = 1.0; ///< Passo entre linhas / passo na linha, relativo à rede equilátera.
        double sizeRatio = 1.0;  ///< Razão entre a maior e a menor área de triângulo.
        double jitter = 0.0;     ///< Deslocamento máximo em (s, t), em frações do passo da rede.
        double flips = 0.0;      ///< Fração das arestas interiores invertidas.
        double noise = 0.0;      ///< Desvio padrão do ruído normal, em frações da aresta média.
        std::uint32_t seed = 1;  ///< Semente dos fatores aleatórios.
    };

    /** @brief Malha gerada sobre um PatchModel. */
    struct PatchMesh
    {
        Mesh3d mesh;           ///< Malha em 3D.
        std::vector<Vec2d> st; ///< Coordenadas (s, t) de cada vértice.
        int flipped = 0;       ///< Número de flips efetivamente realizados.
    };

    /**
     * @brief Gera a malha do modelo com as degradações aplicadas.
     *
     * Ordem: (1) rede triangular em (s, t) com a anisotropia pedida; (2) variação de
     * tamanho por reparametrização de s e t; (3) jitter dos vértices interiores em (s, t);
     * (4) Φ(s, t) leva os vértices para 3D; (5) flips de aresta; (6) ruído normal.
     *
     * @param level Resolução: a rede tem ≈ (4·2^level + 1)² vértices.
     */
    PatchMesh makeDegradedMesh(const PatchModel &model, int level, const Degradation &degradation);

    /**
     * @brief Inverte a diagonal comum a dois triângulos em uma fração das arestas interiores.
     *
     * As arestas são escolhidas ao acaso. O flip é recusado se criar aresta duplicada
     * ou se o quadrilátero não for convexo (triângulo invertido). Cada triângulo
     * participa de no máximo um flip, o que limita a fração efetiva a cerca de 1/3.
     * As posições dos vértices não mudam.
     *
     * @return Número de flips realizados.
     */
    int flipEdges(Mesh3d &mesh, double fraction, std::uint32_t seed);

} // namespace curvature
