#include "surfaces.hpp"

#include "mesh_utils.hpp"

#include <cmath>
#include <map>
#include <numbers>
#include <random>
#include <utility>

namespace curvature
{
    namespace
    {
        constexpr double Pi = std::numbers::pi;

        /** @brief Icosaedro inscrito na esfera unitária, subdividido @p level vezes. */
        Mesh3d makeUnitIcosphere(int level)
        {
            const double t = (1.0 + std::sqrt(5.0)) / 2.0;

            Mesh3d mesh;
            const double corners[12][3] = {
                {-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0},
                {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t},
                {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}};
            for (const auto &c : corners)
                (void)mesh.addVertex(Vec3d{c[0], c[1], c[2]}.normalized());

            // Faces com orientação anti-horária vista de fora
            const std::size_t faces[20][3] = {
                {0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11},
                {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
                {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9},
                {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};
            for (const auto &f : faces)
                mesh.addFace(f[0], f[1], f[2]);

            // Subdivisão 1:4: um vértice no meio de cada aresta, projetado na esfera e
            // compartilhado pelos dois triângulos da aresta (mapa aresta -> vértice).
            for (int l = 0; l < level; ++l)
            {
                Mesh3d next;
                next.vertices() = mesh.vertices();
                std::map<std::pair<std::size_t, std::size_t>, std::size_t> midpoints;

                auto midpoint = [&](std::size_t a, std::size_t b)
                {
                    const auto key = std::minmax(a, b);
                    const auto found = midpoints.find(key);
                    if (found != midpoints.end())
                        return found->second;

                    const Vec3d m = (next.vertices()[a] + next.vertices()[b]).normalized();
                    const std::size_t index = next.addVertex(m);
                    midpoints[key] = index;
                    return index;
                };

                for (const auto &f : mesh.faces())
                {
                    const auto [a, b, c] = f.indices;
                    const std::size_t ab = midpoint(a, b);
                    const std::size_t bc = midpoint(b, c);
                    const std::size_t ca = midpoint(c, a);

                    next.addFace(a, ab, ca);
                    next.addFace(b, bc, ab);
                    next.addFace(c, ca, bc);
                    next.addFace(ab, bc, ca);
                }

                mesh = std::move(next);
            }

            return mesh;
        }

        /**
         * @brief Triangula uma grade nu x nv de vértices indexados por i + j·nu.
         *
         * Cada célula vira dois triângulos anti-horários em (u, v).
         * @param wrap Fecha a grade nas duas direções (toro); sem ele a grade tem borda.
         */
        void addGridFaces(Mesh3d &mesh, int nu, int nv, bool wrap)
        {
            const int cellsU = wrap ? nu : nu - 1;
            const int cellsV = wrap ? nv : nv - 1;

            auto index = [&](int i, int j)
            { return static_cast<std::size_t>((i % nu) + (j % nv) * nu); };

            for (int j = 0; j < cellsV; ++j)
                for (int i = 0; i < cellsU; ++i)
                {
                    const std::size_t p00 = index(i, j);
                    const std::size_t p10 = index(i + 1, j);
                    const std::size_t p11 = index(i + 1, j + 1);
                    const std::size_t p01 = index(i, j + 1);

                    mesh.addFace(p00, p10, p11);
                    mesh.addFace(p00, p11, p01);
                }
        }

        Mesh3d makeTorus(const Surface &s, int level)
        {
            const int nv = 4 << level; // em volta do tubo
            const int nu = 2 * nv;     // em volta do eixo z

            Mesh3d mesh;
            for (int j = 0; j < nv; ++j)
                for (int i = 0; i < nu; ++i)
                {
                    const double u = 2.0 * Pi * i / nu;
                    const double v = 2.0 * Pi * j / nv;
                    const double ring = s.majorRadius + s.minorRadius * std::cos(v);
                    (void)mesh.addVertex(Vec3d{ring * std::cos(u), ring * std::sin(u), s.minorRadius * std::sin(v)});
                }

            addGridFaces(mesh, nu, nv, true);
            return mesh;
        }

        Mesh3d makeSaddle(const Surface &s, int level)
        {
            const int n = (4 << level) + 1;

            Mesh3d mesh;
            for (int j = 0; j < n; ++j)
                for (int i = 0; i < n; ++i)
                {
                    const double x = -1.0 + 2.0 * i / (n - 1);
                    const double y = -1.0 + 2.0 * j / (n - 1);
                    (void)mesh.addVertex(Vec3d{x, y, s.saddleScale * (x * x - y * y)});
                }

            addGridFaces(mesh, n, n, false);
            return mesh;
        }

        /** @brief Base ortonormal (t1, t2) do plano tangente de normal unitária @p n. */
        void tangentBasis(const Vec3d &n, Vec3d &t1, Vec3d &t2)
        {
            const Vec3d helper = std::abs(n[0]) < 0.9 ? Vec3d{1.0, 0.0, 0.0} : Vec3d{0.0, 1.0, 0.0};
            t1 = n.cross(helper).normalized();
            t2 = n.cross(t1);
        }

    } // namespace

    const char *surfaceName(SurfaceKind kind)
    {
        switch (kind)
        {
        case SurfaceKind::Sphere:
            return "esfera";
        case SurfaceKind::Torus:
            return "toro";
        case SurfaceKind::Saddle:
            return "sela";
        case SurfaceKind::Ellipsoid:
            return "elipsoide";
        }
        return "?";
    }

    Mesh3d makeMesh(const Surface &s, int level)
    {
        Mesh3d mesh;

        switch (s.kind)
        {
        case SurfaceKind::Sphere:
            mesh = makeUnitIcosphere(level);
            for (auto &p : mesh.vertices())
                p = p * s.radius;
            break;

        case SurfaceKind::Ellipsoid:
            mesh = makeUnitIcosphere(level);
            for (auto &p : mesh.vertices())
                p = Vec3d{p[0] * s.semiAxes[0], p[1] * s.semiAxes[1], p[2] * s.semiAxes[2]};
            break;

        case SurfaceKind::Torus:
            mesh = makeTorus(s, level);
            break;

        case SurfaceKind::Saddle:
            mesh = makeSaddle(s, level);
            break;
        }

        mesh.buildEdgesFromFaces();
        return mesh;
    }

    Vec3d projectToSurface(const Surface &s, const Vec3d &p)
    {
        switch (s.kind)
        {
        case SurfaceKind::Sphere:
            return p.normalized() * s.radius;

        case SurfaceKind::Ellipsoid:
        {
            // Escala radial até x²/a² + y²/b² + z²/c² = 1: cai exatamente na superfície,
            // embora não seja a projeção ortogonal.
            const Vec3d &a = s.semiAxes;
            const double f = p[0] * p[0] / (a[0] * a[0]) + p[1] * p[1] / (a[1] * a[1]) + p[2] * p[2] / (a[2] * a[2]);
            return p * (1.0 / std::sqrt(f));
        }

        case SurfaceKind::Torus:
        {
            // Centro do tubo no mesmo ângulo u, depois distância r na direção do ponto
            const double u = std::atan2(p[1], p[0]);
            const Vec3d center{s.majorRadius * std::cos(u), s.majorRadius * std::sin(u), 0.0};
            return center + (p - center).normalized() * s.minorRadius;
        }

        case SurfaceKind::Saddle:
            return Vec3d{p[0], p[1], s.saddleScale * (p[0] * p[0] - p[1] * p[1])};
        }
        return p;
    }

    Vec3d surfaceNormal(const Surface &s, const Vec3d &p)
    {
        switch (s.kind)
        {
        case SurfaceKind::Sphere:
            return p.normalized();

        case SurfaceKind::Ellipsoid:
        {
            // Gradiente de x²/a² + y²/b² + z²/c²
            const Vec3d &a = s.semiAxes;
            return Vec3d{p[0] / (a[0] * a[0]), p[1] / (a[1] * a[1]), p[2] / (a[2] * a[2])}.normalized();
        }

        case SurfaceKind::Torus:
        {
            const double u = std::atan2(p[1], p[0]);
            const Vec3d center{s.majorRadius * std::cos(u), s.majorRadius * std::sin(u), 0.0};
            return (p - center).normalized();
        }

        case SurfaceKind::Saddle:
        {
            // Gráfico z = f(x, y): normal para cima = (-fx, -fy, 1) normalizada
            const double fx = 2.0 * s.saddleScale * p[0];
            const double fy = -2.0 * s.saddleScale * p[1];
            return Vec3d{-fx, -fy, 1.0}.normalized();
        }
        }
        return Vec3d{0.0, 0.0, 1.0};
    }

    double exactGaussianCurvature(const Surface &s, const Vec3d &p)
    {
        switch (s.kind)
        {
        case SurfaceKind::Sphere:
            return 1.0 / (s.radius * s.radius);

        case SurfaceKind::Ellipsoid:
        {
            // K = 1 / (a² b² c² (x²/a⁴ + y²/b⁴ + z²/c⁴)²)
            const Vec3d &a = s.semiAxes;
            const double a2 = a[0] * a[0], b2 = a[1] * a[1], c2 = a[2] * a[2];
            const double q = p[0] * p[0] / (a2 * a2) + p[1] * p[1] / (b2 * b2) + p[2] * p[2] / (c2 * c2);
            return 1.0 / (a2 * b2 * c2 * q * q);
        }

        case SurfaceKind::Torus:
        {
            // K = cos v / (r (R + r cos v)), com cos v = (ρ - R) / r
            const double R = s.majorRadius, r = s.minorRadius;
            const double rho = std::sqrt(p[0] * p[0] + p[1] * p[1]);
            const double cosV = (rho - R) / r;
            return cosV / (r * (R + r * cosV));
        }

        case SurfaceKind::Saddle:
        {
            // Gráfico: K = (fxx fyy - fxy²) / (1 + fx² + fy²)²
            const double k = s.saddleScale;
            const double fx = 2 * k * p[0], fy = -2 * k * p[1];
            const double fxx = 2 * k, fyy = -2 * k;
            const double w = 1.0 + fx * fx + fy * fy;
            return (fxx * fyy) / (w * w);
        }
        }
        return 0.0;
    }

    double exactMeanCurvature(const Surface &s, const Vec3d &p)
    {
        switch (s.kind)
        {
        case SurfaceKind::Sphere:
            return 1.0 / s.radius;

        case SurfaceKind::Ellipsoid:
        {
            // H = (a² + b² + c² - |p|²) / (2 a² b² c² (x²/a⁴ + y²/b⁴ + z²/c⁴)^(3/2))
            const Vec3d &a = s.semiAxes;
            const double a2 = a[0] * a[0], b2 = a[1] * a[1], c2 = a[2] * a[2];
            const double q = p[0] * p[0] / (a2 * a2) + p[1] * p[1] / (b2 * b2) + p[2] * p[2] / (c2 * c2);
            return (a2 + b2 + c2 - p.sqrNorm()) / (2.0 * a2 * b2 * c2 * std::pow(q, 1.5));
        }

        case SurfaceKind::Torus:
        {
            // H = (R + 2 r cos v) / (2 r (R + r cos v))
            const double R = s.majorRadius, r = s.minorRadius;
            const double rho = std::sqrt(p[0] * p[0] + p[1] * p[1]);
            const double cosV = (rho - R) / r;
            return (R + 2 * r * cosV) / (2 * r * (R + r * cosV));
        }

        case SurfaceKind::Saddle:
        {
            // Gráfico com normal para cima; pela convenção de sinal, H < 0 em z = x² + y²:
            // H = -((1 + fy²) fxx - 2 fx fy fxy + (1 + fx²) fyy) / (2 (1 + fx² + fy²)^(3/2))
            const double k = s.saddleScale;
            const double fx = 2 * k * p[0], fy = -2 * k * p[1];
            const double fxx = 2 * k, fyy = -2 * k;
            const double w = 1.0 + fx * fx + fy * fy;
            return -((1 + fy * fy) * fxx + (1 + fx * fx) * fyy) / (2.0 * std::pow(w, 1.5));
        }
        }
        return 0.0;
    }

    void jitterTangential(Mesh3d &mesh, const Surface &s, double amount, std::uint32_t seed)
    {
        if (amount <= 0.0)
            return;

        const double h = meanEdgeLength(mesh);
        const auto boundary = boundaryVertices(mesh);

        std::mt19937 rng(seed);
        std::uniform_real_distribution<double> angle(0.0, 2.0 * Pi);
        std::uniform_real_distribution<double> length(0.0, amount * h);

        for (std::size_t i = 0; i < mesh.vertexCount(); ++i)
        {
            if (boundary[i])
                continue;

            Vec3d &p = mesh.vertices()[i];
            Vec3d t1, t2;
            tangentBasis(surfaceNormal(s, p), t1, t2);

            const double a = angle(rng);
            const Vec3d offset = (t1 * std::cos(a) + t2 * std::sin(a)) * length(rng);
            p = projectToSurface(s, p + offset);
        }
    }

    void addNormalNoise(Mesh3d &mesh, const Surface &s, double amount, std::uint32_t seed)
    {
        if (amount <= 0.0)
            return;

        const double h = meanEdgeLength(mesh);
        const auto boundary = boundaryVertices(mesh);

        std::mt19937 rng(seed);
        std::normal_distribution<double> noise(0.0, amount * h);

        for (std::size_t i = 0; i < mesh.vertexCount(); ++i)
        {
            if (boundary[i])
                continue;

            Vec3d &p = mesh.vertices()[i];
            p = p + surfaceNormal(s, p) * noise(rng);
        }
    }

} // namespace curvature
