#include "lve_qt_renderer.hpp"
#include "lve_camera.hpp"
#include <QVulkanFunctions>

namespace lve {

LveQtRenderer::LveQtRenderer(QVulkanWindow *window) : m_window(window) {}

LveQtRenderer::~LveQtRenderer() {
    LveQtRenderer::releaseResources();
}

void LveQtRenderer::initSwapChainResources() {}
void LveQtRenderer::releaseSwapChainResources() {}

void LveQtRenderer::createPipelineLayouts() {
    VkDevice dev = m_window->device();
    QVulkanDeviceFunctions *f = m_window->vulkanInstance()->deviceFunctions(dev);

    std::vector<VkDescriptorSetLayout> descriptorSetLayouts{globalSetLayout->getDescriptorSetLayout()};

    // 1. Vazo Pipeline Layout
    VkPushConstantRange pushConstantRange{};
    pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(SimplePushConstantData);

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = static_cast<uint32_t>(descriptorSetLayouts.size());
    pipelineLayoutInfo.pSetLayouts = descriptorSetLayouts.data();
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

    if (f->vkCreatePipelineLayout(dev, &pipelineLayoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS) {
        qFatal("Vazo pipeline layout olusturulamadi.");
    }

    // 2. Point Light Pipeline Layout
    VkPushConstantRange pointLightPushConstantRange{};
    pointLightPushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pointLightPushConstantRange.offset = 0;
    pointLightPushConstantRange.size = sizeof(PointLightPushConstants);

    VkPipelineLayoutCreateInfo pointLightLayoutInfo{};
    pointLightLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pointLightLayoutInfo.setLayoutCount = static_cast<uint32_t>(descriptorSetLayouts.size());
    pointLightLayoutInfo.pSetLayouts = descriptorSetLayouts.data();
    pointLightLayoutInfo.pushConstantRangeCount = 1;
    pointLightLayoutInfo.pPushConstantRanges = &pointLightPushConstantRange;

    if (f->vkCreatePipelineLayout(dev, &pointLightLayoutInfo, nullptr, &pointLightLayout) != VK_SUCCESS) {
        qFatal("Point light pipeline layout olusturulamadi.");
    }
}

void LveQtRenderer::initResources() {
    VkInstance inst = m_window->vulkanInstance()->vkInstance();
    VkDevice dev = m_window->device();
    VkPhysicalDevice phys = m_window->physicalDevice();
    VkQueue queue = m_window->graphicsQueue();

    lveDevice = std::make_unique<LveDevice>(inst, phys, dev, queue);

    try {
        lveModel = LveModel::createModelFromFile(*lveDevice, "models/flat_vase.obj");
    } catch (const std::exception &e) {
        qFatal("Model yuklenemedi: %s", e.what());
    }

    // Qt'nin desteklediği eşzamanlı kare sayısını (Frames in flight) alır
    int concurrentFrames = m_window->concurrentFrameCount();

    globalPool = LveDescriptorPool::Builder(*lveDevice)
                     .setMaxSets(concurrentFrames)
                     .addPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, concurrentFrames)
                     .build();

    globalSetLayout = LveDescriptorSetLayout::Builder(*lveDevice)
                          .addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_ALL_GRAPHICS)
                          .build();

    // Vektör boyutlandırması
    uboBuffers.resize(concurrentFrames);
    globalDescriptorSets.resize(concurrentFrames);

