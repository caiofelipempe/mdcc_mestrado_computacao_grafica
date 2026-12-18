#version 450

// Vértice: posição, normal (zero em linhas e pontos) e cor
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec4 inColor;

// Dados enviados a cada desenho (ver PushConstants em renderer_glfw_vulkan.cpp)
layout(push_constant) uniform PushConstants
{
    mat4 viewProj;  // projeção * câmera
    vec4 cameraPos; // posição da câmera (xyz)
    vec4 params;    // x = usa iluminação (1) ou não (0), y = tamanho do ponto
} pc;

layout(location = 0) out vec3 outWorldPos;
layout(location = 1) out vec3 outNormal;
layout(location = 2) out vec4 outColor;

void main()
{
    gl_Position = pc.viewProj * vec4(inPosition, 1.0);
    gl_PointSize = pc.params.y;

    outWorldPos = inPosition;
    outNormal = inNormal;
    outColor = inColor;
}
