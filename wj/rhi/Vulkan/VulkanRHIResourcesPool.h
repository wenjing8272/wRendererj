#pragma once
#include<vulkan/vulkan.h>
#include<vk_mem_alloc.h>
#include<RHIResource.h>
#include<RHITypes.h>

#include<vector>

namespace RHI::Vulkan {
	class VulkanRHIDeferredDeleter;

	struct VulkanRHIBufferRecord
	{
		VkBuffer buffer{ VK_NULL_HANDLE };
		VmaAllocation allocation{ VK_NULL_HANDLE };
		void* mapped{ nullptr };
		VkDeviceSize size{ 0 };

		VkMemoryPropertyFlags property{ VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT };

		bool alive{ false };
		std::uint32_t generation{ UINT32_MAX };
	};

	struct VulkanRHISamplerRecord
	{
		VkSampler sampler{ VK_NULL_HANDLE };
		bool alive{ false };
		std::uint32_t generation{ UINT32_MAX };
	};

	struct VulkanRHIImageRecord
	{
		VkImage image{ VK_NULL_HANDLE };
		VmaAllocation allocation{ VK_NULL_HANDLE };
		VkImageView imageView{ VK_NULL_HANDLE };
		Extent2D extent{};
		AspectFlags aspect{ AspectFlags::Color };
		std::uint32_t numMip{ 1 };
		std::uint32_t numLayer{ 1 };
		bool alive{ false };
		std::uint32_t generation{ UINT32_MAX };
		// false means the image is externally owned (e.g. swapchain images); the pool only tracks the handle
		bool ownsImage{ true };
	};

	class VulkanRHIResourcesPool
	{
	public:
		VulkanRHIResourcesPool(VkDevice device,
			VkCommandPool commandPool,
			VkQueue graphicsQueue,
			VmaAllocator allocator,
			VulkanRHIDeferredDeleter& deferredDeleter,
			std::uint32_t graphicsFamily,
			std::uint32_t transferFamily);
		~VulkanRHIResourcesPool();

		BufferHandle createBuffer(const BufferResource& bufferRes);

		SamplerHandle createSampler(const SamplerResource& samplerRes);

		TextureHandle createTexture(const TextureResource& textureRes);
		VkImageView createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags);

		bool isBufferValid(BufferHandle bufferHandle);
		VkBuffer getBuffer(BufferHandle bufferHandle);
		VkDeviceSize getBufferSize(BufferHandle bufferHandle)const;
		bool isBufferHostVisible(BufferHandle bufferHandle);

		bool isSamplerValid(SamplerHandle samplerHandle);
		bool isTextureValid(TextureHandle textureHandle);

		VkImage getTexture(TextureHandle textureHandle)const { return m_images[textureHandle.index].image; }
		VkImageView getTextureView(TextureHandle textureHandle)const { return m_images[textureHandle.index].imageView; }

		TextureResource getTextureResource(TextureHandle textureHandle)const;

		void* getMapped(BufferHandle bufferHandle);
		// retireValue: signal value of the last frame on the GPU timeline that uses this resource.
		// Invalidates the handle immediately; actual destruction is deferred until the timeline passes this value.
		void destroyBuffer(BufferHandle bufferHandle, std::uint64_t retireValue);
		void destroyTexture(TextureHandle textureHandle, std::uint64_t retireValue);
		void destroySampler(SamplerHandle samplerHandle, std::uint64_t retireValue);

		// Registers an externally owned image (e.g. swapchain image): creates a handle only, does not create/destroy it.
		// On swapchain recreation, unregister first, then register the new images.
		TextureHandle registerExternalTexture(VkImage image, VkImageView imageView);
		void unregisterExternalTexture(TextureHandle textureHandle);

		bool writeFrameDescriptorSet(const std::vector<BufferHandle>& uniformBuffers);
		bool writeBindlessDescriptorSet(const std::vector<TextureHandle>& textures, SamplerHandle sampler, BufferHandle materialBuffer);

		const std::vector<VkDescriptorSetLayout>& getSetLayouts()const { return setLayouts; }
		const VkPushConstantRange& getPushRange()const { return pushRange; }

		const VkDescriptorSet getFrameSet(std::uint32_t frameIndex) { return frameDescriptorSet[frameIndex]; }
		const VkDescriptorSet getBindlessSet()const { return bindlessDescriptorSet; }
	private:
		void destroy();
		VkDevice m_device{ VK_NULL_HANDLE };
		VkCommandPool m_commandPool{ VK_NULL_HANDLE };
		VkQueue m_graphicsQueue{ VK_NULL_HANDLE };
		VmaAllocator m_allocator{ VK_NULL_HANDLE };
		VulkanRHIDeferredDeleter* m_deferredDeleter{ nullptr };

		// device-local resources are shared between the graphics and transfer families; fall back to EXCLUSIVE when same family
		std::uint32_t m_families[2]{ 0, 0 };
		bool m_concurrent{ false };

		std::vector<VkDescriptorSetLayout> setLayouts;
		VkPushConstantRange pushRange;

		VkDescriptorPool descriptorPool{ VK_NULL_HANDLE };
		std::vector<VkDescriptorSet> frameDescriptorSet{ VK_NULL_HANDLE };
		VkDescriptorSet bindlessDescriptorSet{ VK_NULL_HANDLE };


		std::vector<VulkanRHIBufferRecord> m_buffers;
		std::vector<VulkanRHISamplerRecord> m_samplers;
		std::vector<VulkanRHIImageRecord> m_images;
	};
}
