#include"ResourcesPool.h"
#include"Common.hpp"
#include"DeferredDeleter.h"
#include<nlohmann/json.hpp>
#include<DescriptorLayout.h>

#include<Logger.h>

#include<cassert>
#include<stdexcept>
#include<fstream>

namespace RHI {

	using json = nlohmann::json;
	//Device::Device
	ResourcesPool::ResourcesPool(VkDevice device, 
								 VkCommandPool commandPool, 
								 VkQueue graphicsQueue,
								 VmaAllocator allocator,
								 DeferredDeleter& deferredDeleter):
	m_device(device),m_commandPool(commandPool),m_graphicsQueue(graphicsQueue),m_allocator(allocator),
	m_deferredDeleter(&deferredDeleter)
	{
		try 
		{
			std::ifstream file("Shaders/Common.json");
			assert(file.is_open() && "failed to open shader reflect json file");
			json root = json::parse(file);

			const json& params = root.at("parameters");

			std::unordered_map<std::uint32_t, std::vector<VkDescriptorSetLayoutBinding>> descriptorSetLayouts;

			//for (const auto& param : params)
			//{
			//	std::string name = param.at("name").get<std::string>();

			//	const auto& binding = param.at("binding");
			//	const std::string kind = binding.at("kind").get<std::string>();
			//	if (kind == "pushConstantBuffer")
			//	{
			//		std::cout << "push constant buffer" << '\n';
			//	}
			//	else if (kind == "descriptorTableSlot")
			//	{
			//		std::cout << "descriptor table slot" << '\n';
			//		VkDescriptorSetLayoutBinding layoutBinding{};
			//		layoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
			//		layoutBinding.binding = binding.at("index").get<std::uint32_t>();
			//		layoutBinding.descriptorCount = binding.value("count", 1);
			//		layoutBinding.descriptorType = JSONToVK(param.at("type").at("kind").get<std::string>());

			//		std::uint32_t set = binding.value("space", 0);
			//		descriptorSetLayouts[set].push_back(layoutBinding);
			//	}
			//	else
			//	{
			//		std::cout << "shader reflect json kind: " << kind << '\n';
			//	}
			//}

			//for (const auto& i : descriptorSetLayouts)
			//{
			//	VkDescriptorSetLayoutCreateInfo setLayoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
			//	setLayoutInfo.bindingCount = static_cast<std::uint32_t>(i.second.size());
			//	setLayoutInfo.pBindings = i.second.data();

			//	auto& setLayout = m_setLayouts.emplace_back();
			//	if (vkCreateDescriptorSetLayout(m_device, &setLayoutInfo, nullptr, &setLayout) != VK_SUCCESS)
			//	{
			//		throw std::runtime_error("Failed to create descriptor set layout");
			//	}
			//	DebugName::set(setLayout, "set layout");
			//}

			setLayouts.resize(2);
			assert(setLayouts.size() == 2);
			VkDescriptorSetLayoutBinding frameBindingInfo{};
			frameBindingInfo.binding = frameBinding;
			frameBindingInfo.descriptorCount = 1;
			frameBindingInfo.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			frameBindingInfo.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

			VkDescriptorSetLayoutCreateInfo uboSetInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
			uboSetInfo.bindingCount = 1;
			uboSetInfo.pBindings = &frameBindingInfo;

			auto& frameSetLayout = setLayouts[0];

			if (vkCreateDescriptorSetLayout(m_device, &uboSetInfo, nullptr, &frameSetLayout) != VK_SUCCESS)
			{
				WJ_LOG_FATAL("Failed to create ubo set layout");
			}

			DebugName::set(frameSetLayout, "frameSetLayout");

			std::vector<VkDescriptorSetLayoutBinding> bindlessInfo;
			bindlessInfo.resize(bindingNum);
			auto& samplerBindingInfo = bindlessInfo[samplerBinding];
			samplerBindingInfo.binding = samplerBinding;
			samplerBindingInfo.descriptorCount = 1;
			samplerBindingInfo.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			samplerBindingInfo.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

			auto& textureBindingInfo = bindlessInfo[textureBinding];
			textureBindingInfo.binding = textureBinding;
			textureBindingInfo.descriptorCount = MAX_TEXTURES;
			textureBindingInfo.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			textureBindingInfo.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

			auto& materialBindingInfo = bindlessInfo[materialBinding];
			materialBindingInfo.binding = materialBinding;
			materialBindingInfo.descriptorCount = 1;
			materialBindingInfo.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			materialBindingInfo.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

			WJ_LOG_DEBUG("bindless size: {}", bindlessInfo.size());
			
			VkDescriptorSetLayoutCreateInfo bindlessSetInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
			bindlessSetInfo.bindingCount = static_cast<std::uint32_t>(bindlessInfo.size());
			bindlessSetInfo.pBindings = bindlessInfo.data();

			auto& bindlessSetLayout = setLayouts[1];

			if (vkCreateDescriptorSetLayout(m_device, &bindlessSetInfo, nullptr, &bindlessSetLayout) != VK_SUCCESS)
			{
				WJ_LOG_FATAL("Failed to create bindless set layout");
			}

			DebugName::set(bindlessSetLayout, "bindlessSetLayout");

			std::vector<VkDescriptorPoolSize> descriptorPoolSizes;
			descriptorPoolSizes.resize(bindingNum + frameBindingNum);

			auto& frameDescriptorSize = descriptorPoolSizes[frameBinding];
			frameDescriptorSize.descriptorCount = MAX_FRAMES_IN_FLIGHT;
			frameDescriptorSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

			auto& samplerDescriptorSize = descriptorPoolSizes[samplerBinding + frameBindingNum];
			samplerDescriptorSize.descriptorCount = MAX_FRAMES_IN_FLIGHT;
			samplerDescriptorSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

			auto& textureDescriptorSize = descriptorPoolSizes[textureBinding + frameBindingNum];
			textureDescriptorSize.descriptorCount = MAX_FRAMES_IN_FLIGHT;
			textureDescriptorSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

			auto& materialDescriptorSize = descriptorPoolSizes[materialBinding + frameBindingNum];
			materialDescriptorSize.descriptorCount = 1;
			materialDescriptorSize.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

			VkDescriptorPoolCreateInfo descriptorPoolInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
			descriptorPoolInfo.maxSets = (2 * descriptorPoolSizes.size() - 1) > 0 ? static_cast<std::uint32_t>(2 * descriptorPoolSizes.size() - 1) : 0;
			descriptorPoolInfo.poolSizeCount = static_cast<std::uint32_t>(descriptorPoolSizes.size());
			descriptorPoolInfo.pPoolSizes = descriptorPoolSizes.data();

			if (vkCreateDescriptorPool(m_device, &descriptorPoolInfo, nullptr, &descriptorPool) != VK_SUCCESS)
			{
				WJ_LOG_FATAL("Failed to create descriptor pool");
			}
			DebugName::set(descriptorPool, "descriptorPool");

			pushRange.stageFlags = userToVK(inPushConstantRange.stage);
			pushRange.offset = inPushConstantRange.offset;
			pushRange.size = inPushConstantRange.size;
		}
		catch (...)
		{
			destroy();
			throw;
		}
	}
	ResourcesPool::~ResourcesPool()
	{
		destroy();
	}

