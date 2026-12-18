#version 450

// Vértice: posição e normal (a normal é zero em linhas e pontos)
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;

// Dados enviados a cada desenho (ver DrawerVulkan::PushConstants)
layout(push_constant) uniform PushConstants
{
    mat4 viewProj;  // projeção * câmera
    vec4 color;     // cor do objeto
    vec4 cameraPos; // posição da câmera (xyz)
    vec4 params;    // x = usa iluminação (1) ou não (0), y = tamanho do ponto
} pc;

layout(location = 0) out vec3 outWorldPos;
layout(location = 1) out vec3 outNormal;

void main()
{
    gl_Position = pc.viewProj * vec4(inPosition, 1.0);
    gl_PointSize = pc.params.y;

    outWorldPos = inPosition;
    outNormal = inNormal;
}
