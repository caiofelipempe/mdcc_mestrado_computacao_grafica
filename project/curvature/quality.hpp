#pragma once

// Indicadores de qualidade local da malha, por vértice (hipótese H1).
// Assim como os estimadores, só olham para a malha.

#include "mesh.hpp"

#include <vector>

namespace curvature
{
    using geometry::Mesh3d;

    struct VertexQuality
    {
        double minAngle = 0.0;      // menor ângulo (graus) entre os triângulos vizinhos
        double maxAngle = 0.0;      // maior ângulo (graus): > 90 indica triângulo obtuso
        double sizeVariation = 0.0; // maior aresta vizinha / menor aresta vizinha (1 = uniforme)
        int valence = 0;            // número de triângulos vizinhos
    };

    std::vector<VertexQuality> vertexQuality(const Mesh3d &mesh);

} // namespace curvature
