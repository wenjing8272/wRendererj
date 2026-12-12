#pragma once
#include<vulkan/vulkan.h>
#include<RHIResource.h>

namespace RHI::Vulkan {

	class VulkanRHIResourcesPool;

	class VulkanRHIUpload
	{
	public:
		VulkanRHIUpload(VkDevice device,VkCommandPool transferPool,VkQueue transferQueue,VulkanRHIResourcesPool& inResourcesPool);
		~VulkanRHIUpload();
		VulkanRHIUpload(const VulkanRHIUpload& otherUpload) = delete;
		VulkanRHIUpload& operator=(const VulkanRHIUpload& otherUpload) = delete;
		VulkanRHIUpload(VulkanRHIUpload&& otherUpload) = delete;
		VulkanRHIUpload&& operator=(VulkanRHIUpload&& otherUpload) = delete;

		void uploadBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer,VkDeviceSize bufferSize);

		bool copyBufferToImage(BufferHandle buffer, TextureHandle textureHandle, const TextureResource& texture);
	private:
		VkDevice m_device{ VK_NULL_HANDLE };
		VkCommandPool m_transferPool{ VK_NULL_HANDLE };
		VkQueue m_transferQueue{ VK_NULL_HANDLE };

		VkCommandBuffer m_transferCommandBuffer{ VK_NULL_HANDLE };

		VulkanRHIResourcesPool* resourcesPool = nullptr;
	};
}
