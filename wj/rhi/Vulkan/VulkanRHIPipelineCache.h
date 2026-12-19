#pragma once
#include<vulkan/vulkan.h>
#include<RHITypes.h>
#include<RHIResource.h>

#include<vector>

namespace RHI::Vulkan {
	class VulkanRHIDeferredDeleter;

	struct VulkanRHIPipelineRecord
	{
		VkPipeline pipeline{ VK_NULL_HANDLE };

		std::uint32_t generation{ UINT32_MAX };
		bool alive{ false };
	};

	class VulkanRHIPipelineCache
	{
	public:
		VulkanRHIPipelineCache(VkDevice device, const std::vector<VkDescriptorSetLayout>& setLayouts,
			const VkPushConstantRange& pushRange, VulkanRHIDeferredDeleter& deferredDeleter);
		~VulkanRHIPipelineCache();

		PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline);

		PipelineHandle createComputePipeline(const ComputePipeline& computePipeline);
		// The handle is invalidated immediately; the VkPipeline is destroyed once the timeline passes retireValue
		void destroyPipeline(PipelineHandle pipelineHandle, std::uint64_t retireValue);

		bool pipelineIsValid(PipelineHandle pipelineHandle);
		VkPipeline getPipeline(PipelineHandle);

		const VkPipelineLayout getPipelineLayout()const { return m_pipelineLayout; }
	private:
		void createPipelineLayout(const std::vector<VkDescriptorSetLayout>& setLayouts, const VkPushConstantRange& pushRange);
		std::vector<std::uint32_t> readShader(const std::filesystem::path& shaderFile);

		VkDevice m_device{ VK_NULL_HANDLE };
		VulkanRHIDeferredDeleter* m_deferredDeleter{ nullptr };

		std::vector<VulkanRHIPipelineRecord> m_pipelines;

		VkPipelineLayout m_pipelineLayout{ VK_NULL_HANDLE };
	};
}
