#pragma once

// Grandezas básicas da malha usadas por estimadores, indicadores e métricas.
// Tudo é calculado percorrendo as faces: não precisa de half-edge.

#include "mesh.hpp"

#include <vector>

namespace curvature
{
    using geometry::Mesh3d;
    using geometry::Vec3d;

    // Ângulo (em radianos) no vértice `at` do triângulo (at, b, c)
    double cornerAngle(const Vec3d &at, const Vec3d &b, const Vec3d &c);

    // Cotangente do ângulo no vértice `at` do triângulo (at, b, c)
    double cornerCotangent(const Vec3d &at, const Vec3d &b, const Vec3d &c);

    double triangleArea(const Vec3d &a, const Vec3d &b, const Vec3d &c);

    // true para vértices na borda (alguma aresta usada por uma única face)
    std::vector<bool> boundaryVertices(const Mesh3d &mesh);

    // Média do comprimento das arestas: o "h" dos gráficos de convergência
    double meanEdgeLength(const Mesh3d &mesh);

    // Normal por vértice: soma das normais das faces vizinhas ponderada pela área
    std::vector<Vec3d> vertexNormals(const Mesh3d &mesh);

    // Área de Voronoi mista de cada vértice (Meyer et al. 2003, seção 3.3).
    // Somadas, dão exatamente a área total da malha.
    std::vector<double> mixedVoronoiAreas(const Mesh3d &mesh);

    // V - E + F (2 para esfera, 0 para toro, 1 para disco)
    int eulerCharacteristic(const Mesh3d &mesh);

} // namespace curvature
