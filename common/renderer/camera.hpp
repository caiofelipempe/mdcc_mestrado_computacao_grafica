#pragma once

/**
 * @file camera.hpp
 * @brief Câmera orbital: alvo, distância e rotação.
 */

#include "algebric_vector.hpp"
#include "rotator3.hpp"

/**
 * @brief Câmera que orbita um alvo.
 *
 * A posição é target - forward·distance, com forward obtido de m_rotation.
 * As flags dirty indicam ao renderer que as matrizes de vista ou projeção mudaram.
 */
class Camera
{
public:
    /** @brief Câmera a distância 10 do alvo na origem, inclinada 25° para baixo. */
    Camera();

    /**
     * @brief Define a projeção perspectiva.
     * @param fov Campo de visão vertical, em graus.
     */
    void setPerspective(
        float fov,
        float aspect,
        float nearPlane,
        float farPlane);

    /** @brief Atualiza a razão de aspecto para a nova área de desenho. */
    void resize(
        int width,
        int height);

    /**
     * @brief Gira em torno do alvo: yaw em torno do eixo y do mundo e pitch em torno do eixo direito da câmera.
     * @param deltaYaw Ângulo em graus.
     * @param deltaPitch Ângulo em graus.
     */
    void orbit(
        float deltaYaw,
        float deltaPitch);

    /**
     * @brief Trackball virtual (arcball de Shoemake).
     *
     * Os dois pontos do mouse são levados à esfera de raio @p radius centrada em
     * (centerX, centerY); a cena gira pelo ângulo entre eles, em torno de seu produto
     * vetorial. Pontos fora do círculo vão para o equador (z = 0), o que gera
     * rotação apenas em torno do eixo de visão.
     *
     * @param x0,y0 Posição anterior do mouse, em pixels.
     * @param x1,y1 Posição atual do mouse, em pixels.
     * @param centerX,centerY Centro do círculo, em pixels.
     * @param radius Raio do círculo, em pixels.
     */
    void arcball(
        float x0, float y0,
        float x1, float y1,
        float centerX, float centerY,
        float radius);

    /** @brief Translada o alvo no plano da tela (eixos direito e cima da câmera). */
    void pan(
        float dx,
        float dy);

    /** @brief Reduz a distância ao alvo em @p amount (mínimo 0,1). */
    void zoom(
        float amount);

    [[nodiscard]]
    const geometry::Vec3f &position() const
    {
        return m_position;
    }

    [[nodiscard]]
    const geometry::Vec3f &target() const
    {
        return m_target;
    }

    [[nodiscard]]
    const geometry::Vec3f &up() const
    {
        return m_up;
    }

    [[nodiscard]]
    const geometry::Rot3f &rotation() const
    {
        return m_rotation;
    }

    [[nodiscard]]
    float fov() const
    {
        return m_fov;
    }

    [[nodiscard]]
    float aspect() const
    {
        return m_aspect;
    }

    [[nodiscard]]
    float nearPlane() const
    {
        return m_nearPlane;
    }

    [[nodiscard]]
    float farPlane() const
    {
        return m_farPlane;
    }

    [[nodiscard]]
    float distance() const
    {
        return m_distance;
    }

    [[nodiscard]]
    bool viewDirty() const
    {
        return m_viewDirty;
    }

    [[nodiscard]]
    bool projectionDirty() const
    {
        return m_projectionDirty;
    }

    void clearViewDirty()
    {
        m_viewDirty = false;
    }

    void clearProjectionDirty()
    {
        m_projectionDirty = false;
    }

    void setViewDirty(
        bool value = true)
    {
        m_viewDirty = value;
    }

    void setProjectionDirty(
        bool value = true)
    {
        m_projectionDirty = value;
    }

    /** @brief Translada o alvo por @p delta em coordenadas do mundo. */
    void move(
        const geometry::Vec3f &delta);

    /** @brief Define a distância ao alvo (mínimo 0,1). */
    void setDistance(
        float value);

    void setTarget(
        const geometry::Vec3f &target);

    void setRotation(
        const geometry::Rot3f &rotation);

private:
    /** @brief Recalcula a posição a partir do alvo, da rotação e da distância. */
    void updatePosition();

private:
    geometry::Vec3f m_position;
    geometry::Vec3f m_target;
    geometry::Vec3f m_up;

    geometry::Rot3f m_rotation;

    float m_fov;
    float m_aspect;
    float m_nearPlane;
    float m_farPlane;

    float m_distance;

    bool m_viewDirty;
    bool m_projectionDirty;
};