	void ResourcesPool::destroy()
	{ 
		WJ_LOG_DEBUG("destroy resources pool");
		for (auto& buffer : m_buffers)
		{
			if (buffer.alive)
				vmaDestroyBuffer(m_allocator, buffer.buffer, buffer.allocation);
		}
		WJ_LOG_DEBUG("set layout size: {}", setLayouts.size());
		for (auto& setLayout : setLayouts)
		{
			if (setLayout != VK_NULL_HANDLE)
			{
				vkDestroyDescriptorSetLayout(m_device, setLayout, nullptr);
			}
		}
		WJ_LOG_DEBUG("sampler size: {}", m_samplers.size());
		for (auto& sampler : m_samplers)
		{
			if (sampler.sampler != VK_NULL_HANDLE)
			{
				vkDestroySampler(m_device, sampler.sampler, nullptr);
			}
		}
		for (auto& image : m_images)
		{
			if (image.image != VK_NULL_HANDLE)
			{
				vmaDestroyImage(m_allocator, image.image, image.allocation);
			}
			if (image.imageView != VK_NULL_HANDLE)
			{
				vkDestroyImageView(m_device, image.imageView, nullptr);
			}
		}
		if (descriptorPool != VK_NULL_HANDLE)
		{
			vkDestroyDescriptorPool(m_device, descriptorPool, nullptr);
		}
	}

	VkDescriptorType ResourcesPool::JSONToVK(const std::string& type)
	{
		return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	}

