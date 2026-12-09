#pragma once
#include<vulkan/vulkan.h>
#include<RHIResource.h>

namespace RHI {

	class ResourcesPool;

	class Upload
	{
	public:
		Upload(VkDevice device,VkCommandPool transferPool,VkQueue transferQueue,ResourcesPool& inResourcesPool);
		~Upload();
		Upload(const Upload& otherUpload) = delete;
		Upload& operator=(const Upload& otherUpload) = delete;
		Upload(Upload&& otherUpload) = delete;
		Upload&& operator=(Upload&& otherUpload) = delete;
	
		void uploadBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer,VkDeviceSize bufferSize);

		bool copyBufferToImage(BufferHandle buffer, const TextureResource& texture);
	private:
		void destroy();

		VkDevice m_device{ VK_NULL_HANDLE };
		VkCommandPool m_transferPool{ VK_NULL_HANDLE };
		VkQueue m_transferQueue{ VK_NULL_HANDLE };

		VkCommandBuffer m_transferCommandBuffer{ VK_NULL_HANDLE };

		VkSemaphore m_transferCompletedSemaphore{ VK_NULL_HANDLE };

		ResourcesPool* resourcesPool = nullptr;
	};
}