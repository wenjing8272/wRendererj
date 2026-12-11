#pragma once
#include"RenderConfig.h"
#include"RHITypes.h"
#include"RHIResource.h"
#include<VkBootstrap.h>
#include<vulkan/vulkan.h>
#include<vk_mem_alloc.h>

#include<string>
#include<vector>
#include<memory>
#include<array>
#include<optional>

namespace RHI::Vulkan {
	class Device;

	class Swapchain;

	class FrameSync;

	class CommandList;

	class ResourcesPool;

	class Upload;

	class PipelineCache;

	class DeferredDeleter;

	class RenderContext {
	public:
		RenderContext();
		~RenderContext();
		RenderContext(const RenderContext& otherRenderContext) = delete;
		RenderContext& operator=(const RenderContext& otherRenderContext) = delete;
		RenderContext(RenderContext&& otherRenderContext) = delete;
		RenderContext& operator=(RenderContext&& otherRenderContext) = delete;

		void initRenderContext(const InitResource& initRes,const std::vector<std::string>& instanceExtensions);

		void recreateSwapchain(Extent2D extent);

		bool createBuffer(BufferResource& bufferRes);
		bool createUniformBuffer(std::vector<RHI::UniformBufferResource>& uniformBuffers);
		
		bool writeFrameDescriptorSet(const std::vector<UniformBufferResource>& uniformBuffers);
		bool writebindlessDescriptorSet(const std::vector<TextureResource>& textures, const SamplerResource& sampler, BufferHandle materialBuffer);

		bool createSampler(SamplerResource& samplerRes);
		PipelineHandle createGraphicsPipeline(const GraphicsPipeline& pipelineRes);

		bool createTexture(TextureResource& textureRes);
		bool uploadTexture(BufferHandle bufferHandle, const TextureResource& textureResource);
		void destroyTexture(TextureHandle textureHandle);

		void destroyBuffer(BufferHandle bufferHandle);

		void copyBuffer(BufferHandle copyBuffer, const void* data, std::uint64_t dataSize);
		void uploadBuffer(BufferHandle srcBufferHandle, BufferHandle dstBufferHandle,std::uint64_t bufferSize);

		// Return null means the swapchain is out of date,need to recreate swapchain
		std::optional<Frame> begin();
		// Return false means present failure,likely the swapchain is out of date;need to recreate swapchain
		bool end(Frame& frame);
	private:
		std::unique_ptr<Device> m_device{ nullptr };

		std::unique_ptr<Swapchain> m_swapchain{ nullptr };

		std::unique_ptr<FrameSync> m_frameSync{ nullptr };

		// One recording entry per frame-in-flight slot; lives as long as the device.
		std::vector<std::unique_ptr<CommandList>> m_commandLists;
		
    	std::unique_ptr<DeferredDeleter> m_deferredDeleter{ nullptr };

		std::unique_ptr<ResourcesPool> m_resourcesPool{ nullptr };

		std::unique_ptr<Upload> m_upload{ nullptr };

		std::unique_ptr<PipelineCache>m_pipelineCache{ nullptr };
	};
}
