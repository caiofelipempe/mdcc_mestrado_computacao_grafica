#include "camera.hpp"

#include <cmath>

Camera::Camera()
    : m_position({0.0f, 0.0f, 10.0f}), m_target({0.0f, 0.0f, 0.0f}), m_up({0.0f, 1.0f, 0.0f}), m_fov(45.0f), m_aspect(1.0f), m_nearPlane(0.1f), m_farPlane(1000.0f), m_distance(10.0f), m_viewDirty(true), m_projectionDirty(true)
{
    constexpr float DEG2RAD =
        3.14159265358979323846f /
        180.0f;

    m_rotation.rotateLocal(
        {1.0f, 0.0f, 0.0f},
        -25.0f * DEG2RAD);

    updatePosition();
}

void Camera::setPerspective(
    float fov,
    float aspect,
    float nearPlane,
    float farPlane)
{
    m_fov = fov;
    m_aspect = aspect;
    m_nearPlane = nearPlane;
    m_farPlane = farPlane;

    m_projectionDirty = true;
}

void Camera::resize(
    int width,
    int height)
{
    if (height <= 0)
        height = 1;

    m_aspect =
        static_cast<float>(width) /
        static_cast<float>(height);

    m_projectionDirty = true;
}

void Camera::orbit(
    float deltaYaw,
    float deltaPitch)
{
    constexpr float DEG2RAD =
        3.14159265358979323846f /
        180.0f;

    m_rotation.rotateWorld(
        {0, 1, 0},
        -deltaYaw * DEG2RAD);

    const auto right = m_rotation.right();

    m_rotation.rotateWorld(
        right,
        -deltaPitch * DEG2RAD);

    updatePosition();

    m_viewDirty = true;
}

/**
 * @brief Projeta um ponto da tela na esfera unitária do arcball, em coordenadas da câmera.
 *
 * x para a direita, y para cima e z saindo da tela em direção ao observador.
 * Pontos fora do círculo são levados ao equador (z = 0).
 */
static geometry::Vec3f arcballPoint(
    float x, float y,
    float centerX, float centerY,
    float radius)
{
    // Na tela o y cresce para baixo; aqui queremos y para cima
    const float px = (x - centerX) / radius;
    const float py = (centerY - y) / radius;
    const float r2 = px * px + py * py;

    // Dentro do círculo: ponto na esfera unitária
    if (r2 <= 1.0f)
        return {px, py, std::sqrt(1.0f - r2)};

    // Fora: ponto na borda (z = 0), então só gira em torno do eixo z (frente)
    const float r = std::sqrt(r2);
    return {px / r, py / r, 0.0f};
}

void Camera::arcball(
    float x0, float y0,
    float x1, float y1,
    float centerX, float centerY,
    float radius)
{
    const geometry::Vec3f a = arcballPoint(x0, y0, centerX, centerY, radius);
    const geometry::Vec3f b = arcballPoint(x1, y1, centerX, centerY, radius);

    // Eixo perpendicular aos dois pontos; ângulo entre eles
    const geometry::Vec3f axis = a.cross(b);
    const float length = axis.norm();
    if (length < 1e-7f)
        return;

    const float angle = std::atan2(length, a.dot(b));

    // Eixo da câmera -> eixo do mundo (z da câmera aponta para trás: -forward)
    const geometry::Vec3f worldAxis =
        m_rotation.right() * axis[0] +
        m_rotation.up() * axis[1] -
        m_rotation.forward() * axis[2];

    // A cena gira +angle; equivale à câmera girar -angle em volta do alvo
    m_rotation.rotateWorld(worldAxis, -angle);

    updatePosition();

    m_viewDirty = true;
}

void Camera::zoom(
    float amount)
{
    m_distance -= amount;

    if (m_distance < 0.1f)
        m_distance = 0.1f;

    updatePosition();

    m_viewDirty = true;
}

void Camera::pan(
    float dx,
    float dy)
{
    const auto right =
        m_rotation.right();

    const auto up =
        m_rotation.up();

    m_target +=
        right * dx +
        up * dy;

    updatePosition();

    m_viewDirty = true;
}

void Camera::move(
    const geometry::Vec3f &delta)
{
    m_target += delta;

    updatePosition();

    m_viewDirty = true;
}

void Camera::setDistance(
    float value)
{
    m_distance =
        std::max(
            value,
            0.1f);

    updatePosition();

    m_viewDirty = true;
}

void Camera::setTarget(
    const geometry::Vec3f &target)
{
    m_target = target;

    updatePosition();

    m_viewDirty = true;
}

void Camera::setRotation(
    const geometry::Rot3f &rotation)
{
    m_rotation = rotation;

    updatePosition();

    m_viewDirty = true;
}

void Camera::updatePosition()
{
    const auto forward =
        m_rotation.forward();

    m_position =
        m_target -
        forward * m_distance;

    m_up =
        m_rotation.up();
}