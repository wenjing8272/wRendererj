#pragma once
#include<vulkan/vulkan.h>
#include"Types.h"

#include<vector>
#include<unordered_map>

namespace RHI {
	struct PipelineRecord
	{
		VkPipeline pipeline{ VK_NULL_HANDLE };
		VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };
		std::vector<std::pair<std::string,std::string>> shaderName;

		std::uint32_t generation{ UINT32_MAX };
		bool alive{ false };
	};

	class PipelineCache
	{
	public:
		PipelineCache(VkDevice device);
		~PipelineCache();

		PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline);

		bool pipelineIsVaild(PipelineHandle pipelineHandle);
		VkPipeline getPipeline(PipelineHandle);
	private:
		void createPipelineLayout();
		const std::vector<std::uint32_t> readShader(const std::filesystem::path& shaderFile);

		VkDevice m_device{ VK_NULL_HANDLE };
		std::vector<PipelineRecord> m_pipelines;

		std::unordered_map<std::uint64_t, PipelineHandle> m_pipelineCaches;

		VkPipelineLayout m_pipelineLayout{ VK_NULL_HANDLE };
	};
}