#include "degradations.hpp"

#include "mesh_utils.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <random>
#include <set>
#include <utility>

namespace curvature
{
    namespace
    {
        constexpr double Pi = std::numbers::pi;

        /** @brief Rede triangular no domínio (s, t). */
        struct Lattice
        {
            std::vector<Vec2d> st;                             ///< Vértices.
            std::vector<std::array<std::size_t, 3>> triangles; ///< Triângulos anti-horários.
            double ds = 0.0, dt = 0.0;                         ///< Passos em s e em t.
        };

        /**
         * @brief Rede triangular no quadrado [0, 1]² com linhas ímpares deslocadas meio passo.
         *
         * Com passo entre linhas igual a √3/2 do passo na linha, os triângulos são
         * equiláteros; @p anisotropy multiplica essa razão mantendo o número de vértices
         * (> 1: agulhas; < 1: tampas). Linhas pares têm nx pontos (de 0 a 1) e ímpares
         * nx - 1, o que deixa as bordas laterais em zigue-zague.
         */
        Lattice makeLattice(int level, double anisotropy)
        {
            const double total = std::pow((4 << level) + 1, 2); // ≈ número de vértices
            const double ratio = anisotropy * std::sqrt(3.0) / 2.0; // passo em t / passo em s

            // (nx - 1) / (ny - 1) = ratio, com (nx)(ny) ≈ total e ny ímpar
            int rows = static_cast<int>(std::lround(std::sqrt(total / ratio) / 2.0)) * 2;
            rows = std::max(rows, 2);
            const int nx = std::max(static_cast<int>(std::lround(ratio * rows)) + 1, 3);
            const int ny = rows + 1;

            Lattice L;
            L.ds = 1.0 / (nx - 1);
            L.dt = 1.0 / (ny - 1);

            std::vector<std::size_t> rowStart;
            for (int j = 0; j < ny; ++j)
            {
                rowStart.push_back(L.st.size());
                const bool odd = j % 2 == 1;
                for (int i = 0; i < (odd ? nx - 1 : nx); ++i)
                    L.st.push_back(Vec2d{(i + (odd ? 0.5 : 0.0)) * L.ds, j * L.dt});
            }

            auto index = [&](int i, int j) { return rowStart[j] + i; };

            // Triângulos anti-horários em (s, t)
            for (int j = 0; j + 1 < ny; ++j)
            {
                if (j % 2 == 0) // de uma linha completa para uma deslocada
                {
                    for (int i = 0; i + 1 < nx; ++i)
                        L.triangles.push_back({index(i, j), index(i + 1, j), index(i, j + 1)});
                    for (int i = 0; i + 2 < nx; ++i)
                        L.triangles.push_back({index(i + 1, j), index(i + 1, j + 1), index(i, j + 1)});
                }
                else // de uma linha deslocada para uma completa
                {
                    for (int i = 0; i + 1 < nx; ++i)
                        L.triangles.push_back({index(i, j), index(i + 1, j + 1), index(i, j + 1)});
                    for (int i = 0; i + 2 < nx; ++i)
                        L.triangles.push_back({index(i, j), index(i + 1, j), index(i + 1, j + 1)});
                }
            }

            return L;
        }

    } // namespace

