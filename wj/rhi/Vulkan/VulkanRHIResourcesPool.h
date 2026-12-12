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
		// false 表示图像由外部持有（如交换链图像），池只记录句柄，不负责销毁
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
		bool isBufferHostVisible(BufferHandle bufferHandle)
		{
			if (!isBufferValid(bufferHandle))
			{
				return false;
			}
			return (m_buffers[bufferHandle.index].property & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0;
		}

		bool isSamplerValid(SamplerHandle samplerHandle);
		bool isTextureValid(TextureHandle textureHandle);

		VkImage getTexture(TextureHandle textureHandle)const { return m_images[textureHandle.index].image; }
		VkImageView getTextureView(TextureHandle textureHandle)const { return m_images[textureHandle.index].imageView; }
		// 供上传路径使用：从记录里还原 extent/aspect/mip/layer
		TextureResource getTextureResource(TextureHandle textureHandle)const;
		// 仅对 HostVisible buffer 返回非空；指针在 Destroy 之前一直有效。
		void* getMapped(BufferHandle bufferHandle);
		// retireValue：GPU 时间线上该资源最后一次被使用的那一帧的 signal 值。
		// 立即让句柄失效，实际销毁延迟到时间线越过该值。
		void destroyBuffer(BufferHandle bufferHandle, std::uint64_t retireValue);
		void destroyTexture(TextureHandle textureHandle, std::uint64_t retireValue);
		void destroySampler(SamplerHandle samplerHandle, std::uint64_t retireValue);

		// 注册外部持有的图像（如交换链图像）：只建句柄，不参与创建/销毁。
		// 交换链重建时先 unregister，再注册新图像。
		TextureHandle registerExternalTexture(VkImage image, VkImageView imageView);
		void unregisterExternalTexture(TextureHandle textureHandle);

		bool writeFrameDescriptorSet(const std::vector<BufferHandle>& uniformBuffers);
		bool writebindlessDescriptorSet(const std::vector<TextureHandle>& textures, SamplerHandle sampler, BufferHandle materialBuffer);

		void copyBuffer(BufferHandle copyBuffer, const void* data, VkDeviceSize dataSize);

		const std::vector<VkDescriptorSetLayout>& getSetLayouts()const { return setLayouts; }
		const VkPushConstantRange& getPushRange()const { return pushRange; }

		const VkDescriptorSet getFrameSet(std::uint32_t frameIndex) { return frameDescriptorSet[frameIndex]; }
		const VkDescriptorSet getBindlessSet()const { return bindlessDescriptorSet; }
	private:
		void destroy();
		VkDescriptorType JSONToVK(const std::string& type);
		VkDevice m_device{ VK_NULL_HANDLE };
		VkCommandPool m_commandPool{ VK_NULL_HANDLE };
		VkQueue m_graphicsQueue{ VK_NULL_HANDLE };
		VmaAllocator m_allocator{ VK_NULL_HANDLE };
		VulkanRHIDeferredDeleter* m_deferredDeleter{ nullptr };

		// device-local 资源由 graphics 与 transfer 两个族共享；同族时退回 EXCLUSIVE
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
