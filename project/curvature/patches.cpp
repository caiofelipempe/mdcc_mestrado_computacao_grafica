#include "patches.hpp"

#include <algorithm>
#include <cmath>

namespace curvature
{
    namespace
    {
        /** @brief Funções da base cúbica e suas duas primeiras derivadas em um parâmetro x ∈ [0, 1]. */
        struct Basis
        {
            double b[4], d1[4], d2[4];
        };

        /** @brief Polinômios de Bernstein cúbicos B_i(x) = C(3, i) x^i (1 - x)^{3-i}. */
        Basis bernstein(double x)
        {
            const double y = 1.0 - x;
            return {{y * y * y, 3 * x * y * y, 3 * x * x * y, x * x * x},
                    {-3 * y * y, 3 * y * y - 6 * x * y, 6 * x * y - 3 * x * x, 3 * x * x},
                    {6 * y, 6 * x - 12 * y, 6 * y - 12 * x, 6 * x}};
        }

        /** @brief Base de Hermite cúbica, na ordem de G: ponto em 0, ponto em 1, tangente em 0, tangente em 1. */
        Basis hermite(double x)
        {
            const double x2 = x * x, x3 = x2 * x;
            return {{2 * x3 - 3 * x2 + 1, -2 * x3 + 3 * x2, x3 - 2 * x2 + x, x3 - x2},
                    {6 * x2 - 6 * x, -6 * x2 + 6 * x, 3 * x2 - 4 * x + 1, 3 * x2 - 2 * x},
                    {12 * x - 6, -12 * x + 6, 6 * x - 4, 6 * x - 2}};
        }

        Vec3d zero() { return Vec3d{0.0, 0.0, 0.0}; }

    } // namespace

    SurfacePoint evaluate(const PatchModel &model, double s, double t)
    {
        // Qual patch contém (s, t) e as coordenadas locais (u, v) dentro dele
        const int i = std::clamp(static_cast<int>(s * model.nu), 0, model.nu - 1);
        const int j = std::clamp(static_cast<int>(t * model.nv), 0, model.nv - 1);
        const double u = s * model.nu - i;
        const double v = t * model.nv - j;
        const Patch &patch = model.patches[i + j * model.nu];

        const Basis bu = patch.basis == PatchBasis::Bezier ? bernstein(u) : hermite(u);
        const Basis bv = patch.basis == PatchBasis::Bezier ? bernstein(v) : hermite(v);

        SurfacePoint x{zero(), zero(), zero(), zero(), zero(), zero()};
        for (int a = 0; a < 4; ++a)
            for (int b = 0; b < 4; ++b)
            {
                const Vec3d &g = patch.G[a][b];
                x.p += g * (bu.b[a] * bv.b[b]);
                x.ps += g * (bu.d1[a] * bv.b[b]);
                x.pt += g * (bu.b[a] * bv.d1[b]);
                x.pss += g * (bu.d2[a] * bv.b[b]);
                x.pst += g * (bu.d1[a] * bv.d1[b]);
                x.ptt += g * (bu.b[a] * bv.d2[b]);
            }

        // Regra da cadeia: u = s * nu, então d/ds = nu * d/du
        const double nu = model.nu, nv = model.nv;
        x.ps = x.ps * nu;
        x.pt = x.pt * nv;
        x.pss = x.pss * (nu * nu);
        x.pst = x.pst * (nu * nv);
        x.ptt = x.ptt * (nv * nv);
        return x;
    }

    double dillGaussianCurvature(const SurfacePoint &x)
    {
        const Vec3d m = x.ps.cross(x.pt);
        const double A = m.dot(x.pss), B = m.dot(x.pst), C = m.dot(x.ptt);
        const double m2 = m.sqrNorm();
        return (A * C - B * B) / (m2 * m2);
    }

    double dillMeanCurvature(const SurfacePoint &x)
    {
        const Vec3d m = x.ps.cross(x.pt);
        const double A = m.dot(x.pss), B = m.dot(x.pst), C = m.dot(x.ptt);
        const double E = x.ps.sqrNorm(), F = x.ps.dot(x.pt), G = x.pt.sqrNorm();
        return (A * G - 2.0 * B * F + C * E) / (2.0 * std::pow(m.norm(), 3));
    }

