#pragma once
#include<vulkan/vulkan.h>
#include"RHITypes.h"
#include<Logger.h>

#include<vector>

namespace RHI::Vulkan {

	// Transfer vulkan to user
	Format vkToUserFormat(VkFormat format);

	//Transfer user to vulkan
	VkBufferUsageFlags userToVK(BufferUsage bufferUsage);
	VkImageUsageFlags userToVK(TextureUsage textureUsage);
	VkImageAspectFlags userToVK(AspectFlags aspectFlags);
	VkVertexInputRate userToVK(VertexInputRate inputRate);
	VkImageLayout userToVKImageLayout(ResourceState state);
	VkPipelineStageFlags2 userToVKPipelineStage(ResourceState state);
	VkAccessFlags2 userToVKAccessMask(ResourceState state);
	VkAttachmentLoadOp userToVK(LoadOp loadOp);
	VkAttachmentStoreOp userToVK(StoreOp storeOp);
	VkShaderStageFlags userToVK(ShaderStageFlags shaderStage);
	VkMemoryPropertyFlags userToVK(MemoryProperty memoryUsage);
	VkFormat userToVK(Format format);
	VkPrimitiveTopology userToVK(PrimitiveTopology topology);
	VkDynamicState userToVK(DynamicState dynamic);
	VkCullModeFlags userToVK(CullMode cullMode);
	VkFrontFace userToVK(FrontFace frontFace);
	VkSampleCountFlagBits userToVK(SampleCount sampleCount);
	VkFilter userToVK(Filter filter);
	VkSamplerMipmapMode userToVK(SamplerMipmapMode mipmapMode);
	VkSamplerAddressMode userToVK(SamplerAddressMode addressMode);
	VkCompareOp userToVK(CompareOp compareOp);
	VkBorderColor userToVK(BorderColor borderColor);
	VkImageTiling userToVK(ImageTiling tiling);
	VkImageType userToVK(ImageType imageType);
	VkImageViewType userToVK(ImageViewType viewType);
	VkBool32 userBoolToVK(bool user);

	//Configure debug name tool class
	class DebugName {
	public:
		DebugName() = delete;
		DebugName(const DebugName& otherSetDebugName) = delete;
		DebugName& operator=(const DebugName& otherSetDebugName) = delete;

		//template instantiation to automatic deduction VkObjectType
		template<class T>struct VkObjectTraits;
		template<>struct VkObjectTraits<VkBuffer> {
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_BUFFER;
		};
		template<>struct VkObjectTraits<VkPipeline> {
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_PIPELINE;
		};
		template<>struct VkObjectTraits<VkPipelineLayout> {
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_PIPELINE_LAYOUT;
		};
		template<>struct VkObjectTraits<VkSemaphore>{
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_SEMAPHORE;
		};
		template<>struct VkObjectTraits<VkCommandBuffer>
		{
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_COMMAND_BUFFER;
		};
		template<>struct VkObjectTraits<VkDescriptorSetLayout> {
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT;
		};
		template<>struct VkObjectTraits<VkDescriptorPool> {
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_DESCRIPTOR_POOL;
		};
		template<>struct VkObjectTraits<VkSampler> {
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_SAMPLER;
		};
		template<>struct VkObjectTraits<VkImage> {
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_IMAGE;
		};
		template<>struct VkObjectTraits<VkImageView> {
			static constexpr VkObjectType Value = VK_OBJECT_TYPE_IMAGE_VIEW;
		};

		//Init tool class 
		static void init(VkDevice device)
		{
#ifndef NDEBUG
			m_device = device;
			m_vkSetDebugUtilsObjectNameEXT = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetDeviceProcAddr(device, "vkSetDebugUtilsObjectNameEXT"));
			if (m_vkSetDebugUtilsObjectNameEXT == nullptr)
			{
				WJ_LOG_INFO("no use m_vkSetDebugUtilsObjectNameEXT");
			}
#else
			(void)device;
#endif // !NDEBUG

		}

		//Deduce the object type from the given Vulkan handle.
		//Early-out in debug builds if the debugName,handle,or m_vkSetDebugUtilsObjectNameEXT function pointer is null.
		//No-op in non-debug builds
		template<class vkHandle>
		static void set(vkHandle handle, const char* debugName)
		{
#ifndef NDEBUG
			if (m_vkSetDebugUtilsObjectNameEXT == nullptr || handle == VK_NULL_HANDLE || !debugName)
				return;

			VkDebugUtilsObjectNameInfoEXT info{ VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT };
			info.objectHandle = reinterpret_cast<std::uint64_t>(handle);
			info.objectType = VkObjectTraits<vkHandle>::Value;
			info.pObjectName = debugName;

			m_vkSetDebugUtilsObjectNameEXT(m_device, &info);
#else
			(void)handle;
			(void)debugName;
#endif // !1
		}
	private:
#ifndef NDEBUG
		inline static VkDevice m_device = VK_NULL_HANDLE;
		inline static PFN_vkSetDebugUtilsObjectNameEXT m_vkSetDebugUtilsObjectNameEXT = nullptr;
#endif // !NDEBUG
	};

	//Generate hash key via FNV-1a,combine hashed using Boost's hash_combine
	inline std::uint64_t hashBytes(const void* data, std::size_t size, std::uint64_t seed = 14695981039346656037ull)
	{
		const auto* dataBytes = static_cast<const std::uint8_t*>(data);
		std::uint64_t hash = seed;
		for (std::size_t i = 0;i < size;++i)
		{
			hash ^= dataBytes[i];
			hash *= 1099511628211ull;
		}
		return hash;
	}
	inline void hashCombine(std::uint64_t& seed, std::uint64_t value)
	{
		seed ^= value + 0x9e3779b97f4a7c15 + (seed << 6) + (seed >> 2);
	}

	// Checks whether a handle entry is valid: slot in range, alive, and generation matches the handle
	template<class Handle, class Record>
	inline bool handleIsValid(const std::vector<Record>& records, Handle handle)
	{
		return handle.index < records.size()
			&& records[handle.index].alive
			&& records[handle.index].generation == handle.generation;
	}

	//Mapppine index
	template<class Record>
	inline std::uint32_t acquireIndex(std::vector<Record>& buffers)
	{
		for (std::uint32_t i = 0;i < buffers.size();++i)
		{
			if (buffers[i].alive)continue;
			auto& buffer = buffers[i];
			buffer.alive = true;
			buffer.generation += 1;
			return i;
		}
		//Since Cpp17,emplace_back direcrly returns a reference to the inserted element.
		//Prior to Cpp17
		/*
			buffers.emplace_back();
			auto& buffer = buffers.back;
		*/
		auto& buffer = buffers.emplace_back();
		buffer.alive = true;					
		buffer.generation = 1;
		return static_cast<std::uint32_t>(buffers.size() - 1);
	}
}