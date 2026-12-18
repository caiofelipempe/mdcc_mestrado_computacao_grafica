#include "estimators.hpp"

#include "mesh_utils.hpp"

#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
#include <utility>

namespace curvature
{
    namespace
    {
        constexpr double NaN = std::numeric_limits<double>::quiet_NaN();

        /** @brief Número de anéis de vizinhança usados no ajuste de quádrica. */
        constexpr int QuadricRings = 2;

        /**
         * @brief Resolve A x = b por eliminação de Gauss com pivoteamento parcial.
         * @return false se A for (numericamente) singular.
         */
        template <std::size_t N>
        bool solve(std::array<std::array<double, N>, N> A, std::array<double, N> b, std::array<double, N> &x)
        {
            for (std::size_t col = 0; col < N; ++col)
            {
                std::size_t pivot = col;
                for (std::size_t row = col + 1; row < N; ++row)
                    if (std::abs(A[row][col]) > std::abs(A[pivot][col]))
                        pivot = row;
                if (std::abs(A[pivot][col]) < 1e-14)
                    return false;
                std::swap(A[col], A[pivot]);
                std::swap(b[col], b[pivot]);

                for (std::size_t row = col + 1; row < N; ++row)
                {
                    const double factor = A[row][col] / A[col][col];
                    for (std::size_t k = col; k < N; ++k)
                        A[row][k] -= factor * A[col][k];
                    b[row] -= factor * b[col];
                }
            }

            for (std::size_t row = N; row-- > 0;)
            {
                double sum = b[row];
                for (std::size_t k = row + 1; k < N; ++k)
                    sum -= A[row][k] * x[k];
                x[row] = sum / A[row][row];
            }
            return true;
        }

        /** @brief Base ortonormal (t1, t2) do plano de normal unitária @p n. */
        void tangentBasis(const Vec3d &n, Vec3d &t1, Vec3d &t2)
        {
            const Vec3d helper = std::abs(n[0]) < 0.9 ? Vec3d{1.0, 0.0, 0.0} : Vec3d{0.0, 1.0, 0.0};
            t1 = n.cross(helper).normalized();
            t2 = n.cross(t1);
        }

        /**
         * @brief Gira @p u, tangente ao plano de normal @p from, para o plano de normal @p to.
         *
         * Rotação mínima em torno de from × to (Rusinkiewicz 2004); normais opostas invertem @p u.
         */
        Vec3d rotateToPlane(const Vec3d &u, const Vec3d &from, const Vec3d &to)
        {
            const double c = from.dot(to);
            if (c <= -1.0 + 1e-12)
                return u * -1.0;
            const Vec3d perp = to - from * c;
            const Vec3d dperp = (from + to) * (1.0 / (1.0 + c));
            return u - dperp * u.dot(perp);
        }

        /** @brief Vértices a até @p rings arestas de @p i, incluindo o próprio @p i. */
        std::vector<std::size_t> ringVertices(const std::vector<std::vector<std::size_t>> &neighbors,
                                              std::size_t i, int rings)
        {
            std::vector<std::size_t> ring{i};
            std::vector<bool> seen(neighbors.size(), false);
            seen[i] = true;

            std::size_t begin = 0;
            for (int r = 0; r < rings; ++r)
            {
                const std::size_t end = ring.size();
                for (std::size_t k = begin; k < end; ++k)
                    for (std::size_t j : neighbors[ring[k]])
                        if (!seen[j])
                        {
                            seen[j] = true;
                            ring.push_back(j);
                        }
                begin = end;
            }
            return ring;
        }

