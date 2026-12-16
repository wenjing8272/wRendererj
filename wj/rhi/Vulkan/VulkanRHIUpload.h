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
		VulkanRHIUpload& operator=(VulkanRHIUpload&& otherUpload) = delete;

		void uploadBuffer(BufferHandle srcBuffer, BufferHandle dstBuffer, VkDeviceSize bufferSize);
		// Writes data into a host-visible buffer (memcpy into the mapped memory)
		void updateBuffer(BufferHandle handle, const void* data, VkDeviceSize size);
		// Synchronous upload: creates a staging buffer internally and retires it as soon as the upload completes
		void uploadTexture(TextureHandle handle, const void* data, std::uint64_t size,
			std::uint32_t mip, std::uint32_t layer);
	private:
		bool copyBufferToImage(BufferHandle buffer, TextureHandle textureHandle, const TextureResource& texture);
		VkDevice m_device{ VK_NULL_HANDLE };
		VkCommandPool m_transferPool{ VK_NULL_HANDLE };
		VkQueue m_transferQueue{ VK_NULL_HANDLE };

		VkCommandBuffer m_transferCommandBuffer{ VK_NULL_HANDLE };

		VulkanRHIResourcesPool* resourcesPool = nullptr;
	};
}
