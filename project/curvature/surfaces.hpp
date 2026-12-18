#pragma once

/**
 * @file surfaces.hpp
 * @brief Superfícies analíticas com curvatura conhecida e geração de malhas sobre elas.
 *
 * Convenção de sinais: a normal aponta para fora (superfícies fechadas) ou para cima
 * (sela), e H > 0 quando a normal aponta para longe do centro de curvatura (esfera: H = 1/r).
 */

#include "mesh.hpp"

#include <cstdint>

namespace curvature
{
    using geometry::Mesh3d;
    using geometry::Vec3d;

    /** @brief Tipo de superfície analítica. */
    enum class SurfaceKind
    {
        Sphere,    ///< Curvatura constante K = 1/r², H = 1/r.
        Torus,     ///< K > 0 na parte externa, K < 0 na interna e K = 0 nos círculos de cima e de baixo.
        Saddle,    ///< Gráfico z = s(x² - y²), K < 0, com borda.
        Ellipsoid, ///< Curvatura variável e anisotrópica.
    };

    /** @brief Todas as superfícies, na ordem de SurfaceKind. */
    inline constexpr SurfaceKind AllSurfaces[] = {
        SurfaceKind::Sphere, SurfaceKind::Torus, SurfaceKind::Saddle, SurfaceKind::Ellipsoid};

    /** @brief Superfície analítica e seus parâmetros (só os do tipo escolhido são usados). */
    struct Surface
    {
        SurfaceKind kind = SurfaceKind::Sphere; ///< Tipo de superfície.

        double radius = 1.0;                   ///< Esfera: raio.
        double majorRadius = 1.0;              ///< Toro: raio do círculo central R.
        double minorRadius = 0.4;              ///< Toro: raio do tubo r.
        double saddleScale = 0.5;              ///< Sela: s em z = s(x² - y²), com x, y ∈ [-1, 1].
        Vec3d semiAxes = Vec3d{1.2, 1.0, 0.7}; ///< Elipsoide: semi-eixos (a, b, c).
    };

    /** @brief Nome da superfície (usado nos CSVs e na interface). */
    const char *surfaceName(SurfaceKind kind);

    /**
     * @brief Malha regular da superfície, com vértices exatamente sobre ela.
     *
     * Esfera e elipsoide: icosaedro subdividido @p level vezes. Toro e sela: grade
     * triangulada no espaço de parâmetros. Cada nível divide as arestas ao meio
     * (≈ 4 vezes mais vértices).
     */
    Mesh3d makeMesh(const Surface &surface, int level);

    /** @brief Leva um ponto próximo de volta para a superfície (não necessariamente o mais próximo). */
    Vec3d projectToSurface(const Surface &surface, const Vec3d &p);

    /** @brief Normal unitária em @p p, que deve estar sobre a superfície. */
    Vec3d surfaceNormal(const Surface &surface, const Vec3d &p);

    /** @brief Curvatura gaussiana analítica em @p p, que deve estar sobre a superfície. */
    double exactGaussianCurvature(const Surface &surface, const Vec3d &p);

    /** @brief Curvatura média analítica em @p p, que deve estar sobre a superfície. */
    double exactMeanCurvature(const Surface &surface, const Vec3d &p);

    /**
     * @brief Desloca cada vértice interior na direção tangente e o projeta de volta na superfície.
     *
     * O deslocamento tem direção uniforme no plano tangente e comprimento uniforme em
     * [0, amount·h], com h o comprimento médio das arestas. Os vértices continuam sobre a superfície.
     *
     * @param amount Deslocamento máximo, em frações de h.
     * @param seed Semente do gerador pseudoaleatório.
     */
    void jitterTangential(Mesh3d &mesh, const Surface &surface, double amount, std::uint32_t seed);

    /**
     * @brief Desloca cada vértice interior na direção normal, com distribuição normal de desvio amount·h.
     *
     * Os vértices saem da superfície (ruído geométrico).
     *
     * @param amount Desvio padrão, em frações do comprimento médio das arestas h.
     * @param seed Semente do gerador pseudoaleatório.
     */
    void addNormalNoise(Mesh3d &mesh, const Surface &surface, double amount, std::uint32_t seed);

} // namespace curvature