        /**
         * @brief K e H pelo ajuste de quádrica em todos os vértices.
         *
         * As coordenadas locais são divididas pela distância média s dos pontos ao vértice
         * para melhorar o condicionamento das equações normais; as derivadas voltam à escala
         * original por h_x = H_X e h_xx = H_XX / s.
         */
        std::vector<double> quadricFit(const Mesh3d &mesh, Quantity quantity)
        {
            const auto &V = mesh.vertices();
            const auto normal = vertexNormals(mesh);
            const auto neighbors = vertexNeighbors(mesh);
            const auto boundary = boundaryVertices(mesh);

            std::vector<double> result(V.size(), NaN);
            for (std::size_t i = 0; i < V.size(); ++i)
            {
                if (boundary[i])
                    continue;

                const auto ring = ringVertices(neighbors, i, QuadricRings);
                if (ring.size() < 6)
                    continue;

                Vec3d t1, t2;
                tangentBasis(normal[i], t1, t2);

                double scale = 0.0;
                for (std::size_t j : ring)
                    scale += (V[j] - V[i]).norm();
                scale /= static_cast<double>(ring.size() - 1);

                // Equações normais (Φᵀ Φ) c = Φᵀ z, com Φ = (1, x, y, x²/2, xy, y²/2)
                std::array<std::array<double, 6>, 6> A{};
                std::array<double, 6> b{};
                for (std::size_t j : ring)
                {
                    const Vec3d d = (V[j] - V[i]) * (1.0 / scale);
                    const double x = d.dot(t1), y = d.dot(t2), z = d.dot(normal[i]);
                    const std::array<double, 6> phi = {1.0, x, y, 0.5 * x * x, x * y, 0.5 * y * y};
                    for (int r = 0; r < 6; ++r)
                    {
                        for (int c = 0; c < 6; ++c)
                            A[r][c] += phi[r] * phi[c];
                        b[r] += phi[r] * z;
                    }
                }

                std::array<double, 6> c{};
                if (!solve(A, b, c))
                    continue;

                const double hx = c[1], hy = c[2];
                const double hxx = c[3] / scale, hxy = c[4] / scale, hyy = c[5] / scale;
                const double w = 1.0 + hx * hx + hy * hy;

                if (quantity == Quantity::Gaussian)
                    result[i] = (hxx * hyy - hxy * hxy) / (w * w);
                else
                    result[i] = -((1.0 + hy * hy) * hxx - 2.0 * hx * hy * hxy + (1.0 + hx * hx) * hyy) /
                                (2.0 * std::pow(w, 1.5));
            }
            return result;
        }

        /**
         * @brief Normais de vértice com os pesos de Max (1999), usadas por Rusinkiewicz (2004).
         *
         * Cada face contribui com (e1 × e2) / (|e1|² |e2|²), sendo e1 e e2 as arestas que saem
         * do vértice. É exata quando os vértices vizinhos estão sobre uma esfera.
         */
        std::vector<Vec3d> maxVertexNormals(const Mesh3d &mesh)
        {
            const auto &V = mesh.vertices();
            std::vector<Vec3d> normals(V.size(), Vec3d{0.0, 0.0, 0.0});
            for (const auto &f : mesh.faces())
                for (int k = 0; k < 3; ++k)
                {
                    const auto i = f.indices[k];
                    const Vec3d e1 = V[f.indices[(k + 1) % 3]] - V[i];
                    const Vec3d e2 = V[f.indices[(k + 2) % 3]] - V[i];
                    const double l = e1.sqrNorm() * e2.sqrNorm();
                    if (l > 0.0)
                        normals[i] += e1.cross(e2) * (1.0 / l);
                }
            for (auto &n : normals)
                if (n.sqrNorm() > 0.0)
                    n = n.normalized();
            return normals;
        }

