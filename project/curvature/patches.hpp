#pragma once

/**
 * @file patches.hpp
 * @brief Patches paramétricos bicúbicos (Bézier e Hermite) e curvatura analítica de Dill.
 *
 * Patches de Coons bicúbicos com domínio [0, 1]², como no gerador de malhas de
 * Sombra (2016) e Siqueira et al. (2014). Bézier e Hermite diferem apenas na base:
 *
 *     Φ(u, v) = Σ_i Σ_j b_i(u) b_j(v) G_ij,   i, j = 0..3
 *
 * - Bézier: b = polinômios de Bernstein cúbicos; G = 16 pontos de controle.
 * - Hermite: b = (H0, H1, H2, H3); G contém os pontos, as tangentes e as torções dos cantos:
 *
 *       G = [ P00  P01  Pv00  Pv01  ]
 *           [ P10  P11  Pv10  Pv11  ]
 *           [ Pu00 Pu01 Puv00 Puv01 ]
 *           [ Pu10 Pu11 Puv10 Puv11 ]
 *
 * Um modelo é uma grade de nu x nv patches com coordenadas globais (s, t) ∈ [0, 1]²;
 * cada patch ocupa uma célula da grade.
 */

#include "mesh.hpp"

#include <array>
#include <string>
#include <vector>

namespace curvature
{
    using geometry::Vec3d;

    /** @brief Base polinomial do patch. */
    enum class PatchBasis
    {
        Bezier,  ///< Bernstein cúbica.
        Hermite, ///< Hermite cúbica.
    };

    /** @brief Patch bicúbico. */
    struct Patch
    {
        PatchBasis basis = PatchBasis::Bezier;   ///< Base usada em u e em v.
        std::array<std::array<Vec3d, 4>, 4> G{}; ///< Coeficientes G[i][j]: i acompanha u, j acompanha v.
    };

    /** @brief Grade de nu x nv patches com coordenadas globais (s, t) ∈ [0, 1]². */
    struct PatchModel
    {
        std::string name;           ///< Nome exibido.
        int nu = 1, nv = 1;         ///< Número de patches em s e em t.
        std::vector<Patch> patches; ///< Patch (i, j) em patches[i + j·nu].
    };

    /** @brief Ponto da superfície e derivadas parciais até segunda ordem em relação a (s, t). */
    struct SurfacePoint
    {
        Vec3d p, ps, pt, pss, pst, ptt; ///< Φ, Φs, Φt, Φss, Φst e Φtt.
    };

    /**
     * @brief Avalia o modelo em (s, t) ∈ [0, 1]².
     *
     * Localiza o patch que contém o ponto, avalia nas coordenadas locais (u, v)
     * e converte as derivadas para (s, t) pela regra da cadeia (u = s·nu, v = t·nv).
     */
    SurfacePoint evaluate(const PatchModel &model, double s, double t);

    /**
     * @brief Curvatura gaussiana analítica (Dill 1981).
     *
     * Com m = Φs × Φt, A = m·Φss, B = m·Φst e C = m·Φtt: K = (AC - B²) / |m|⁴.
     */
    double dillGaussianCurvature(const SurfacePoint &x);

    /**
     * @brief Curvatura média analítica (Dill 1981).
     *
     * H = (A|Φt|² - 2B Φs·Φt + C|Φs|²) / (2|m|³), com A, B, C e m como em
     * dillGaussianCurvature(). Positiva quando a superfície curva para o lado de m.
     *
     * @note A eq. 3.9 de Sombra (2016) traz |m|² no denominador; com A, B e C
     *       calculados com m não normalizado, o denominador dimensionalmente correto é |m|³.
     */
    double dillMeanCurvature(const SurfacePoint &x);

    /**
     * @brief Patch de Bézier único sobre [0, 1]² com um morro e um vale (K positiva e negativa).
     *
     * Equivalente ao patch didático Pk de Sombra (2016, figura 3.2).
     */
    PatchModel makeTeachingPatch();

    /**
     * @brief Terreno: grade n x n de patches de Hermite interpolando um vulcão sintético.
     *
     * Altura h(x, y) = soma de gaussianas (cone, cratera e dois morros). Os cantos de
     * cada patch recebem o ponto, as tangentes e a torção exatos de (x, y, h(x, y)),
     * o que dá continuidade C¹ entre patches vizinhos.
     */
    PatchModel makeTerrain(int n = 8);

    /**
     * @brief Paraboloide z = (x² + y²)/2 em [-1, 1]², representado exatamente por um patch de Bézier.
     *
     * Curvaturas conhecidas: K = 1 / (1 + x² + y²)² e H = (2 + x² + y²) / (2 (1 + x² + y²)^{3/2}).
     */
    PatchModel makeParaboloidPatch();

} // namespace curvature
