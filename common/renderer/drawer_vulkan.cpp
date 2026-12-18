#include "drawer_vulkan.hpp"

using namespace geometry;

namespace
{

    /** @brief Normal unitária do triângulo (a, b, c) pela regra da mão direita; false se degenerado. */
    inline bool computeNormal(const Vec3f &a, const Vec3f &b, const Vec3f &c,
                              Vec3f &out)
    {
        const Vec3f n = (b - a).cross(c - a);
        if (n.sqrNorm() < 1e-20f)
            return false;
        out = n.normalized();
        return true;
    }

    const Vec3f noNormal{0.0f, 0.0f, 0.0f}; ///< Normal de linhas e pontos, que são desenhados sem iluminação.

} // namespace

// ─────────────────────────────────────────────────────────────────────
//  Cena gravada
// ─────────────────────────────────────────────────────────────────────
DrawerVulkan::DrawerVulkan()
{
    static std::uint64_t nextId = 1;
    m_id = nextId++;
}

void DrawerVulkan::draw(const DrawerVulkan &scene)
{
    if (!scene.empty())
        m_scenes.push_back(&scene);
}

void DrawerVulkan::clear()
{
    m_vertices.clear();
    m_commands.clear();
    m_scenes.clear();
    ++m_version;
}

// ─────────────────────────────────────────────────────────────────────
//  Auxiliares
// ─────────────────────────────────────────────────────────────────────
void DrawerVulkan::addVertex(const Vec3f &position, const Vec3f &normal, const Color &color)
{
    m_vertices.push_back({
        {position[0], position[1], position[2]},
        {normal[0], normal[1], normal[2]},
        {color.r, color.g, color.b, color.a},
    });
}

/** @brief Registra um comando com todos os vértices adicionados desde @p firstVertex. */
void DrawerVulkan::addCommand(Primitive primitive, std::size_t firstVertex, float size)
{
    const std::size_t count = m_vertices.size() - firstVertex;
    if (count == 0)
        return;

    ++m_version;
    m_commands.push_back({
        primitive,
        static_cast<std::uint32_t>(firstVertex),
        static_cast<std::uint32_t>(count),
        size,
    });
}

// ─────────────────────────────────────────────────────────────────────
//  Raster
// ─────────────────────────────────────────────────────────────────────
void DrawerVulkan::rastVertices(const Vec3f *points, std::size_t count,
                                const Color &color, float size)
{
    if (!points || count == 0 || color.a <= 0.0f)
        return;

    const std::size_t first = m_vertices.size();
    for (std::size_t i = 0; i < count; ++i)
        addVertex(points[i], noNormal, color);

    addCommand(Primitive::Points, first, size);
}

void DrawerVulkan::rastLines(const Vec3f *points, std::size_t count,
                             const Color &color, float width)
{
    if (!points || count == 0 || color.a <= 0.0f)
        return;

    const std::size_t first = m_vertices.size();
    for (std::size_t i = 0; i < count * 2; ++i)
        addVertex(points[i], noNormal, color);

    addCommand(Primitive::Lines, first, width);
}

void DrawerVulkan::rastFaces(const Vec3f *points, std::size_t count,
                             const Color &color)
{
    if (!points || count == 0 || color.a <= 0.0f)
        return;

    const std::size_t first = m_vertices.size();
    for (std::size_t i = 0; i < count * 3; i += 3)
    {
        const Vec3f &a = points[i + 0];
        const Vec3f &b = points[i + 1];
        const Vec3f &c = points[i + 2];

        Vec3f n;
        if (!computeNormal(a, b, c, n))
            continue;

        addVertex(a, n, color);
        addVertex(b, n, color);
        addVertex(c, n, color);
    }

    addCommand(Primitive::Triangles, first, 1.0f);
}

void DrawerVulkan::rastColoredFaces(const Vec3f *points, const Color *colors,
                                    std::size_t count)
{
    if (!points || !colors || count == 0)
        return;

    const std::size_t first = m_vertices.size();
    for (std::size_t i = 0; i < count * 3; i += 3)
    {
        Vec3f n;
        if (!computeNormal(points[i], points[i + 1], points[i + 2], n))
            continue;

        addVertex(points[i + 0], n, colors[i + 0]);
        addVertex(points[i + 1], n, colors[i + 1]);
        addVertex(points[i + 2], n, colors[i + 2]);
    }

    addCommand(Primitive::Triangles, first, 1.0f);
}

void DrawerVulkan::rastMeshes(const Mesh3f *meshes, std::size_t count,
                              const Color &faceColor,
                              const Color &edgeColor,
                              const Color &vertexColor)
{
    if (!meshes || count == 0)
        return;

    for (std::size_t m = 0; m < count; ++m)
    {
        const auto &V = meshes[m].vertices();
        const auto &E = meshes[m].edges();
        const auto &F = meshes[m].faces();

        if (V.empty())
            continue;

        // ── Faces ────────────────────────────────────────────────────
        if (faceColor.a > 0.0f && !F.empty())
        {
            const std::size_t first = m_vertices.size();

            for (const auto &f : F)
            {
                const Vec3f &a = V[f.indices[0]];
                const Vec3f &b = V[f.indices[1]];
                const Vec3f &c = V[f.indices[2]];

                // Usa a lightNormal da face; se for zero, calcula pelo winding
                Vec3f n;
                if (f.lightNormal.sqrNorm() > 1e-20f)
                    n = f.lightNormal.normalized();
                else if (!computeNormal(a, b, c, n))
                    continue;

                addVertex(a, n, faceColor);
                addVertex(b, n, faceColor);
                addVertex(c, n, faceColor);
            }

            addCommand(Primitive::Triangles, first, 1.0f);
        }

        // ── Arestas ──────────────────────────────────────────────────
        if (edgeColor.a > 0.0f && !E.empty())
        {
            const std::size_t first = m_vertices.size();

            for (const auto &e : E)
            {
                addVertex(V[e.v1], noNormal, edgeColor);
                addVertex(V[e.v2], noNormal, edgeColor);
            }

            addCommand(Primitive::Lines, first, 1.0f);
        }

        // ── Vértices ─────────────────────────────────────────────────
        if (vertexColor.a > 0.0f)
        {
            rastVertices(V.data(), V.size(), vertexColor, 5.0f);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────
//  Lifecycle — só o renderer chama (via friend)
// ─────────────────────────────────────────────────────────────────────
void DrawerVulkan::frameBegin()
{
    clear();
}