        /** @brief K e H pelo tensor de curvatura de Rusinkiewicz em todos os vértices. */
        std::vector<double> curvatureTensor(const Mesh3d &mesh, Quantity quantity)
        {
            const auto &V = mesh.vertices();
            const auto normal = maxVertexNormals(mesh);
            const auto cornerArea = mixedVoronoiCornerAreas(mesh);
            const auto boundary = boundaryVertices(mesh);

            // Referencial tangente (u, v) de cada vértice
            std::vector<Vec3d> u(V.size()), v(V.size());
            for (std::size_t i = 0; i < V.size(); ++i)
                tangentBasis(normal[i], u[i], v[i]);

            // Tensor acumulado no referencial do vértice: [ku kuv; kuv kv] e soma dos pesos
            std::vector<std::array<double, 3>> tensor(V.size(), {0.0, 0.0, 0.0});
            std::vector<double> weight(V.size(), 0.0);

            for (std::size_t fi = 0; fi < mesh.faceCount(); ++fi)
            {
                const auto &idx = mesh.faces()[fi].indices;
                const Vec3d faceCross = (V[idx[1]] - V[idx[0]]).cross(V[idx[2]] - V[idx[0]]);
                if (faceCross.sqrNorm() < 1e-30)
                    continue;
                const Vec3d nf = faceCross.normalized();

                // Referencial (t, b) no plano da face
                const Vec3d t = (V[idx[2]] - V[idx[1]]).normalized();
                const Vec3d b = nf.cross(t);

                // Mínimos quadrados para (ku, kuv, kv): cada aresta e (oposta ao canto k,
                // de idx[k+1] para idx[k+2]) dá as equações II·(e·t, e·b) = (Δn·t, Δn·b)
                std::array<std::array<double, 3>, 3> A{};
                std::array<double, 3> rhs{};
                for (int k = 0; k < 3; ++k)
                {
                    const auto p = idx[(k + 1) % 3], q = idx[(k + 2) % 3];
                    const Vec3d e = V[q] - V[p];
                    const Vec3d dn = normal[q] - normal[p];
                    const double et = e.dot(t), eb = e.dot(b);

                    const std::array<double, 3> row1 = {et, eb, 0.0};
                    const std::array<double, 3> row2 = {0.0, et, eb};
                    for (int r = 0; r < 3; ++r)
                    {
                        for (int c = 0; c < 3; ++c)
                            A[r][c] += row1[r] * row1[c] + row2[r] * row2[c];
                        rhs[r] += row1[r] * dn.dot(t) + row2[r] * dn.dot(b);
                    }
                }

                std::array<double, 3> II{};
                if (!solve(A, rhs, II))
                    continue;
                const double ku = II[0], kuv = II[1], kv = II[2];

                // Leva o tensor da face para o referencial de cada vértice: gira (u_i, v_i)
                // para o plano da face e reescreve II nessa base
                for (int k = 0; k < 3; ++k)
                {
                    const auto i = idx[k];
                    const Vec3d ru = rotateToPlane(u[i], normal[i], nf);
                    const Vec3d rv = rotateToPlane(v[i], normal[i], nf);
                    const double a1 = ru.dot(t), a2 = ru.dot(b);
                    const double b1 = rv.dot(t), b2 = rv.dot(b);

                    const double w = cornerArea[fi][k];
                    tensor[i][0] += w * (ku * a1 * a1 + 2.0 * kuv * a1 * a2 + kv * a2 * a2);
                    tensor[i][1] += w * (ku * a1 * b1 + kuv * (a1 * b2 + a2 * b1) + kv * a2 * b2);
                    tensor[i][2] += w * (ku * b1 * b1 + 2.0 * kuv * b1 * b2 + kv * b2 * b2);
                    weight[i] += w;
                }
            }

            std::vector<double> result(V.size(), NaN);
            for (std::size_t i = 0; i < V.size(); ++i)
            {
                if (boundary[i] || weight[i] <= 0.0)
                    continue;
                const double ku = tensor[i][0] / weight[i];
                const double kuv = tensor[i][1] / weight[i];
                const double kv = tensor[i][2] / weight[i];
                result[i] = quantity == Quantity::Gaussian ? ku * kv - kuv * kuv : 0.5 * (ku + kv);
            }
            return result;
        }
    }

    const char *quantityName(Quantity q)
    {
        return q == Quantity::Gaussian ? "K" : "H";
    }

    std::vector<double> gaussianAngleDefect(const Mesh3d &mesh)
    {
        const auto &V = mesh.vertices();

        // Σ θ_{i,f}: soma dos ângulos internos do vértice i nas faces incidentes
        std::vector<double> angleSum(V.size(), 0.0);
        for (const auto &f : mesh.faces())
            for (int k = 0; k < 3; ++k)
            {
                const auto i = f.indices[k];
                const auto j = f.indices[(k + 1) % 3];
                const auto l = f.indices[(k + 2) % 3];
                angleSum[i] += cornerAngle(V[i], V[j], V[l]);
            }

        const auto area = mixedVoronoiAreas(mesh);
        const auto boundary = boundaryVertices(mesh);

        std::vector<double> K(V.size());
        for (std::size_t i = 0; i < V.size(); ++i)
            K[i] = boundary[i] ? NaN : (2.0 * std::numbers::pi - angleSum[i]) / area[i];

        return K;
    }

