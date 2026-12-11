#pragma once
#include<vulkan/vulkan.h>
#include<RHITypes.h>
#include<RHIResource.h>

#include<vector>

namespace RHI::Vulkan {
	class DeferredDeleter;

	struct PipelineRecord
	{
		VkPipeline pipeline{ VK_NULL_HANDLE };

		std::uint32_t generation{ UINT32_MAX };
		bool alive{ false };
	};

	class PipelineCache
	{
	public:
		PipelineCache(VkDevice device, const std::vector<VkDescriptorSetLayout>& setLayouts,
			const VkPushConstantRange& pushRange, DeferredDeleter& deferredDeleter);
		~PipelineCache();

		PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline);
		// 句柄立即失效，VkPipeline 延迟到时间线越过 retireValue 再销毁
		void destroyPipeline(PipelineHandle pipelineHandle, std::uint64_t retireValue);

		bool pipelineIsValid(PipelineHandle pipelineHandle);
		VkPipeline getPipeline(PipelineHandle);

		const VkPipelineLayout getPipelineLayout()const { return m_pipelineLayout; }
	private:
		void createPipelineLayout(const std::vector<VkDescriptorSetLayout>& setLayouts, const VkPushConstantRange& pushRange);
		const std::vector<std::uint32_t> readShader(const std::filesystem::path& shaderFile);

		VkDevice m_device{ VK_NULL_HANDLE };
		DeferredDeleter* m_deferredDeleter{ nullptr };

		std::vector<PipelineRecord> m_pipelines;

		VkPipelineLayout m_pipelineLayout{ VK_NULL_HANDLE };
	};
}