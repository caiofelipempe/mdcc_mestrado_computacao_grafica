#include "quality.hpp"

#include "mesh_utils.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <random>
#include <set>
#include <utility>

namespace curvature
{
    double radiusRatio(const Vec3d &a, const Vec3d &b, const Vec3d &c)
    {
        // r_in = A / s (s = semiperímetro) e r_circ = ℓ1 ℓ2 ℓ3 / (4A),
        // então q = 2 r_in / r_circ = 8 A² / (s ℓ1 ℓ2 ℓ3)
        const double l1 = (b - c).norm(), l2 = (c - a).norm(), l3 = (a - b).norm();
        const double area = triangleArea(a, b, c);
        const double s = 0.5 * (l1 + l2 + l3);
        const double denominator = s * l1 * l2 * l3;
        return denominator > 0.0 ? 8.0 * area * area / denominator : 0.0;
    }

    double shapeQuality(const Vec3d &a, const Vec3d &b, const Vec3d &c)
    {
        const double sumSquares = (b - c).sqrNorm() + (c - a).sqrNorm() + (a - b).sqrNorm();
        return sumSquares > 0.0 ? 4.0 * std::sqrt(3.0) * triangleArea(a, b, c) / sumSquares : 0.0;
    }

    std::vector<VertexQuality> vertexQuality(const Mesh3d &mesh)
    {
        const auto &V = mesh.vertices();
        const double toDegrees = 180.0 / std::numbers::pi;
        const double inf = std::numeric_limits<double>::infinity();

        std::vector<VertexQuality> q(V.size());
        for (auto &v : q)
            v.minAngle = v.radiusRatioMin = v.shapeMin = inf;

        std::vector<double> smallestArea(V.size(), inf), largestArea(V.size(), 0.0);
        std::vector<int> faceCount(V.size(), 0);

        for (const auto &f : mesh.faces())
        {
            const auto [i0, i1, i2] = f.indices;
            const Vec3d &a = V[i0], &b = V[i1], &c = V[i2];

            const double angles[3] = {cornerAngle(a, b, c) * toDegrees, cornerAngle(b, c, a) * toDegrees,
                                      cornerAngle(c, a, b) * toDegrees};
            const double faceMin = std::min({angles[0], angles[1], angles[2]});
            const double faceMax = std::max({angles[0], angles[1], angles[2]});
            const double faceQ = radiusRatio(a, b, c);
            const double faceShape = shapeQuality(a, b, c);
            const double area = triangleArea(a, b, c);

            for (std::size_t i : f.indices)
            {
                VertexQuality &v = q[i];
                v.minAngle = std::min(v.minAngle, faceMin);
                v.maxAngle = std::max(v.maxAngle, faceMax);
                v.radiusRatioMin = std::min(v.radiusRatioMin, faceQ);
                v.shapeMin = std::min(v.shapeMin, faceShape);
                v.radiusRatioMean += faceQ; // dividido pelo número de faces abaixo
                v.shapeMean += faceShape;
                smallestArea[i] = std::min(smallestArea[i], area);
                largestArea[i] = std::max(largestArea[i], area);
                ++faceCount[i];
            }
        }

        // Valência = número de vizinhos = número de arestas que tocam o vértice
        std::set<std::pair<std::size_t, std::size_t>> edges;
        for (const auto &f : mesh.faces())
            for (int k = 0; k < 3; ++k)
                edges.insert(std::minmax(f.indices[k], f.indices[(k + 1) % 3]));
        for (const auto &[a, b] : edges)
        {
            ++q[a].valence;
            ++q[b].valence;
        }

        for (std::size_t i = 0; i < V.size(); ++i)
        {
            if (faceCount[i] > 0)
            {
                q[i].radiusRatioMean /= faceCount[i];
                q[i].shapeMean /= faceCount[i];
            }
            q[i].areaVariation = smallestArea[i] > 0.0 ? largestArea[i] / smallestArea[i] : inf;
            q[i].valenceDeviation = std::abs(q[i].valence - 6);
        }

        return q;
    }

    std::vector<double> neighborhoodStability(const Mesh3d &mesh,
                                              std::vector<double> (*estimator)(const Mesh3d &),
                                              std::uint32_t seed, double epsilon)
    {
        // Direção uniforme na esfera: vetor gaussiano normalizado
        std::mt19937 rng(seed);
        std::normal_distribution<double> gaussian(0.0, 1.0);
        const double step = epsilon * meanEdgeLength(mesh);

        Mesh3d perturbed = mesh;
        for (auto &p : perturbed.vertices())
        {
            const Vec3d direction{gaussian(rng), gaussian(rng), gaussian(rng)};
            p = p + direction.normalized() * step;
        }

        const auto original = estimator(mesh);
        const auto moved = estimator(perturbed);

        std::vector<double> variation(original.size());
        for (std::size_t i = 0; i < variation.size(); ++i)
            variation[i] = std::abs(moved[i] - original[i]);
        return variation;
    }

} // namespace curvature
