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
//
// Cena gravada (para malhas grandes que não mudam a cada quadro):
//   DrawerVulkan m_scene;              // membro do app
//   m_scene.clear(); m_scene.rast...   // só quando a malha muda
//   drawer.draw(m_scene);              // todo quadro, em onRender
// O renderer guarda os vértices de m_scene na GPU e só os copia de novo
// quando m_scene muda. Girar a câmera não copia nada.
class DrawerVulkan
{
    friend class RendererGlfwVulkan;

public:
    DrawerVulkan();
    DrawerVulkan(const DrawerVulkan &) = delete;
    DrawerVulkan &operator=(const DrawerVulkan &) = delete;

    // Desenha neste quadro tudo o que foi gravado em `scene`. `scene` precisa
    // continuar existindo até o fim do quadro.
    void draw(const DrawerVulkan &scene);

    // Apaga o que foi gravado (para gravar de novo)
    void clear();

    bool empty() const { return m_commands.empty(); }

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

    // Triângulos com uma cor por vértice (3 cores por triângulo), ex.: mapa de curvatura
    void rastColoredFaces(const geometry::Vec3f *points,
                          const Color *colors,
                          std::size_t count);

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
        float color[4];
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
        float size; // largura da linha ou tamanho do ponto
    };

    void addVertex(const geometry::Vec3f &position, const geometry::Vec3f &normal, const Color &color);
    void addCommand(Primitive primitive, std::size_t firstVertex, float size);

    // Lifecycle — só o renderer chama
    void frameBegin();

    std::vector<Vertex> m_vertices;
    std::vector<DrawCommand> m_commands;
    std::vector<const DrawerVulkan *> m_scenes; // cenas gravadas pedidas com draw()

    std::uint64_t m_id;          // identifica o drawer no cache de buffers do renderer
    std::uint64_t m_version = 0; // muda a cada alteração: o renderer recopia quando muda
};