	bool ResourcesPool::createBuffer(BufferResource& bufferRes)
	{
		const auto index = acquireIndex(m_buffers);
		auto& bufferRecord = m_buffers[index];

		VkBufferCreateInfo bufferInfo{};
		bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		bufferInfo.size = bufferRes.size;
		bufferInfo.usage = userToVK(bufferRes.usage);
		bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		VmaAllocationCreateInfo allocationCreateInfo{};
		if (userToVK(bufferRes.property) & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
		{
			WJ_LOG_DEBUG("device local: {}", index);
			allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;
		}
		else
		{
			WJ_LOG_DEBUG("host visible: {}", index);
			allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;
			allocationCreateInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		}

		VmaAllocationInfo allocationInfo{};
		auto result = vmaCreateBuffer(m_allocator, &bufferInfo, &allocationCreateInfo, &bufferRecord.buffer, &bufferRecord.allocation, &allocationInfo);
		if (result != VK_SUCCESS)
		{
			bufferRecord.alive = false;
			return false;
		}
		bufferRecord.mapped = allocationInfo.pMappedData;
		bufferRecord.size = bufferRes.size;

		DebugName::set(bufferRecord.buffer, bufferRes.debugName);

		bufferRes.handle = { index,bufferRecord.generation };
		return true;
	}

	bool ResourcesPool::createUniformBuffer(std::vector<RHI::UniformBufferResource>& uniformBuffers)
	{
		for (std::size_t i = 0;i < uniformBuffers.size();++i)
		{
			const auto index = acquireIndex(m_buffers);
			auto& bufferRecord = m_buffers[index];

			VkBufferCreateInfo bufferInfo{};
			bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
			bufferInfo.size = uniformBuffers[i].size;
			bufferInfo.usage = userToVK(uniformBuffers[i].usage);
			bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

			VmaAllocationCreateInfo allocationCreateInfo{};
			if (userToVK(uniformBuffers[i].property) & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
			{
				WJ_LOG_DEBUG("device local: {}", index);
				allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;
			}
			else
			{
				WJ_LOG_DEBUG("host visible: {}", index);
				allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;
				allocationCreateInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
			}

			VmaAllocationInfo allocationInfo{};
			auto result = vmaCreateBuffer(m_allocator, &bufferInfo, &allocationCreateInfo, &bufferRecord.buffer, &bufferRecord.allocation, &allocationInfo);
			if (result != VK_SUCCESS)
			{
				bufferRecord.alive = false;
				return false;
			}
			bufferRecord.mapped = allocationInfo.pMappedData;
			uniformBuffers[i].mapped = bufferRecord.mapped;
			bufferRecord.size = uniformBuffers[i].size;

			DebugName::set(bufferRecord.buffer, uniformBuffers[i].debugName);

			uniformBuffers[i].handle = {index,bufferRecord.generation};
		}
		return true;
	}

	bool ResourcesPool::createSampler(SamplerResource& samplerRes)
	{
		const auto index = acquireIndex(m_samplers);
		auto& samplerRecord = m_samplers[index];
		VkSamplerCreateInfo samplerInfo{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
		samplerInfo.magFilter = userToVK(samplerRes.magFilter);
		samplerInfo.minFilter = userToVK(samplerRes.minFilter);
		samplerInfo.addressModeU = userToVK(samplerRes.addressU);
		samplerInfo.addressModeV = userToVK(samplerRes.addressV);
		samplerInfo.addressModeW = userToVK(samplerRes.addressW);
		samplerInfo.anisotropyEnable = userBoolToVK(samplerRes.anisotropyEnable);
		samplerInfo.maxAnisotropy = samplerRes.maxAnisotropy;
		samplerInfo.borderColor = userToVK(samplerRes.borderColor);
		samplerInfo.unnormalizedCoordinates = userBoolToVK(samplerRes.unnormalizedCoordinates);
		samplerInfo.compareEnable = userBoolToVK(samplerRes.compareEnable);
		samplerInfo.compareOp = userToVK(samplerRes.compareOp);
		samplerInfo.mipmapMode = userToVK(samplerRes.mipmapMode);
		samplerInfo.mipLodBias = samplerRes.mipLodBias;
		samplerInfo.minLod = samplerRes.minLod;
		samplerInfo.maxLod = samplerRes.maxLod;
		if (vkCreateSampler(m_device, &samplerInfo, nullptr, &samplerRecord.sampler) != VK_SUCCESS)
		{
			return false;
		}
		DebugName::set(samplerRecord.sampler, samplerRes.debugName);
		samplerRecord.alive = true;
		samplerRes.handle = { index,samplerRecord.generation };
		return true;
	}

	bool ResourcesPool::createTexture(TextureResource& textureRes)
	{
		std::uint32_t imageIndex = acquireIndex(m_images);
		auto& imageRecord = m_images[imageIndex];

		VkImageCreateInfo imageInfo{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
		imageInfo.extent = { .width = textureRes.extent.width,.height = textureRes.extent.height,.depth = textureRes.depth };
		imageInfo.tiling = userToVK(textureRes.tiling);
		imageInfo.arrayLayers = textureRes.numLayer;
		imageInfo.mipLevels = textureRes.numMip;
		imageInfo.imageType = userToVK(textureRes.dimension);
		imageInfo.usage = userToVK(textureRes.usage);
		imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		VmaAllocationCreateInfo allocationCreateInfo{};
		if (userToVK(textureRes.property) & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
		{
			WJ_LOG_DEBUG("device local: {}", imageIndex);
			allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;
		}
		else
		{
			WJ_LOG_DEBUG("host visible: {}", imageIndex);
			allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;
			allocationCreateInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		}

		VmaAllocationInfo allocationInfo{};
		auto result = vmaCreateImage(m_allocator, &imageInfo, &allocationCreateInfo, &imageRecord.image, &imageRecord.allocation, &allocationInfo);

		if (result != VK_SUCCESS)
		{
			imageRecord.alive = false;
			return false;
		}
		DebugName::set(imageRecord.image, textureRes.debugName);

		VkImageViewCreateInfo viewInfo{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
		viewInfo.image = imageRecord.image;
		viewInfo.viewType = userToVK(textureRes.viewType);
		viewInfo.format = userToVK(textureRes.format);
		viewInfo.subresourceRange = { .aspectMask = userToVK(textureRes.aspect), .baseMipLevel = 0, .levelCount = textureRes.numMip, .baseArrayLayer = 0, .layerCount = textureRes.numLayer };
		
		if(vkCreateImageView(m_device, &viewInfo, nullptr, &imageRecord.imageView) != VK_SUCCESS)
		{
			imageRecord.alive = false;
			if (imageRecord.image != VK_NULL_HANDLE)
			{
				vmaDestroyImage(m_allocator, imageRecord.image, imageRecord.allocation);
			}
			return false;
		}
		const std::string viewDebugName = textureRes.debugName + std::string("_view");
		DebugName::set(imageRecord.imageView, viewDebugName.c_str());

		textureRes.handle = { imageIndex,imageRecord.generation };

		return true;
	}

	void ResourcesPool::copyBuffer(BufferHandle copyBuffer, const void* data, VkDeviceSize dataSize)
	{
		auto& buffer = m_buffers[copyBuffer.index];
		assert(dataSize == buffer.size && buffer.alive && buffer.generation == copyBuffer.generation && "buffer has not valid");
		if (buffer.mapped == nullptr)
		{
			WJ_LOG_FATAL("host visible buffer no mapped memory");
		}
		memcpy(m_buffers[copyBuffer.index].mapped, data, dataSize);
	}
	bool ResourcesPool::isBufferValid(BufferHandle bufferHandle)
	{
		if (bufferHandle.index >= m_buffers.size())return false;
		return m_buffers[bufferHandle.index].alive && m_buffers[bufferHandle.index].generation == bufferHandle.generation;
	}
	VkBuffer ResourcesPool::getBuffer(BufferHandle bufferHandle)
	{
		return m_buffers[bufferHandle.index].buffer;
	}

	bool ResourcesPool::isSamplerValid(SamplerHandle samplerHandle)
	{
		if (samplerHandle.index >= m_samplers.size())return false;
		return m_samplers[samplerHandle.index].generation == samplerHandle.generation && m_samplers[samplerHandle.index].alive;
	}
	bool ResourcesPool::isTextureValid(TextureHandle textureHandle)
	{
		if (textureHandle.index >= m_images.size())return false;
		return m_images[textureHandle.index].generation == textureHandle.generation && m_images[textureHandle.index].alive;
	}
	void ResourcesPool::destroyBuffer(BufferHandle bufferHandle, std::uint64_t retireValue)
	{
		if (!isBufferValid(bufferHandle))return;
		auto& buffer = m_buffers[bufferHandle.index];
		// 句柄立即失效，槽位可被 acquireIndex 复用（generation 自增）；
		// 真实对象按值捕获捕获进删除队列，不会误删复用后的新 buffer
		const VkBuffer vkBuffer = buffer.buffer;
		const VmaAllocation allocation = buffer.allocation;
		buffer.alive = false;
		buffer.buffer = VK_NULL_HANDLE;
		buffer.allocation = VK_NULL_HANDLE;
		buffer.mapped = nullptr;

		m_deferredDeleter->push(retireValue, [allocator = m_allocator, vkBuffer, allocation]() {
			vmaDestroyBuffer(allocator, vkBuffer, allocation);
		});
	}

	void ResourcesPool::destroyTexture(TextureHandle textureHandle, std::uint64_t retireValue)
	{
		if (!isTextureValid(textureHandle))return;
		auto& texture = m_images[textureHandle.index];

		const VkImage vkImage = texture.image;
		const VkImageView vkImageView = texture.imageView;
		const VmaAllocation allocation = texture.allocation;

		texture.alive = false;
		texture.image = VK_NULL_HANDLE;
		texture.imageView = VK_NULL_HANDLE;
		texture.allocation = VK_NULL_HANDLE;

		m_deferredDeleter->push(retireValue, [device = m_device,allocator = m_allocator, vkImage, vkImageView, allocation]
			{
				vmaDestroyImage(allocator, vkImage, allocation);
				vkDestroyImageView(device, vkImageView, nullptr);
			}
		);
	}

	bool ResourcesPool::writeFrameDescriptorSet(const std::vector<UniformBufferResource>& uniformBuffers)
	{
		assert(uniformBuffers.size() == MAX_FRAMES_IN_FLIGHT && "uniform size != MAX_FRAMES_IN_FLIGHT");
		frameDescriptorSet.resize(MAX_FRAMES_IN_FLIGHT);
		std::vector<VkDescriptorSetLayout> frameSetLayouts(MAX_FRAMES_IN_FLIGHT, setLayouts[setFrame]);
		VkDescriptorSetAllocateInfo frameSetInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
		frameSetInfo.descriptorPool = descriptorPool;
		frameSetInfo.descriptorSetCount = MAX_FRAMES_IN_FLIGHT;
		frameSetInfo.pSetLayouts = frameSetLayouts.data();

		vkAllocateDescriptorSets(m_device, &frameSetInfo, frameDescriptorSet.data());

		for (std::uint32_t i = 0;i < MAX_FRAMES_IN_FLIGHT;++i)
		{
			if (!isBufferValid(uniformBuffers[i].handle))
			{
				return false;
			}
			VkDescriptorBufferInfo bufferInfo{};
			bufferInfo.offset = 0;
			bufferInfo.buffer = m_buffers[uniformBuffers[i].handle.index].buffer;
			bufferInfo.range = uniformBuffers[i].size;

			VkWriteDescriptorSet descriptorWrite{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
			descriptorWrite.descriptorCount = 1;
			descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			descriptorWrite.dstArrayElement = 0;
			descriptorWrite.dstBinding = frameBinding;
			descriptorWrite.dstSet = frameDescriptorSet[i];
			descriptorWrite.pBufferInfo = &bufferInfo;

			VkCopyDescriptorSet copyDescriptor{VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET};

			vkUpdateDescriptorSets(m_device, 1, &descriptorWrite, 0, nullptr);
		}

		return true;
	}

	bool ResourcesPool::writeTextureDescriptor(const std::vector<TextureResource>& textures, const SamplerResource& sampler)
	{
		assert(setLayouts.size() == 2);
		if (!isSamplerValid(sampler.handle))return false;
		bindlessDescriptorSets.resize(MAX_FRAMES_IN_FLIGHT);
		std::vector<VkDescriptorSetLayout> bindlessSetLayouts(MAX_FRAMES_IN_FLIGHT, setLayouts[setBindless]);
		VkDescriptorSetAllocateInfo bindlessSetInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
		bindlessSetInfo.descriptorPool = descriptorPool;
		bindlessSetInfo.descriptorSetCount = MAX_FRAMES_IN_FLIGHT;
		bindlessSetInfo.pSetLayouts = bindlessSetLayouts.data();

		vkAllocateDescriptorSets(m_device, &bindlessSetInfo, bindlessDescriptorSets.data());
		for (std::uint32_t i = 0;i < MAX_FRAMES_IN_FLIGHT;++i)
		{
			std::vector<VkDescriptorImageInfo> textureInfos;
			for (const auto& texture : textures)
			{
				if (!isTextureValid(texture.handle))
				{
					return false;
				}
				textureInfos.emplace_back(
					VkDescriptorImageInfo{
						.sampler = m_samplers[sampler.handle.index].sampler,
						.imageView = m_images[texture.handle.index].imageView,
						.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
					}
				);
			}

			VkWriteDescriptorSet writeTexture{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
			writeTexture.descriptorCount = static_cast<std::uint32_t>(textureInfos.size());
			writeTexture.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			writeTexture.dstArrayElement = 1;
			writeTexture.dstBinding = textureBinding;
			writeTexture.dstSet = bindlessDescriptorSets[i];
			writeTexture.pImageInfo = textureInfos.data();
		
			vkUpdateDescriptorSets(m_device, 1, &writeTexture, 0, nullptr);
		}

		return true;
	}
}
