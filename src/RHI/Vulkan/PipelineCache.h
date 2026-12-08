#pragma once
#include<vulkan/vulkan.h>
#include<RHITypes.h>
#include<RHIResource.h>

#include<vector>
#include<unordered_map>

namespace RHI {
	struct PipelineRecord
	{
		VkPipeline pipeline{ VK_NULL_HANDLE };

		std::uint32_t generation{ UINT32_MAX };
		bool alive{ false };
	};

	class PipelineCache
	{
	public:
		PipelineCache(VkDevice device,const std::vector<VkDescriptorSetLayout>& setLayouts,const VkPushConstantRange& pushRange);
		~PipelineCache();

		PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline);

		bool pipelineIsValid(PipelineHandle pipelineHandle);
		VkPipeline getPipeline(PipelineHandle);

		const VkPipelineLayout getPipelineLayout()const { return m_pipelineLayout; }
	private:
		void createPipelineLayout(const std::vector<VkDescriptorSetLayout>& setLayouts, const VkPushConstantRange& pushRange);
		const std::vector<std::uint32_t> readShader(const std::filesystem::path& shaderFile);

		VkDevice m_device{ VK_NULL_HANDLE };

		std::vector<PipelineRecord> m_pipelines;

		std::unordered_map<std::uint64_t, PipelineHandle> m_pipelineCaches;

		VkPipelineLayout m_pipelineLayout{ VK_NULL_HANDLE };
	};
}