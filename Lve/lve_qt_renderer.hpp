#pragma once
#include <QVulkanWindow>
#include <memory>
#include <vector>
#include "lve_device.hpp"
#include "lve_pipeline.hpp"
#include "lve_model.hpp"
#include "lve_buffer.hpp"
#include "lve_descriptors.hpp"
#include "lve_camera.hpp"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace lve {


struct PointLight {
    glm::vec4 position{}; // w is ignored
    glm::vec4 color{};    // w is intensity
};

struct GlobalUbo {
    glm::mat4 projection{1.f};
    glm::mat4 view{1.f};
    glm::mat4 invView{1.f};
    glm::vec4 ambientLightColor{1.f, 1.f, 1.f, .1f};
    PointLight pointLights[10];
    alignas(16) int numLights; // Shader (std140) uyumu için şart
};

struct SimplePushConstantData {
    glm::mat4 modelMatrix{1.f};
    glm::mat4 normalMatrix{1.f};
};

// Işık billboard'u için push constant
struct PointLightPushConstants {
    glm::vec4 position{};
    glm::vec4 color{};
    float radius;
};

class LveQtRenderer : public QVulkanWindowRenderer {
public:
    LveQtRenderer(QVulkanWindow *window);
    ~LveQtRenderer() override;

    void initResources() override;
    void initSwapChainResources() override;
    void releaseSwapChainResources() override;
    void releaseResources() override;
    void startNextFrame() override;

private:
    void createPipelineLayouts();
    QVulkanWindow *m_window;

    std::unique_ptr<LveDevice> lveDevice;
    std::unique_ptr<LveModel> lveModel;

    // Vazo Sistemi
    std::unique_ptr<LvePipeline> lvePipeline;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;

    // Işık Sistemi (Billboard)
    std::unique_ptr<LvePipeline> pointLightPipeline;
    VkPipelineLayout pointLightLayout = VK_NULL_HANDLE;

    // Descriptor/UBO
    std::unique_ptr<LveDescriptorPool> globalPool;
    std::unique_ptr<LveDescriptorSetLayout> globalSetLayout;
    std::vector<std::unique_ptr<LveBuffer>> uboBuffers;
    std::vector<VkDescriptorSet> globalDescriptorSets;

    float rotation = 0.0f;
};
}
