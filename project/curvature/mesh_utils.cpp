#include "mesh_utils.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <utility>

namespace curvature
{
    double cornerAngle(const Vec3d &at, const Vec3d &b, const Vec3d &c)
    {
        const Vec3d u = b - at;
        const Vec3d v = c - at;
        // atan2(|u x v|, u . v) é mais estável que acos para ângulos pequenos
        return std::atan2(u.cross(v).norm(), u.dot(v));
    }

    double cornerCotangent(const Vec3d &at, const Vec3d &b, const Vec3d &c)
    {
        const Vec3d u = b - at;
        const Vec3d v = c - at;
        return u.dot(v) / u.cross(v).norm();
    }

    double triangleArea(const Vec3d &a, const Vec3d &b, const Vec3d &c)
    {
        return 0.5 * (b - a).cross(c - a).norm();
    }

    std::vector<bool> boundaryVertices(const Mesh3d &mesh)
    {
        // Conta quantas faces usam cada aresta
        std::map<std::pair<std::size_t, std::size_t>, int> facesPerEdge;
        for (const auto &f : mesh.faces())
            for (int k = 0; k < 3; ++k)
                ++facesPerEdge[std::minmax(f.indices[k], f.indices[(k + 1) % 3])];

        std::vector<bool> boundary(mesh.vertexCount(), false);
        for (const auto &[edge, count] : facesPerEdge)
            if (count == 1)
                boundary[edge.first] = boundary[edge.second] = true;

        return boundary;
    }

    double meanEdgeLength(const Mesh3d &mesh)
    {
        const auto &V = mesh.vertices();
        double sum = 0.0;
        int count = 0;

        for (const auto &f : mesh.faces())
            for (int k = 0; k < 3; ++k)
            {
                sum += (V[f.indices[(k + 1) % 3]] - V[f.indices[k]]).norm();
                ++count;
            }

        // Arestas internas são contadas duas vezes, mas isso quase não muda a média
        return count > 0 ? sum / count : 0.0;
    }

    std::vector<Vec3d> vertexNormals(const Mesh3d &mesh)
    {
        const auto &V = mesh.vertices();
        std::vector<Vec3d> normals(V.size(), Vec3d{0.0, 0.0, 0.0});

        for (const auto &f : mesh.faces())
        {
            const auto [a, b, c] = f.indices;
            // O produto vetorial tem módulo 2 * área: já é a ponderação por área
            const Vec3d n = (V[b] - V[a]).cross(V[c] - V[a]);
            normals[a] += n;
            normals[b] += n;
            normals[c] += n;
        }

        for (auto &n : normals)
            if (n.sqrNorm() > 0.0)
                n = n.normalized();

        return normals;
    }

    std::vector<double> mixedVoronoiAreas(const Mesh3d &mesh)
    {
        std::vector<double> area(mesh.vertexCount(), 0.0);
        const auto corner = mixedVoronoiCornerAreas(mesh);
        for (std::size_t f = 0; f < mesh.faceCount(); ++f)
            for (int k = 0; k < 3; ++k)
                area[mesh.faces()[f].indices[k]] += corner[f][k];
        return area;
    }

    std::vector<std::array<double, 3>> mixedVoronoiCornerAreas(const Mesh3d &mesh)
    {
        const auto &V = mesh.vertices();
        std::vector<std::array<double, 3>> area(mesh.faceCount());
        const double rightAngle = std::numbers::pi / 2.0;

        for (std::size_t fi = 0; fi < mesh.faceCount(); ++fi)
        {
            const auto &f = mesh.faces()[fi];
            const std::size_t idx[3] = {f.indices[0], f.indices[1], f.indices[2]};
            const Vec3d p[3] = {V[idx[0]], V[idx[1]], V[idx[2]]};

            double angle[3];
            for (int k = 0; k < 3; ++k)
                angle[k] = cornerAngle(p[k], p[(k + 1) % 3], p[(k + 2) % 3]);

            const bool obtuse = angle[0] > rightAngle || angle[1] > rightAngle || angle[2] > rightAngle;
            const double faceArea = triangleArea(p[0], p[1], p[2]);

            for (int k = 0; k < 3; ++k)
            {
                const Vec3d &P = p[k];
                const Vec3d &Q = p[(k + 1) % 3];
                const Vec3d &R = p[(k + 2) % 3];

                if (!obtuse)
                {
                    // Região de Voronoi: (|PR|² cot Q + |PQ|² cot R) / 8
                    const double cotQ = cornerCotangent(Q, R, P);
                    const double cotR = cornerCotangent(R, P, Q);
                    area[fi][k] = ((R - P).sqrNorm() * cotQ + (Q - P).sqrNorm() * cotR) / 8.0;
                }
                else if (angle[k] > rightAngle)
                {
                    area[fi][k] = faceArea / 2.0; // vértice do ângulo obtuso
                }
                else
                {
                    area[fi][k] = faceArea / 4.0;
                }
            }
        }

        return area;
    }

    std::vector<std::vector<std::size_t>> vertexNeighbors(const Mesh3d &mesh)
    {
        std::vector<std::vector<std::size_t>> neighbors(mesh.vertexCount());
        for (const auto &f : mesh.faces())
            for (int k = 0; k < 3; ++k)
            {
                neighbors[f.indices[k]].push_back(f.indices[(k + 1) % 3]);
                neighbors[f.indices[k]].push_back(f.indices[(k + 2) % 3]);
            }

        for (auto &n : neighbors)
        {
            std::ranges::sort(n);
            n.erase(std::unique(n.begin(), n.end()), n.end());
        }
        return neighbors;
    }

    int eulerCharacteristic(const Mesh3d &mesh)
    {
        std::vector<std::pair<std::size_t, std::size_t>> edges;
        for (const auto &f : mesh.faces())
            for (int k = 0; k < 3; ++k)
                edges.push_back(std::minmax(f.indices[k], f.indices[(k + 1) % 3]));

        std::ranges::sort(edges);
        const auto edgeCount = std::unique(edges.begin(), edges.end()) - edges.begin();

        return static_cast<int>(mesh.vertexCount()) - static_cast<int>(edgeCount) +
               static_cast<int>(mesh.faceCount());
    }

} // namespace curvature
