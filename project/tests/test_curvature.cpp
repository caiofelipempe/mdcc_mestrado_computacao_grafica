/**
 * @file test_curvature.cpp
 * @brief Testes dos estimadores: Gauss-Bonnet discreto, precisão em malhas regulares,
 *        convergência com o refinamento e sinais da curvatura, para todos os estimadores.
 */

#include "estimators.hpp"
#include "mesh_utils.hpp"
#include "metrics.hpp"
#include "surfaces.hpp"

#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

using namespace curvature;

namespace
{
    int failures = 0; ///< Número de verificações que falharam.

    /** @brief Imprime o resultado de uma verificação e conta as falhas. */
    void check(bool ok, const char *what, double value)
    {
        std::printf("[%s] %s (valor: %g)\n", ok ? " ok " : "FALHOU", what, value);
        if (!ok)
            ++failures;
    }

    /** @brief Produto interno Σ a_i b_i. */
    double sum(const std::vector<double> &a, const std::vector<double> &b)
    {
        double s = 0.0;
        for (std::size_t i = 0; i < a.size(); ++i)
            s += a[i] * b[i];
        return s;
    }

    /** @brief Erro do estimador @p e na malha. */
    ErrorStats errors(const Surface &s, const Mesh3d &mesh, const Estimator &e)
    {
        return computeErrors(e.compute(mesh), exactValues(s, mesh, e.quantity), boundaryVertices(mesh));
    }

    /** @brief Superfície do tipo @p kind com os parâmetros padrão. */
    Surface surface(SurfaceKind kind)
    {
        Surface s;
        s.kind = kind;
        return s;
    }

} // namespace

int main()
{
    constexpr double Pi = std::numbers::pi;

    // ── Malhas geradas ─────────────────────────────────────────────────────
    for (SurfaceKind kind : AllSurfaces)
    {
        const Surface s = surface(kind);
        const Mesh3d mesh = makeMesh(s, 3);

        double farthest = 0.0;
        for (const auto &p : mesh.vertices())
            farthest = std::max(farthest, (projectToSurface(s, p) - p).norm());

        std::printf("\n%s: %zu vertices, chi = %d\n", surfaceName(kind), mesh.vertexCount(), eulerCharacteristic(mesh));
        check(farthest < 1e-12, "vertices estao sobre a superficie", farthest);
    }

    // ── Gauss-Bonnet discreto: Σ K_i A_i = 2πχ (exato, mesmo em malha irregular) ──
    std::printf("\nGauss-Bonnet\n");
    for (SurfaceKind kind : {SurfaceKind::Sphere, SurfaceKind::Torus, SurfaceKind::Ellipsoid})
    {
        const Surface s = surface(kind);
        Mesh3d mesh = makeMesh(s, 3);
        jitterTangential(mesh, s, 0.3, 42);

        const double total = sum(gaussianAngleDefect(mesh), mixedVoronoiAreas(mesh));
        const double expected = 2.0 * Pi * eulerCharacteristic(mesh);
        check(std::abs(total - expected) < 1e-9, surfaceName(kind), total - expected);
    }

    // ── Precisão em malhas regulares (erro relativo pequeno) ──────────────
    std::printf("\nPrecisao (esfera r = 1, nivel 4)\n");
    {
        const Surface s = surface(SurfaceKind::Sphere);
        const Mesh3d mesh = makeMesh(s, 4);
        for (const Estimator &e : allEstimators())
        {
            const ErrorStats st = errors(s, mesh, e);
            char what[64];
            std::snprintf(what, sizeof(what), "%s: RMSE < 2%%, sem invalidos", e.name);
            check(st.rmse < 0.02 && st.invalid == 0, what, st.rmse);
        }
    }

    // ── Convergência: o erro diminui com o refinamento ────────────────────
    std::printf("\nConvergencia (malhas regulares)\n");
    // Erros abaixo de 1e-10 são arredondamento (estimador exato naquela malha)
    for (SurfaceKind kind : AllSurfaces)
        for (const Estimator &e : allEstimators())
        {
            const Surface s = surface(kind);
            const double coarse = errors(s, makeMesh(s, 2), e).rmse;
            const double fine = errors(s, makeMesh(s, 4), e).rmse;

            char what[96];
            std::snprintf(what, sizeof(what), "%s, %s: RMSE nivel 4 < nivel 2", surfaceName(kind), e.name);
            check(fine < coarse || fine < 1e-10, what, fine);
        }

    // ── Sinais (preservação geométrica) ────────────────────────────────────
    std::printf("\nSinais\n");
    {
        const Surface s = surface(SurfaceKind::Torus);
        const Mesh3d mesh = makeMesh(s, 3);
        const Surface sphere = surface(SurfaceKind::Sphere);
        const Mesh3d sphereMesh = makeMesh(sphere, 2);

        for (const Estimator &e : allEstimators())
        {
            char what[96];
            if (e.quantity == Quantity::Gaussian)
            {
                const auto K = e.compute(mesh);
                int wrong = 0;
                for (std::size_t i = 0; i < mesh.vertexCount(); ++i)
                {
                    const double exact = exactGaussianCurvature(s, mesh.vertices()[i]);
                    if (std::abs(exact) > 0.1 && (K[i] > 0) != (exact > 0))
                        ++wrong;
                }
                std::snprintf(what, sizeof(what), "%s: sinal de K no toro correto longe de K = 0", e.name);
                check(wrong == 0, what, wrong);
            }
            else
            {
                const auto H = e.compute(sphereMesh);
                std::snprintf(what, sizeof(what), "%s: H > 0 na esfera com normal para fora", e.name);
                check(H[0] > 0, what, H[0]);
            }
        }
    }

    std::printf("\n%s (%d falha(s))\n", failures == 0 ? "TUDO OK" : "HA FALHAS", failures);
    return failures == 0 ? 0 : 1;
}
