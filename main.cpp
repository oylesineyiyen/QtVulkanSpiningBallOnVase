#include <QGuiApplication>
#include <QVulkanInstance>
#include <QVulkanWindow>
#include <QLoggingCategory>

// Asıl renderer sınıfını dahil edin
#include "lve_qt_renderer.hpp"

Q_LOGGING_CATEGORY(lcVk, "qt.vulkan")

class VulkanWindow : public QVulkanWindow {
public:
    QVulkanWindowRenderer *createRenderer() override;
};

QVulkanWindowRenderer *VulkanWindow::createRenderer() {
    // Geçici sınıf yerine gerçek LveQtRenderer sınıfını döndürün
    return new lve::LveQtRenderer(this);
}

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QLoggingCategory::setFilterRules(QStringLiteral("qt.vulkan=true"));

    QVulkanInstance inst;
    inst.setLayers({ "VK_LAYER_KHRONOS_validation" });
    if (!inst.create()) qFatal("Failed to create Vulkan instance: %d", inst.errorCode());

    VulkanWindow w;
    w.setVulkanInstance(&inst);
    w.setPhysicalDeviceIndex(1); // NVIDIA 4060

    w.setSampleCount(1);

    w.resize(1024, 768);
    w.show();

    return app.exec();
}
