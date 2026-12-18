#pragma once

/**
 * @file renderer.hpp
 * @brief Interface genérica de renderer com laço de eventos e callbacks.
 */

#include "input.h"
#include "camera.hpp"

#include <string>

class Drawer;

/**
 * @brief Renderer com janela, câmera e estado de entrada.
 *
 * A cada quadro: onUpdate(dt), onRender(drawer) e onUI().
 * @tparam T Tipo do drawer passado a onRender().
 */
template <typename T>
class Renderer
{
public:
    Renderer() = default;

    virtual ~Renderer() = default;

    virtual void run(
        int width,
        int height,
        const std::string& title
    ) = 0;

    const InputState& input() const { return m_input; }

    Camera& camera()
    {
        return m_camera;
    }

    const Camera& camera() const
    {
        return m_camera;
    }

protected:
    virtual void onInit(
        int initialWidth,
        int initialHeight,
        const std::string& initialTitle
    ) = 0;

    virtual void onUpdate(
        float dt
    ) = 0;

    virtual void onRender(
        T& drawer
    ) = 0;

    virtual void onUI() = 0;

    virtual void onShutdown() = 0;

    /** @brief Se false, o quadro não é desenhado (economiza GPU quando nada muda). */
    virtual bool shouldRender()
    {
        return true;
    }

    /** @brief Limite de quadros por segundo; 0 desativa o limite. */
    virtual int targetFPS()
    {
        return 0;
    }

    InputState& inputMutable() { return m_input; }

    InputState m_input;

    Camera m_camera{};
};