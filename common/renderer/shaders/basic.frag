#version 450

layout(push_constant) uniform PushConstants
{
    mat4 viewProj;
    vec4 cameraPos;
    vec4 params;
} pc;

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec4 inColor;

layout(location = 0) out vec4 outColor;

// Mesma luz pontual que a versão OpenGL usava
const vec3 lightPos = vec3(20.0, 20.0, 20.0);
const float ambient = 0.4;     // ambiente global (0.2) + ambiente da luz (0.2)
const float shininess = 64.0;

void main()
{
    // Linhas e pontos: cor pura, sem iluminação
    if (pc.params.x < 0.5)
    {
        outColor = inColor;
        return;
    }

    // Modelo de Phong (Blinn-Phong)
    vec3 N = normalize(inNormal);
    vec3 L = normalize(lightPos - inWorldPos);
    vec3 V = normalize(pc.cameraPos.xyz - inWorldPos);
    vec3 H = normalize(L + V);

    float diffuse = max(dot(N, L), 0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(N, H), 0.0), shininess) : 0.0;

    vec3 rgb = inColor.rgb * (ambient + diffuse) + vec3(specular);
    outColor = vec4(min(rgb, vec3(1.0)), inColor.a);
}
