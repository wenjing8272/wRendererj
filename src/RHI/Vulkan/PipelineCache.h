#pragma once
#include<vulkan/vulkan.h>
#include"Types.h"

#include<vector>
#include<unordered_map>

namespace RHI {
	struct ShaderRecord 
	{
		VkShaderModule shaderModule{ VK_NULL_HANDLE };
		std::vector<VkDescriptorSetLayout> setLayout;
		VkPushConstantRange pushConstant{};

		bool alive{ false };
		std::uint32_t generation{ UINT32_MAX };
	};

	struct ShaderReflectInfo {
		std::uint32_t set;
		std::uint32_t binding;
	};

	struct PipelineRecord
	{
		VkPipeline pipeline{ VK_NULL_HANDLE };
		VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };

		std::uint32_t generation{ UINT32_MAX };
		bool alive{ false };
	};

	class PipelineCache
	{
	public:
		PipelineCache(VkDevice device);
		~PipelineCache();

		ShaderHandle createShader(const std::vector<std::uint32_t>& shaderCode);
		PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline,VkFormat format);

		PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline, std::filesystem::path shaderFile);

		bool pipelineIsVaild(PipelineHandle pipelineHandle);
		VkPipeline getPipeline(PipelineHandle);
	private:
		VkDevice m_device{ VK_NULL_HANDLE };

		std::vector<ShaderRecord> m_shaders;
		std::vector<PipelineRecord> m_pipelines;

		std::vector<ShaderReflectInfo> m_shaderReflects;

		std::unordered_map<std::uint64_t, ShaderHandle> m_shaderCaches;
		std::unordered_map<std::uint64_t, PipelineHandle> m_pipelineCaches;

	};
}