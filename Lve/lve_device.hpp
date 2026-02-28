#pragma once

#include <vulkan/vulkan.h> // LveWindow yerine doğrudan vulkan header
#include <string>
#include <vector>

namespace lve {

// SwapChainSupportDetails ve QueueFamilyIndices yapıları aynen kalabilir.

class LveDevice {
public:
    // Sunumda hata ayıklamak için true kalabilir
    const bool enableValidationLayers = true;
    void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
    void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height, uint32_t layerCount);
    // Yeni Constructor: Qt'den gelen hazır handle'ları içeri alır
    LveDevice(VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device, VkQueue graphicsQueue);
    ~LveDevice();

    // Kopyalama yasakları aynen kalsın
    LveDevice(const LveDevice &) = delete;
    LveDevice &operator=(const LveDevice &) = delete;

    // Getter fonksiyonları Qt'den gelen nesneleri döndürecek
    VkDevice device() { return device_; }
    VkPhysicalDevice getPhysicalDevice() { return physicalDevice; }
    VkCommandPool getCommandPool() { return commandPool; }
    VkQueue graphicsQueue() { return graphicsQueue_; }

    // Bellek yönetimi ve buffer yardımcıları aynen kalmalı (Bunlar sunumun teknik kısmıdır)
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
    void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer &buffer, VkDeviceMemory &bufferMemory);

    // Single time commands (Model yükleme için kritik) aynen kalmalı
    VkCommandBuffer beginSingleTimeCommands();
    void endSingleTimeCommands(VkCommandBuffer commandBuffer);

    VkPhysicalDeviceProperties properties;

private:
    // Bu fonksiyonların .cpp dosyasındaki içlerini boşaltacağız veya sadece yardımcı olanları tutacağız
    void createCommandPool();

    VkInstance instance;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkCommandPool commandPool;

    VkDevice device_;
    VkQueue graphicsQueue_;

    // Qt'de Swapchain/Surface yönetimi m_window üzerinden yapıldığı için
    // bu sınıftaki surface_ ve presentQueue_ değişkenlerini silebilirsin.
};

}  // namespace lve
