#version 450

// Vertex Shader'dan gelen veriler (Birebir eşleşmeli)
layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragPosWorld;
layout(location = 2) in vec3 fragNormalWorld;

// Ekrana çıkacak son piksel rengi
layout(location = 0) out vec4 outColor;

// Noktasal ışık veri yapısı
struct PointLight {
    vec4 position; // w iptal
    vec4 color;    // w ışık şiddeti (intensity)
};

// Global veriler
layout(set = 0, binding = 0) uniform GlobalUbo {
    mat4 projection;
    mat4 view;
    mat4 invView;
    vec4 ambientLightColor;
    PointLight pointLights[10];
    int numLights;
} ubo;

layout(push_constant) uniform Push {
    mat4 modelMatrix;
    mat4 normalMatrix;
} push;

void main() {
    vec3 diffuseLight = vec3(0.0);
    vec3 surfaceNormal = normalize(fragNormalWorld);

    // Tüm noktasal ışıkları hesapla (Şu an sadece 1 tane gönderiyoruz)
    for (int i = 0; i < ubo.numLights; i++) {
        PointLight light = ubo.pointLights[i];
        
        vec3 directionToLight = light.position.xyz - fragPosWorld;
        float attenuation = 1.0 / dot(directionToLight, directionToLight); // Işık zayıflaması
        
        vec3 lightDir = normalize(directionToLight);
        float cosAngIncidence = max(dot(surfaceNormal, lightDir), 0.0);
        
        // Işık şiddeti (w componenti) ile rengi, mesafeyi ve açıyı çarp
        diffuseLight += light.color.xyz * light.color.w * attenuation * cosAngIncidence;
    }

    vec3 ambientLight = ubo.ambientLightColor.xyz * ubo.ambientLightColor.w;
    vec3 totalLight = diffuseLight + ambientLight;

    outColor = vec4(totalLight * fragColor, 1.0);
}