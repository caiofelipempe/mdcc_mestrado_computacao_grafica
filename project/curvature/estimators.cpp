#include "estimators.hpp"

#include "mesh_utils.hpp"

#include <cmath>
#include <limits>
#include <numbers>

namespace curvature
{
    namespace
    {
        constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
    }

    const char *quantityName(Quantity q)
    {
        return q == Quantity::Gaussian ? "K" : "H";
    }

    std::vector<double> gaussianAngleDefect(const Mesh3d &mesh)
    {
        const auto &V = mesh.vertices();

        // Soma dos ângulos de cada vértice em todas as faces vizinhas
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

        // Cada canto k de um triângulo contribui com cot(θ_k) para a aresta oposta (i, j).
        // Somando os dois triângulos da aresta: (cot α + cot β).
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

    const std::vector<Estimator> &allEstimators()
    {
        static const std::vector<Estimator> estimators = {
            {"deficit_angular", Quantity::Gaussian, gaussianAngleDefect},
            {"laplaciano_cotangente", Quantity::Mean, meanCotangentLaplacian},
            // TODO (E2): estimador por ajuste local (quádrica / tensor de curvatura)
        };
        return estimators;
    }

} // namespace curvature