    PatchModel makeTeachingPatch()
    {
        // Pontos de controle numa grade 4 x 4 sobre [0, 1]²; as alturas formam
        // um morro perto de (1/3, 1/3) e um vale perto de (2/3, 2/3)
        const double z[4][4] = {{0.00, 0.10, 0.15, 0.00},
                                {0.10, 0.70, -0.20, 0.05},
                                {0.15, -0.20, -0.50, 0.10},
                                {0.00, 0.05, 0.10, 0.20}};

        Patch patch;
        patch.basis = PatchBasis::Bezier;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                patch.G[i][j] = Vec3d{i / 3.0, j / 3.0, z[i][j]};

        return {"patch didatico (Bezier)", 1, 1, {patch}};
    }

    PatchModel makeTerrain(int n)
    {
        // h(x, y) = Σ a_k exp(-|p - c_k|² / (2 w_k²)): cone (a > 0), cratera (a < 0)
        // e dois morros, com derivadas hx, hy e hxy analíticas
        struct Bump
        {
            double x, y, height, width;
        };
        const Bump bumps[] = {{0.50, 0.50, 0.45, 0.20},
                              {0.50, 0.50, -0.22, 0.07},
                              {0.20, 0.75, 0.12, 0.10},
                              {0.80, 0.25, 0.10, 0.12}};

        struct Height
        {
            double h, hx, hy, hxy;
        };
        auto height = [&](double x, double y)
        {
            Height r{0, 0, 0, 0};
            for (const Bump &b : bumps)
            {
                const double dx = x - b.x, dy = y - b.y, w2 = b.width * b.width;
                const double g = b.height * std::exp(-(dx * dx + dy * dy) / (2 * w2));
                r.h += g;
                r.hx += -dx / w2 * g;
                r.hy += -dy / w2 * g;
                r.hxy += dx * dy / (w2 * w2) * g;
            }
            return r;
        };

        // Cada patch de Hermite recebe, nos quatro cantos, o ponto, as tangentes e a
        // torção do gráfico (x, y, h(x, y)), escalados pelo tamanho d do patch. Cantos
        // compartilhados com os mesmos dados garantem continuidade C¹ entre patches.
        PatchModel model{"terreno (Hermite)", n, n, {}};
        const double d = 1.0 / n; // tamanho de um patch

        for (int j = 0; j < n; ++j)
            for (int i = 0; i < n; ++i)
            {
                Patch patch;
                patch.basis = PatchBasis::Hermite;

                for (int a = 0; a < 2; ++a)
                    for (int b = 0; b < 2; ++b)
                    {
                        const double x = (i + a) * d, y = (j + b) * d;
                        const Height h = height(x, y);
                        patch.G[a][b] = Vec3d{x, y, h.h};                  // ponto
                        patch.G[a + 2][b] = Vec3d{d, 0.0, h.hx * d};       // Φu
                        patch.G[a][b + 2] = Vec3d{0.0, d, h.hy * d};       // Φv
                        patch.G[a + 2][b + 2] = Vec3d{0.0, 0.0, h.hxy * d * d}; // Φuv
                    }

                model.patches.push_back(patch);
            }

        return model;
    }

    PatchModel makeParaboloidPatch()
    {
        // x² em [-1, 1] na base de Bernstein cúbica tem coeficientes (1, -1/3, -1/3, 1)
        // (elevação de grau dos coeficientes quadráticos (1, -1, 1))
        const double c[4] = {1.0, -1.0 / 3.0, -1.0 / 3.0, 1.0};

        Patch patch;
        patch.basis = PatchBasis::Bezier;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                patch.G[i][j] = Vec3d{-1.0 + 2.0 * i / 3.0, -1.0 + 2.0 * j / 3.0, 0.5 * (c[i] + c[j])};

        return {"paraboloide (Bezier)", 1, 1, {patch}};
    }

} // namespace curvature