    // Her frame için Buffer ve Descriptor Set oluşturma
    for (int i = 0; i < concurrentFrames; i++) {
        uboBuffers[i] = std::make_unique<LveBuffer>(
            *lveDevice,
            sizeof(GlobalUbo),
            1,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        uboBuffers[i]->map();

        auto bufferInfo = uboBuffers[i]->descriptorInfo();
        LveDescriptorWriter(*globalSetLayout, *globalPool)
            .writeBuffer(0, &bufferInfo)
            .build(globalDescriptorSets[i]);
    }

    createPipelineLayouts();

    // Vazo Pipeline Konfigürasyonu
    PipelineConfigInfo config{};
    LvePipeline::defaultPipelineConfigInfo(config);
    config.renderPass = m_window->defaultRenderPass();
    config.pipelineLayout = pipelineLayout;
    config.bindingDescriptions = LveModel::Vertex::getBindingDescriptions();
    config.attributeDescriptions = LveModel::Vertex::getAttributeDescriptions();

    lvePipeline = std::make_unique<LvePipeline>(
        *lveDevice,
        ":/shaders/simple_shader.vert.spv",
        ":/shaders/simple_shader.frag.spv",
        config);

    // Point Light Pipeline Konfigürasyonu (Billboard)
    PipelineConfigInfo pointLightConfig{};
    LvePipeline::defaultPipelineConfigInfo(pointLightConfig);
    LvePipeline::enableAlphaBlending(pointLightConfig);
    pointLightConfig.attributeDescriptions.clear();
    pointLightConfig.bindingDescriptions.clear();
    pointLightConfig.renderPass = m_window->defaultRenderPass();
    pointLightConfig.pipelineLayout = pointLightLayout;

    pointLightPipeline = std::make_unique<LvePipeline>(
        *lveDevice,
        ":/shaders/point_light.vert.spv",
        ":/shaders/point_light.frag.spv",
        pointLightConfig);
}

void LveQtRenderer::startNextFrame() {
    VkCommandBuffer cb = m_window->currentCommandBuffer();
    QVulkanDeviceFunctions *f = m_window->vulkanInstance()->deviceFunctions(m_window->device());
    const QSize sz = m_window->swapChainImageSize();

    int frameIndex = m_window->currentFrame();

    // 1. Yörünge Hızı (Önceki değere göre düşürüldü)
    rotation += 0.005f;

    LveCamera camera{};
    camera.setPerspectiveProjection(glm::radians(50.f), (float)sz.width() / sz.height(), 0.1f, 100.f);
    camera.setViewTarget(glm::vec3(0.f, -3.5f, -4.0f), glm::vec3(0.f, -0.5f, 0.f));

    // 2. Renk Paleti ve İnterpolasyon Hesaplaması
    const glm::vec3 colorPalette[4] = {
        {1.0f, 0.0f, 0.0f}, // Kırmızı
        {0.0f, 1.0f, 0.0f}, // Yeşil
        {1.0f, 1.0f, 0.0f}, // Sarı
        {0.0f, 0.0f, 1.0f}  // Mavi
    };

    // Renk geçiş frekansı
    float colorPhase = rotation * 3.0f;
    int currentIndex = static_cast<int>(colorPhase) % 4;
    int nextIndex = (currentIndex + 1) % 4;
    float blendFactor = colorPhase - std::floor(colorPhase);

    // İki renk arası lineer geçiş (mix)
    glm::vec3 currentLightColor = glm::mix(colorPalette[currentIndex], colorPalette[nextIndex], blendFactor);

    // 3. UBO Verilerinin Atanması
    GlobalUbo ubo{};
    ubo.projection = camera.getProjection();
    ubo.view = camera.getView();
    ubo.invView = glm::inverse(camera.getView());

    float orbitRadius = 2.5f;
    float orbitHeight = -1.0f;

    ubo.numLights = 1;
    ubo.pointLights[0].position = glm::vec4(
        glm::cos(rotation) * orbitRadius,
        orbitHeight,
        glm::sin(rotation) * orbitRadius,
        1.f
        );

    // RGB vektörüne Işık Şiddeti (8.0f) eklenerek vec4 formatına dönüştürülür
    ubo.pointLights[0].color = glm::vec4(currentLightColor, 8.0f);

    uboBuffers[frameIndex]->writeToBuffer(&ubo);
    VkClearValue clearValues[2];
    clearValues[0].color = {{0.01f, 0.01f, 0.01f, 1.0f}};
    clearValues[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo rpInfo{};
    rpInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpInfo.renderPass = m_window->defaultRenderPass();
    rpInfo.framebuffer = m_window->currentFramebuffer();
    rpInfo.renderArea.extent = {(uint32_t)sz.width(), (uint32_t)sz.height()};
    rpInfo.clearValueCount = 2;
    rpInfo.pClearValues = clearValues;

    f->vkCmdBeginRenderPass(cb, &rpInfo, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport vp = {0, 0, (float)sz.width(), (float)sz.height(), 0, 1};
    f->vkCmdSetViewport(cb, 0, 1, &vp);
    VkRect2D sc = {{0, 0}, {(uint32_t)sz.width(), (uint32_t)sz.height()}};
    f->vkCmdSetScissor(cb, 0, 1, &sc);

    // ============================================
    // OPAK OBJELERİ ÇİZ (Vazo)
    // ============================================
    lvePipeline->bind(cb);
    f->vkCmdBindDescriptorSets(
        cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout,
        0, 1, &globalDescriptorSets[frameIndex], 0, nullptr);

    SimplePushConstantData push{};
    push.modelMatrix = glm::translate(glm::mat4{1.f}, {0.f, 0.5f, 0.f});
    push.modelMatrix = glm::scale(push.modelMatrix, {3.0f, 3.0f, 3.0f});
    push.normalMatrix = glm::transpose(glm::inverse(push.modelMatrix));

    f->vkCmdPushConstants(
        cb, pipelineLayout,
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        0, sizeof(SimplePushConstantData), &push);

    lveModel->bind(cb);
    lveModel->draw(cb);

    // ============================================
    // TRANSPARAN OBJELERİ ÇİZ (Point Light)
    // ============================================
    pointLightPipeline->bind(cb);
    f->vkCmdBindDescriptorSets(
        cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pointLightLayout,
        0, 1, &globalDescriptorSets[frameIndex], 0, nullptr);

    PointLightPushConstants lightPush{};
    lightPush.position = ubo.pointLights[0].position;
    lightPush.color = ubo.pointLights[0].color;
    lightPush.radius = 0.1f; // Billboard boyutu

    f->vkCmdPushConstants(
        cb, pointLightLayout,
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        0, sizeof(PointLightPushConstants), &lightPush);

    f->vkCmdDraw(cb, 6, 1, 0, 0);

    f->vkCmdEndRenderPass(cb);
    m_window->frameReady();
    m_window->requestUpdate();
}
void LveQtRenderer::releaseResources() {
    VkDevice dev = m_window->device();
    QVulkanDeviceFunctions *f = m_window->vulkanInstance()->deviceFunctions(dev);

    lvePipeline.reset();
    pointLightPipeline.reset();
    lveModel.reset();
    globalPool.reset();
    globalSetLayout.reset();
    uboBuffers.clear();

    if (pipelineLayout != VK_NULL_HANDLE) {
        f->vkDestroyPipelineLayout(dev, pipelineLayout, nullptr);
        pipelineLayout = VK_NULL_HANDLE;
    }
    if (pointLightLayout != VK_NULL_HANDLE) {
        f->vkDestroyPipelineLayout(dev, pointLightLayout, nullptr);
        pointLightLayout = VK_NULL_HANDLE;
    }

    lveDevice.reset();
}

} // namespace lve
