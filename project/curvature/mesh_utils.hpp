#pragma once

/**
 * @file mesh_utils.hpp
 * @brief Grandezas geométricas elementares de malhas triangulares.
 *
 * Todas as funções percorrem a lista de faces; não dependem de estrutura de adjacência.
 */

#include "mesh.hpp"

#include <array>
#include <vector>

namespace curvature
{
    using geometry::Mesh3d;
    using geometry::Vec3d;

    /** @brief Ângulo interno, em radianos, no vértice @p at do triângulo (at, b, c). */
    double cornerAngle(const Vec3d &at, const Vec3d &b, const Vec3d &c);

    /** @brief Cotangente do ângulo interno no vértice @p at do triângulo (at, b, c). */
    double cornerCotangent(const Vec3d &at, const Vec3d &b, const Vec3d &c);

    /** @brief Área do triângulo (a, b, c). */
    double triangleArea(const Vec3d &a, const Vec3d &b, const Vec3d &c);

    /**
     * @brief Marca os vértices de borda.
     * @return true para vértices incidentes a alguma aresta usada por uma única face.
     */
    std::vector<bool> boundaryVertices(const Mesh3d &mesh);

    /** @brief Comprimento médio das arestas (tamanho característico h da malha). */
    double meanEdgeLength(const Mesh3d &mesh);

    /** @brief Normal unitária por vértice: soma das normais das faces incidentes ponderada pela área. */
    std::vector<Vec3d> vertexNormals(const Mesh3d &mesh);

    /**
     * @brief Área de Voronoi mista de cada vértice (Meyer et al. 2003, seção 3.3).
     *
     * Em triângulos não obtusos usa a região de Voronoi; em obtusos, metade da área
     * para o vértice do ângulo obtuso e um quarto para os outros. A soma sobre os
     * vértices é igual à área total da malha.
     */
    std::vector<double> mixedVoronoiAreas(const Mesh3d &mesh);

    /**
     * @brief Parcela da área de Voronoi mista de cada canto de cada face.
     *
     * cornerAreas[f][k] é a área que a face f atribui ao vértice f.indices[k];
     * mixedVoronoiAreas() é a soma dessas parcelas por vértice.
     */
    std::vector<std::array<double, 3>> mixedVoronoiCornerAreas(const Mesh3d &mesh);

    /** @brief Vizinhos de cada vértice (ligados por uma aresta), em ordem crescente e sem repetição. */
    std::vector<std::vector<std::size_t>> vertexNeighbors(const Mesh3d &mesh);

    /** @brief Característica de Euler χ = V - E + F (esfera 2, toro 0, disco 1). */
    int eulerCharacteristic(const Mesh3d &mesh);

} // namespace curvature
