#pragma once

// Etapa 2: malhas com degradação controlada sobre os patches paramétricos.
//
// A malha é gerada no domínio (s, t) ∈ [0, 1]² do modelo e levada para 3D por Φ.
// Cada fator muda um aspecto da malha, com os outros fixos, para que o erro
// possa ser atribuído a uma causa. Tudo é reprodutível (mesma semente, mesma malha).
//
//   fator               o que muda                          valor neutro
//   resolução           tamanho h (nível de refinamento)    -
//   anisotropia         agulhas (> 1) ou tampas (< 1)       1
//   variação de tamanho razão entre o maior e o menor h     1
//   jitter              posição dos vértices em (s, t)      0
//   flips de aresta     conectividade (valência, ângulos)   0
//   ruído normal        vértices saem da superfície         0
//
// Só o ruído tira os vértices da superfície: nos outros fatores eles são
// Φ(s, t) exatos, então o erro medido depois será do estimador.

#include "patches.hpp"

#include <cstdint>
#include <vector>

namespace curvature
{
    using geometry::Mesh3d;
    using geometry::Vec2d;

    struct Degradation
    {
        double anisotropy = 1.0; // espaçamento entre linhas / na linha, relativo ao equilátero
        double sizeRatio = 1.0;  // maior tamanho / menor tamanho (variação gradual em s)
        double jitter = 0.0;     // deslocamento máximo em (s, t), em frações do espaçamento
        double flips = 0.0;      // fração das arestas interiores invertidas
        double noise = 0.0;      // desvio padrão do ruído normal, em frações da aresta média
        std::uint32_t seed = 1;
    };

    struct PatchMesh
    {
        Mesh3d mesh;
        std::vector<Vec2d> st; // coordenadas (s, t) de cada vértice
        int flipped = 0;       // flips realizados de fato
    };

    // Malha do modelo com as degradações aplicadas, nesta ordem:
    //   1. rede triangular em (s, t) com a anisotropia pedida (nível -> número de vértices);
    //   2. variação de tamanho: s -> g(s);
    //   3. jitter dos vértices interiores em (s, t);
    //   4. Φ(s, t) leva os vértices para 3D;
    //   5. flips de aresta;
    //   6. ruído na direção normal.
    PatchMesh makeDegradedMesh(const PatchModel &model, int level, const Degradation &degradation);

    // Inverte a aresta comum a dois triângulos (troca a diagonal do quadrilátero)
    // em uma fração das arestas interiores, escolhidas ao acaso. Os vértices não
    // se movem: só a conectividade muda. Cada triângulo participa de no máximo um
    // flip, então a fração máxima fica perto de 1/3. Devolve o número de flips.
    int flipEdges(Mesh3d &mesh, double fraction, std::uint32_t seed);

} // namespace curvature
