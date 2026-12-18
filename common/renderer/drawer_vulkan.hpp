#pragma once

/**
 * @file drawer_vulkan.hpp
 * @brief Acumulador de vértices e comandos de desenho consumido pelo RendererGlfwVulkan.
 */

#include "color.hpp"
#include "algebric_vector.hpp"
#include "mesh.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

class RendererGlfwVulkan;

/**
 * @brief Lista de vértices e comandos de desenho, sem chamadas Vulkan.
 *
 * As funções rast* acrescentam vértices a um único array e registram um comando
 * (primitiva, intervalo de vértices, espessura). No fim do quadro o RendererGlfwVulkan
 * copia o array para um buffer de vértices e grava um vkCmdDraw por comando.
 *
 * Um DrawerVulkan também pode ser uma cena gravada, mantida entre quadros e
 * desenhada com draw(). O renderer guarda um buffer por drawer, identificado por
 * m_id, e só recopia os vértices quando m_version muda.
 *
 * @code
 * m_scene.clear(); m_scene.rastFaces(...); // quando a geometria muda
 * drawer.draw(m_scene);                    // a cada quadro, em onRender
 * @endcode
 */
class DrawerVulkan
{
    friend class RendererGlfwVulkan;

public:
    /** @brief Cria um drawer vazio com identificador único. */
    DrawerVulkan();
    DrawerVulkan(const DrawerVulkan &) = delete;
    DrawerVulkan &operator=(const DrawerVulkan &) = delete;

    /**
     * @brief Desenha neste quadro o conteúdo de uma cena gravada.
     * @param scene Cena que deve continuar existindo até o fim do quadro.
     */
    void draw(const DrawerVulkan &scene);

    /** @brief Remove vértices, comandos e cenas referenciadas e incrementa a versão. */
    void clear();

    /** @brief true se não há comandos de desenho. */
    bool empty() const { return m_commands.empty(); }

    /**
     * @brief Triângulos de cor única, com normal por face.
     * @param points 3 vértices por triângulo.
     * @param count Número de vértices (múltiplo de 3).
     */
    void rastFaces(const geometry::Vec3f *points,
                   std::size_t count,
                   const Color &color);

    /**
     * @brief Segmentos de reta.
     * @param points 2 vértices por segmento.
     * @param count Número de vértices (múltiplo de 2).
     * @param width Largura em pixels (1 se o dispositivo não suportar wideLines).
     */
    void rastLines(const geometry::Vec3f *points,
                   std::size_t count,
                   const Color &color,
                   float width);

    /**
     * @brief Pontos.
     * @param size Tamanho do ponto em pixels.
     */
    void rastVertices(const geometry::Vec3f *points,
                      std::size_t count,
                      const Color &color,
                      float size);

    /**
     * @brief Triângulos com uma cor por vértice, interpolada na rasterização.
     * @param points 3 vértices por triângulo.
     * @param colors Uma cor por vértice de @p points.
     * @param count Número de vértices (múltiplo de 3).
     */
    void rastColoredFaces(const geometry::Vec3f *points,
                          const Color *colors,
                          std::size_t count);

    /** @brief Faces, arestas e vértices de cada malha, com uma cor para cada elemento. */
    void rastMeshes(const geometry::Mesh3f *meshes,
                    std::size_t count,
                    const Color &faceColor,
                    const Color &edgeColor,
                    const Color &vertexColor);

private:
    /** @brief Layout do vértice na GPU; corresponde às entradas de basic.vert. */
    struct Vertex
    {
        float position[3];
        float normal[3];
        float color[4];
    };

    /** @brief Topologia do comando; cada uma tem um pipeline próprio. */
    enum class Primitive
    {
        Triangles,
        Lines,
        Points
    };

    /** @brief Intervalo contíguo de m_vertices desenhado com uma primitiva. */
    struct DrawCommand
    {
        Primitive primitive;       ///< Topologia.
        std::uint32_t firstVertex; ///< Primeiro vértice em m_vertices.
        std::uint32_t vertexCount; ///< Número de vértices.
        float size;                ///< Largura da linha ou tamanho do ponto, em pixels.
    };

    void addVertex(const geometry::Vec3f &position, const geometry::Vec3f &normal, const Color &color);
    void addCommand(Primitive primitive, std::size_t firstVertex, float size);

    /** @brief Limpa o drawer do quadro; chamado pelo renderer antes de onRender(). */
    void frameBegin();

    std::vector<Vertex> m_vertices;
    std::vector<DrawCommand> m_commands;
    std::vector<const DrawerVulkan *> m_scenes; ///< Cenas gravadas passadas a draw() neste quadro.

    std::uint64_t m_id;          ///< Chave do drawer no cache de buffers de vértices do renderer.
    std::uint64_t m_version = 0; ///< Incrementada a cada alteração; o renderer recopia os vértices quando muda.
};
