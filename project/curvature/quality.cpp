#include "quality.hpp"

#include "mesh_utils.hpp"

#include <algorithm>
#include <limits>
#include <numbers>

namespace curvature
{
    std::vector<VertexQuality> vertexQuality(const Mesh3d &mesh)
    {
        const auto &V = mesh.vertices();
        const double toDegrees = 180.0 / std::numbers::pi;
        const double inf = std::numeric_limits<double>::infinity();

        std::vector<VertexQuality> q(V.size());
        std::vector<double> shortest(V.size(), inf), longest(V.size(), 0.0);
        for (auto &v : q)
            v.minAngle = inf;

        for (const auto &f : mesh.faces())
        {
            const std::size_t idx[3] = {f.indices[0], f.indices[1], f.indices[2]};

            double angle[3], edge[3];
            for (int k = 0; k < 3; ++k)
            {
                angle[k] = cornerAngle(V[idx[k]], V[idx[(k + 1) % 3]], V[idx[(k + 2) % 3]]) * toDegrees;
                edge[k] = (V[idx[(k + 1) % 3]] - V[idx[k]]).norm();
            }

            const double faceMin = std::min({angle[0], angle[1], angle[2]});
            const double faceMax = std::max({angle[0], angle[1], angle[2]});

            for (int k = 0; k < 3; ++k)
            {
                VertexQuality &v = q[idx[k]];
                v.minAngle = std::min(v.minAngle, faceMin);
                v.maxAngle = std::max(v.maxAngle, faceMax);
                v.valence += 1;

                // As duas arestas que saem deste vértice no triângulo
                const double e1 = edge[k];
                const double e2 = edge[(k + 2) % 3];
                shortest[idx[k]] = std::min({shortest[idx[k]], e1, e2});
                longest[idx[k]] = std::max({longest[idx[k]], e1, e2});
            }
        }

        for (std::size_t i = 0; i < V.size(); ++i)
            q[i].sizeVariation = longest[i] / shortest[i];

        return q;
    }

} // namespace curvature