    std::vector<double> meanCotangentLaplacian(const Mesh3d &mesh)
    {
        const auto &V = mesh.vertices();
        std::vector<Vec3d> laplacian(V.size(), Vec3d{0.0, 0.0, 0.0});

        // O canto c de cada triângulo contribui com cot(θ_c) para a aresta oposta (i, j);
        // somando os dois triângulos que compartilham a aresta obtém-se (cot α + cot β).
        for (const auto &f : mesh.faces())
            for (int k = 0; k < 3; ++k)
            {
                const auto c = f.indices[k];
                const auto i = f.indices[(k + 1) % 3];
                const auto j = f.indices[(k + 2) % 3];

                const double w = cornerCotangent(V[c], V[i], V[j]);
                laplacian[i] += (V[j] - V[i]) * w;
                laplacian[j] += (V[i] - V[j]) * w;
            }

        const auto area = mixedVoronoiAreas(mesh);
        const auto normal = vertexNormals(mesh);
        const auto boundary = boundaryVertices(mesh);

        std::vector<double> H(V.size());
        for (std::size_t i = 0; i < V.size(); ++i)
        {
            if (boundary[i])
            {
                H[i] = NaN;
                continue;
            }

            const Vec3d lx = laplacian[i] * (1.0 / (2.0 * area[i]));
            const double sign = lx.dot(normal[i]) > 0.0 ? -1.0 : 1.0;
            H[i] = sign * 0.5 * lx.norm();
        }

        return H;
    }

    std::vector<double> meanDihedralAngle(const Mesh3d &mesh)
    {
        const auto &V = mesh.vertices();
        const auto &F = mesh.faces();

        std::vector<Vec3d> faceNormal(F.size(), Vec3d{0.0, 0.0, 0.0});
        for (std::size_t f = 0; f < F.size(); ++f)
        {
            const auto &idx = F[f].indices;
            const Vec3d n = (V[idx[1]] - V[idx[0]]).cross(V[idx[2]] - V[idx[0]]);
            if (n.sqrNorm() > 0.0)
                faceNormal[f] = n.normalized();
        }

        // Aresta orientada (a, b) -> face que a percorre nesse sentido
        std::map<std::pair<std::size_t, std::size_t>, std::size_t> faceOf;
        for (std::size_t f = 0; f < F.size(); ++f)
            for (int k = 0; k < 3; ++k)
                faceOf[{F[f].indices[k], F[f].indices[(k + 1) % 3]}] = f;

        std::vector<double> sum(V.size(), 0.0);
        for (const auto &[edge, f1] : faceOf)
        {
            const auto [a, b] = edge;
            if (a > b)
                continue; // cada aresta interior uma vez
            const auto twin = faceOf.find({b, a});
            if (twin == faceOf.end())
                continue;

            // θ com sinal: (n1 × n2)·ê > 0 em aresta convexa, com ê no sentido de f1
            const Vec3d e = V[b] - V[a];
            const double length = e.norm();
            const Vec3d &n1 = faceNormal[f1];
            const Vec3d &n2 = faceNormal[twin->second];
            const double theta = std::atan2(n1.cross(n2).dot(e) / length, n1.dot(n2));

            sum[a] += length * theta;
            sum[b] += length * theta;
        }

        const auto area = mixedVoronoiAreas(mesh);
        const auto boundary = boundaryVertices(mesh);

        std::vector<double> H(V.size());
        for (std::size_t i = 0; i < V.size(); ++i)
            H[i] = boundary[i] ? NaN : sum[i] / (4.0 * area[i]);
        return H;
    }

    std::vector<double> gaussianQuadricFit(const Mesh3d &mesh)
    {
        return quadricFit(mesh, Quantity::Gaussian);
    }

    std::vector<double> meanQuadricFit(const Mesh3d &mesh)
    {
        return quadricFit(mesh, Quantity::Mean);
    }

    std::vector<double> gaussianCurvatureTensor(const Mesh3d &mesh)
    {
        return curvatureTensor(mesh, Quantity::Gaussian);
    }

    std::vector<double> meanCurvatureTensor(const Mesh3d &mesh)
    {
        return curvatureTensor(mesh, Quantity::Mean);
    }

    const std::vector<Estimator> &allEstimators()
    {
        static const std::vector<Estimator> estimators = {
            {"deficit_angular", Quantity::Gaussian, gaussianAngleDefect},
            {"quadrica_K", Quantity::Gaussian, gaussianQuadricFit},
            {"tensor_K", Quantity::Gaussian, gaussianCurvatureTensor},
            {"laplaciano_cotangente", Quantity::Mean, meanCotangentLaplacian},
            {"angulo_diedral", Quantity::Mean, meanDihedralAngle},
            {"quadrica_H", Quantity::Mean, meanQuadricFit},
            {"tensor_H", Quantity::Mean, meanCurvatureTensor},
        };
        return estimators;
    }

} // namespace curvature
