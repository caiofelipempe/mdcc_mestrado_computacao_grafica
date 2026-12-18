#pragma once

// Superfícies de teste com curvatura conhecida (a "resposta certa" dos experimentos).
//
// Convenção de sinais usada em todo o projeto:
//   - a normal aponta para fora (superfícies fechadas) ou para cima (sela);
//   - H > 0 quando a normal aponta para longe do centro de curvatura (esfera: H = 1/r).

#include "mesh.hpp"

#include <cstdint>

namespace curvature
{
    using geometry::Mesh3d;
    using geometry::Vec3d;

    enum class SurfaceKind
    {
        Sphere,    // curvatura constante: teste de convergência
        Torus,     // K positiva por fora, negativa por dentro
        Saddle,    // K negativa, com borda
        Ellipsoid, // curvatura variável
    };

    inline constexpr SurfaceKind AllSurfaces[] = {
        SurfaceKind::Sphere, SurfaceKind::Torus, SurfaceKind::Saddle, SurfaceKind::Ellipsoid};

    struct Surface
    {
        SurfaceKind kind = SurfaceKind::Sphere;

        double radius = 1.0;                     // esfera
        double majorRadius = 1.0;                // toro: raio do círculo central
        double minorRadius = 0.4;                // toro: raio do tubo
        double saddleScale = 0.5;                // sela: z = s (x² - y²), com x, y em [-1, 1]
        Vec3d semiAxes = Vec3d{1.2, 1.0, 0.7}; // elipsoide: semi-eixos a, b, c
    };

    const char *surfaceName(SurfaceKind kind);

    // Malha "regular" da superfície. Cada nível a mais divide as arestas ao meio
    // (≈ 4x mais vértices). Esfera e elipsoide: icosaedro subdividido.
    // Toro e sela: grade no espaço de parâmetros.
    Mesh3d makeMesh(const Surface &surface, int level);

    // Leva um ponto próximo de volta para a superfície.
    Vec3d projectToSurface(const Surface &surface, const Vec3d &p);

    // Normal unitária no ponto (que deve estar na superfície).
    Vec3d surfaceNormal(const Surface &surface, const Vec3d &p);

    // Curvaturas exatas no ponto (que deve estar na superfície).
    double exactGaussianCurvature(const Surface &surface, const Vec3d &p);
    double exactMeanCurvature(const Surface &surface, const Vec3d &p);

    // ── Perturbações (irregularidade controlada e reprodutível) ─────────────

    // Move cada vértice interior na direção tangente, até `amount * h`
    // (h = tamanho médio das arestas), e o projeta de volta na superfície.
    // A malha continua sobre a superfície, mas os triângulos ficam irregulares.
    void jitterTangential(Mesh3d &mesh, const Surface &surface, double amount, std::uint32_t seed);

    // Desloca cada vértice interior na direção normal, com desvio padrão `amount * h`.
    // Os vértices saem da superfície (ruído geométrico).
    void addNormalNoise(Mesh3d &mesh, const Surface &surface, double amount, std::uint32_t seed);

} // namespace curvature
