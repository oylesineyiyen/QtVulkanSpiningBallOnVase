#version 450

layout (location = 0) in vec2 fragOffset;
layout (location = 0) out vec4 outColor;

struct PointLight {
    vec4 position;
    vec4 color;
};

layout(set = 0, binding = 0) uniform GlobalUbo {
    mat4 projection;
    mat4 view;
    mat4 invView;
    vec4 ambientLightColor;
    PointLight pointLights[10];
    int numLights;
} ubo;

layout(push_constant) uniform Push {
    vec4 position;
    vec4 color;
    float radius;
} push;

void main() {
    // Merkezden uzaklığı hesapla
    float dis = sqrt(dot(fragOffset, fragOffset));
    
    if (dis >= 1.0) {
        discard; // Dairenin dışında kalan pikselleri çizme
    }

    // Merkezde parlak, kenarlara doğru yumuşayan (glow) ışık efekti
    float cosDis = 0.5 * (cos(dis * 3.14159) + 1.0);
    outColor = vec4(push.color.xyz + 0.5 * cosDis, cosDis);
}