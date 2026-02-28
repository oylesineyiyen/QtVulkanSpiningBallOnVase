#version 450

// 6 köşeli bir kare (2 üçgen) oluşturmak için sabit ofsetler
const vec2 OFFSETS[6] = vec2[](
  vec2(-1.0, -1.0),
  vec2(-1.0, 1.0),
  vec2(1.0, -1.0),
  vec2(1.0, -1.0),
  vec2(-1.0, 1.0),
  vec2(1.0, 1.0)
);

layout (location = 0) out vec2 fragOffset;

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
    fragOffset = OFFSETS[gl_VertexIndex];

    // Billboarding: Kameranın sağ ve yukarı vektörlerini invView matrisinden çek
    vec3 cameraRightWorld = {ubo.invView[0][0], ubo.invView[1][0], ubo.invView[2][0]};
    vec3 cameraUpWorld = {ubo.invView[0][1], ubo.invView[1][1], ubo.invView[2][1]};

    // Işık merkezinden ofsetleri kamera düzleminde genişlet
    vec3 positionWorld = push.position.xyz
        + push.radius * fragOffset.x * cameraRightWorld
        + push.radius * fragOffset.y * cameraUpWorld;

    gl_Position = ubo.projection * ubo.view * vec4(positionWorld, 1.0);
}