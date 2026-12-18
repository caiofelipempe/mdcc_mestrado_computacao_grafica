#pragma once

#include "color.hpp"
#include "algebric_vector.hpp"
#include "mesh.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

class RendererGlfwVulkan;

// O Drawer não fala com o Vulkan diretamente: ele só junta, durante o quadro,
// todos os vértices numa lista e anota "comandos de desenho". No fim do quadro
// o RendererGlfwVulkan copia os vértices para a GPU e grava os comandos.
class DrawerVulkan
{
    friend class RendererGlfwVulkan;

public:
    void rastFaces(const geometry::Vec3f *points,
                   std::size_t count,
                   const Color &color);

    void rastLines(const geometry::Vec3f *points,
                   std::size_t count,
                   const Color &color,
                   float width);

    void rastVertices(const geometry::Vec3f *points,
                      std::size_t count,
                      const Color &color,
                      float size);

    void rastMeshes(const geometry::Mesh3f *meshes,
                    std::size_t count,
                    const Color &faceColor,
                    const Color &edgeColor,
                    const Color &vertexColor);

private:
    // Formato do vértice na GPU (igual aos "in" do basic.vert)
    struct Vertex
    {
        float position[3];
        float normal[3];
    };

    enum class Primitive
    {
        Triangles,
        Lines,
        Points
    };

    struct DrawCommand
    {
        Primitive primitive;
        std::uint32_t firstVertex;
        std::uint32_t vertexCount;
        Color color;
        float size; // largura da linha ou tamanho do ponto
    };

    void addVertex(const geometry::Vec3f &position, const geometry::Vec3f &normal);
    void addCommand(Primitive primitive, std::size_t firstVertex, const Color &color, float size);

    // Lifecycle — só o renderer chama
    void frameBegin();

    std::vector<Vertex> m_vertices;
    std::vector<DrawCommand> m_commands;
};
