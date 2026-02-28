#version 450

// LveModel'den gelen veriler (Input)
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;
layout(location = 2) in vec3 normal;
layout(location = 3) in vec2 uv;

// Fragment Shader'a gönderilecek veriler (Output)
layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec3 fragPosWorld;
layout(location = 2) out vec3 fragNormalWorld;

// Global ışık ve kamera verileri
layout(set = 0, binding = 0) uniform GlobalUbo {
    mat4 projection;
    mat4 view;
    mat4 invView;
    vec4 ambientLightColor;
    // ... pointLights verileri burada kullanılmıyor, o yüzden yazılmayabilir.
} ubo;

// Vazo için özel pozisyon ve normal matrisleri
layout(push_constant) uniform Push {
    mat4 modelMatrix;
    mat4 normalMatrix;
} push;

void main() {
    // 1. Modelin dünya üzerindeki konumu
    vec4 positionWorld = push.modelMatrix * vec4(position, 1.0);
    
    // 2. Kameraya göre son ekrandaki pozisyonu
    gl_Position = ubo.projection * ubo.view * positionWorld;

    // 3. Fragment shader'a gidecek veriler
    fragNormalWorld = normalize(mat3(push.normalMatrix) * normal);
    fragPosWorld = positionWorld.xyz;
    fragColor = color;
}