#pragma once

// Superfícies paramétricas do gerador de Sombra (2016) e Siqueira et al. (2014).
//
// O modelo de entrada é um conjunto de patches de Coons, "como por exemplo Bézier
// e Hermite" (Sombra, seção 3.2), cada um com domínio [0, 1]². Os dois são
// bicúbicos e se escrevem do mesmo jeito, mudando só a base:
//
//     Φ(u, v) = Σ_i Σ_j b_i(u) b_j(v) G_ij,   i, j = 0..3
//
//   Bézier:  b = Bernstein cúbicos, G = 16 pontos de controle
//   Hermite: b = (H0, H1, H2, H3), G = [ P00  P01  Pv00  Pv01  ]
//                                      [ P10  P11  Pv10  Pv11  ]
//                                      [ Pu00 Pu01 Puv00 Puv01 ]
//                                      [ Pu10 Pu11 Puv10 Puv11 ]
//            (pontos dos cantos, tangentes em u e v e torções nos cantos)
//
// Um modelo é uma grade de nu x nv patches. As coordenadas globais (s, t) vão
// de 0 a 1 no modelo inteiro; cada patch ocupa um quadradinho dessa grade.

#include "mesh.hpp"

#include <array>
#include <string>
#include <vector>

namespace curvature
{
    using geometry::Vec3d;

    enum class PatchBasis
    {
        Bezier,
        Hermite,
    };

    struct Patch
    {
        PatchBasis basis = PatchBasis::Bezier;
        std::array<std::array<Vec3d, 4>, 4> G{}; // G[i][j]: i acompanha u, j acompanha v
    };

    struct PatchModel
    {
        std::string name;
        int nu = 1, nv = 1;          // patches em cada direção
        std::vector<Patch> patches;  // patch (i, j) em patches[i + j * nu]
    };

    // Ponto e derivadas parciais em relação às coordenadas globais (s, t)
    struct SurfacePoint
    {
        Vec3d p, ps, pt, pss, pst, ptt;
    };

    SurfacePoint evaluate(const PatchModel &model, double s, double t);

    // Curvaturas analíticas de Dill (1981), como em Sombra (eqs. 3.9 a 3.11):
    //   m = Φs × Φt,  A = m · Φss,  B = m · Φst,  C = m · Φtt
    //   K = (AC - B²) / |m|⁴
    //   H = (A|Φt|² - 2B Φs·Φt + C|Φs|²) / (2|m|³)
    // Obs.: a eq. 3.9 de Sombra traz |m|² no denominador de H; com A, B e C
    // calculados com m não normalizado, o correto é |m|³ (confira as dimensões).
    // Sinal de H: positivo quando a superfície curva para o lado da normal m.
    double dillGaussianCurvature(const SurfacePoint &x);
    double dillMeanCurvature(const SurfacePoint &x);

    // ── Modelos ─────────────────────────────────────────────────────────────

    // Um patch de Bézier com morro e vale (K positiva e negativa): o "patch
    // didático Pk" usado para explicar a técnica (Sombra, figura 3.2).
    PatchModel makeTeachingPatch();

    // Terreno: grade n x n de patches de Hermite interpolando um vulcão sintético
    // (cone com cratera e morros). Os modelos de Sombra são terrenos reais
    // (Mont Rainier, Ruapehu e St. Helens, com ~5 mil patches cada), cujos dados
    // não são públicos; este faz o mesmo papel em escala menor.
    PatchModel makeTerrain(int n = 8);

    // Paraboloide z = (x² + y²) / 2 em [-1, 1]², exato como patch de Bézier
    // (K = 1 / (1 + x² + y²)², conhecida). Usado nos testes.
    PatchModel makeParaboloidPatch();

} // namespace curvature