    PatchMesh makeDegradedMesh(const PatchModel &model, int level, const Degradation &d)
    {
        // 1. Rede em (s, t)
        Lattice L = makeLattice(level, d.anisotropy);

        PatchMesh out;
        for (std::size_t k = 0; k < L.st.size(); ++k)
            (void)out.mesh.addVertex(Vec3d{0.0, 0.0, 0.0}); // posições no passo 4
        for (const auto &t : L.triangles)
            out.mesh.addFace(t[0], t[1], t[2]);
        const auto boundary = boundaryVertices(out.mesh);

        // 2. Variação de tamanho: g(x) = x - β/(2π) sin(2π x), aplicada em s e em t.
        //    O espaçamento é multiplicado por g'(x) = 1 - β cos(2π x), de 1 - β
        //    (bordas) a 1 + β (meio): razão r = (1 + β) / (1 - β) em cada direção.
        //    Com r = √razão, a área dos triângulos varia `sizeRatio` vezes entre o
        //    centro e os cantos. g(0) = 0 e g(1) = 1: o domínio não muda.
        //    Fora das diagonais s e t são escalados por fatores diferentes, o que
        //    também distorce a forma dos triângulos.
        if (d.sizeRatio > 1.0)
        {
            const double r = std::sqrt(d.sizeRatio);
            const double beta = (r - 1.0) / (r + 1.0);
            for (auto &p : L.st)
                for (int k = 0; k < 2; ++k)
                    p[k] = p[k] - beta / (2.0 * Pi) * std::sin(2.0 * Pi * p[k]);
        }

        // 3. Jitter: cada vértice interior anda até `jitter` passos da rede, numa
        //    direção aleatória (em s, frações de ds; em t, frações de dt)
        if (d.jitter > 0.0)
        {
            std::mt19937 rng(d.seed);
            std::uniform_real_distribution<double> angle(0.0, 2.0 * Pi);
            std::uniform_real_distribution<double> length(0.0, d.jitter);

            for (std::size_t k = 0; k < L.st.size(); ++k)
            {
                const double a = angle(rng), r = length(rng);
                if (boundary[k])
                    continue;
                L.st[k][0] = std::clamp(L.st[k][0] + r * std::cos(a) * L.ds, 0.0, 1.0);
                L.st[k][1] = std::clamp(L.st[k][1] + r * std::sin(a) * L.dt, 0.0, 1.0);
            }
        }

        // 4. Para 3D: os vértices são Φ(s, t) exatos
        for (std::size_t k = 0; k < L.st.size(); ++k)
            out.mesh.vertices()[k] = evaluate(model, L.st[k][0], L.st[k][1]).p;
        out.st = L.st;

        // 5. Flips (só a conectividade muda)
        out.flipped = flipEdges(out.mesh, d.flips, d.seed + 100);

        // 6. Ruído normal
        if (d.noise > 0.0)
        {
            std::mt19937 rng(d.seed + 200);
            std::normal_distribution<double> noise(0.0, d.noise * meanEdgeLength(out.mesh));

            for (std::size_t k = 0; k < L.st.size(); ++k)
            {
                const double offset = noise(rng);
                if (boundary[k])
                    continue;
                const SurfacePoint x = evaluate(model, L.st[k][0], L.st[k][1]);
                out.mesh.vertices()[k] = x.p + x.ps.cross(x.pt).normalized() * offset;
            }
        }

        out.mesh.buildEdgesFromFaces();
        return out;
    }

    int flipEdges(Mesh3d &mesh, double fraction, std::uint32_t seed)
    {
        if (fraction <= 0.0)
            return 0;

        auto &F = mesh.faces();
        const auto &V = mesh.vertices();

        // Aresta orientada (a, b) -> face que a percorre nesse sentido
        std::map<std::pair<std::size_t, std::size_t>, std::size_t> faceOf;
        std::set<std::pair<std::size_t, std::size_t>> edges; // (menor, maior)
        for (std::size_t f = 0; f < F.size(); ++f)
            for (int k = 0; k < 3; ++k)
            {
                const std::size_t a = F[f].indices[k], b = F[f].indices[(k + 1) % 3];
                faceOf[{a, b}] = f;
                edges.insert(std::minmax(a, b));
            }

        // Arestas interiores: as que aparecem nos dois sentidos
        std::vector<std::pair<std::size_t, std::size_t>> interior;
        for (const auto &[a, b] : edges)
            if (faceOf.count({a, b}) && faceOf.count({b, a}))
                interior.push_back({a, b});

        std::mt19937 rng(seed);
        std::shuffle(interior.begin(), interior.end(), rng);

        const int target = static_cast<int>(std::lround(fraction * interior.size()));
        std::vector<bool> touched(F.size(), false);
        int flipped = 0;

        auto third = [&](std::size_t f, std::size_t a, std::size_t b)
        {
            for (std::size_t v : F[f].indices)
                if (v != a && v != b)
                    return v;
            return a;
        };
        auto normal = [&](std::size_t a, std::size_t b, std::size_t c)
        { return (V[b] - V[a]).cross(V[c] - V[a]); };

        for (const auto &[a, b] : interior)
        {
            if (flipped >= target)
                break;

            // f1 = (a, b, c) e f2 = (b, a, d) viram (a, d, c) e (d, b, c)
            const std::size_t f1 = faceOf.at({a, b}), f2 = faceOf.at({b, a});
            if (touched[f1] || touched[f2])
                continue;

            const std::size_t c = third(f1, a, b), d = third(f2, a, b);
            if (c == d || edges.count(std::minmax(c, d)))
                continue; // a nova aresta já existe: o flip criaria uma aresta dupla

            // O quadrilátero precisa ser convexo: os triângulos novos não podem virar
            const Vec3d up = normal(a, b, c) + normal(b, a, d);
            if (normal(a, d, c).dot(up) <= 0.0 || normal(d, b, c).dot(up) <= 0.0)
                continue;

            F[f1].indices = {a, d, c};
            F[f2].indices = {d, b, c};
            touched[f1] = touched[f2] = true;
            edges.erase(std::minmax(a, b));
            edges.insert(std::minmax(c, d));
            ++flipped;
        }

        mesh.buildEdgesFromFaces();
        return flipped;
    }

} // namespace curvature
