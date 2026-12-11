#include"ResourcesPool.h"
#include"Common.hpp"
#include"DeferredDeleter.h"
#include<DescriptorLayout.h>

#include<Logger.h>

#include<cassert>
#include<stdexcept>
#include<fstream>
#include<array>

namespace RHI::Vulkan {
	//Device::Device
	ResourcesPool::ResourcesPool(VkDevice device,
								 VkCommandPool commandPool,
								 VkQueue graphicsQueue,
								 VmaAllocator allocator,
								 DeferredDeleter& deferredDeleter,
								 std::uint32_t graphicsFamily,
								 std::uint32_t transferFamily):
	m_device(device),m_commandPool(commandPool),m_graphicsQueue(graphicsQueue),m_allocator(allocator),
	m_deferredDeleter(&deferredDeleter),
	m_families{ graphicsFamily, transferFamily },
	m_concurrent(graphicsFamily != transferFamily)
	{
		try 
		{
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
			bindlessInfo.resize(bindlessNum);
			auto& samplerBindingInfo = bindlessInfo[samplerBinding];
			samplerBindingInfo.binding = samplerBinding;
			samplerBindingInfo.descriptorCount = MAX_SAMPLERS;
			samplerBindingInfo.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
			samplerBindingInfo.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

			auto& textureBindingInfo = bindlessInfo[textureBinding];
			textureBindingInfo.binding = textureBinding;
			textureBindingInfo.descriptorCount = MAX_TEXTURES;
			textureBindingInfo.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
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
			descriptorPoolSizes.resize(bindlessNum + frameBindingNum);

			auto& frameDescriptorSize = descriptorPoolSizes[frameBinding];
			frameDescriptorSize.descriptorCount = MAX_FRAMES_IN_FLIGHT;
			frameDescriptorSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

			auto& samplerDescriptorSize = descriptorPoolSizes[samplerBinding + frameBindingNum];
			samplerDescriptorSize.descriptorCount = MAX_SAMPLERS;
			samplerDescriptorSize.type = VK_DESCRIPTOR_TYPE_SAMPLER;

			auto& textureDescriptorSize = descriptorPoolSizes[textureBinding + frameBindingNum];
			textureDescriptorSize.descriptorCount = MAX_TEXTURES;
			textureDescriptorSize.type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;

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

			assert(setLayouts.size() == 2);
			frameDescriptorSet.resize(MAX_FRAMES_IN_FLIGHT);
			std::vector<VkDescriptorSetLayout> frameSetLayouts(MAX_FRAMES_IN_FLIGHT, setLayouts[setFrame]);
			VkDescriptorSetAllocateInfo frameSetInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
			frameSetInfo.descriptorPool = descriptorPool;
			frameSetInfo.descriptorSetCount = MAX_FRAMES_IN_FLIGHT;
			frameSetInfo.pSetLayouts = frameSetLayouts.data();

			if (vkAllocateDescriptorSets(m_device, &frameSetInfo, frameDescriptorSet.data()) != VK_SUCCESS)
			{
				WJ_LOG_ERROR("Failed to allocate frame descriptor sets");
			}

			std::vector<VkDescriptorSetLayout> bindlessSetLayouts(MAX_FRAMES_IN_FLIGHT, setLayouts[setBindless]);
			VkDescriptorSetAllocateInfo bindlessSetAllocateInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
			bindlessSetAllocateInfo.descriptorPool = descriptorPool;
			bindlessSetAllocateInfo.descriptorSetCount = 1;
			bindlessSetAllocateInfo.pSetLayouts = bindlessSetLayouts.data();

			if (vkAllocateDescriptorSets(m_device, &bindlessSetAllocateInfo, &bindlessDescriptorSet) != VK_SUCCESS)
			{
				WJ_LOG_ERROR("Failed to create bindless set");
			}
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
			// 外部图像（交换链）的 VkImage/VkImageView 由 Swapchain 销毁，这里只跳过
			if (!image.ownsImage) continue;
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

		const bool deviceLocal = (userToVK(bufferRes.property) & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) != 0;
		if (deviceLocal && m_concurrent)
		{
			bufferInfo.sharingMode = VK_SHARING_MODE_CONCURRENT;
			bufferInfo.queueFamilyIndexCount = 2;
			bufferInfo.pQueueFamilyIndices = m_families;
		}
		else
		{
			bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		}

		bufferRecord.property = deviceLocal? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT:VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;

		VmaAllocationCreateInfo allocationCreateInfo{};
		if (deviceLocal)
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
		imageRecord.ownsImage = true;

		VkImageCreateInfo imageInfo{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
		imageInfo.extent = { .width = textureRes.extent.width,.height = textureRes.extent.height,.depth = textureRes.depth };
		imageInfo.tiling = userToVK(textureRes.tiling);
		imageInfo.format = userToVK(textureRes.format);
		imageInfo.samples = userToVK(textureRes.sample);
		imageInfo.arrayLayers = textureRes.numLayer;
		imageInfo.mipLevels = textureRes.numMip;
		imageInfo.imageType = userToVK(textureRes.dimension);
		imageInfo.usage = userToVK(textureRes.usage);
		if (m_concurrent)
		{
			imageInfo.sharingMode = VK_SHARING_MODE_CONCURRENT;
			imageInfo.queueFamilyIndexCount = 2;
			imageInfo.pQueueFamilyIndices = m_families;
		}
		else
		{
			imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		}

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
		if (!isBufferValid(copyBuffer))
		{
			WJ_LOG_FATAL("copyBuffer: invalid buffer handle");
		}
		auto& buffer = m_buffers[copyBuffer.index];
		if (dataSize != buffer.size)
		{
			WJ_LOG_FATAL("copyBuffer: size mismatch, buffer = {}, data = {}", buffer.size, dataSize);
		}
		if (data == nullptr)
		{
			WJ_LOG_FATAL("copyBuffer: null data");
		}
		if (buffer.mapped == nullptr)
		{
			WJ_LOG_FATAL("copyBuffer: buffer is not host visible");
		}
		memcpy(buffer.mapped, data, dataSize);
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
		// 外部图像只注销句柄，销毁由持有者负责
		if (!m_images[textureHandle.index].ownsImage)
		{
			unregisterExternalTexture(textureHandle);
			return;
		}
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

			vkUpdateDescriptorSets(m_device, 1, &descriptorWrite, 0, nullptr);
		}

		return true;
	}

	bool ResourcesPool::writebindlessDescriptorSet(const std::vector<TextureResource>& textures, const SamplerResource& sampler,BufferHandle materialBuffer)
	{
		std::array<VkWriteDescriptorSet, bindlessNum> writeSets;
		
		std::uint32_t writeCount = 0;

		if (!isSamplerValid(sampler.handle))
		{
			return false;
		}
		VkDescriptorImageInfo samplerInfo{
			.sampler = m_samplers[sampler.handle.index].sampler,
			.imageView = VK_NULL_HANDLE,
			.imageLayout = VK_IMAGE_LAYOUT_UNDEFINED
		};
		VkWriteDescriptorSet writeSampler{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
		writeSampler.descriptorCount = 1;
		writeSampler.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
		writeSampler.dstArrayElement = 0;
		writeSampler.dstBinding = samplerBinding;
		writeSampler.dstSet = bindlessDescriptorSet;
		writeSampler.pImageInfo = &samplerInfo;
		writeSets[writeCount++] = writeSampler;

		std::vector<VkDescriptorImageInfo> textureInfos;
		for (const auto& texture : textures)
		{
			if (!isTextureValid(texture.handle))
			{
				return false;
			}
			textureInfos.emplace_back(
				VkDescriptorImageInfo{
					.sampler = VK_NULL_HANDLE,
					.imageView = m_images[texture.handle.index].imageView,
					.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
				}
			);
		}
		VkWriteDescriptorSet writeTexture{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
		writeTexture.descriptorCount = static_cast<std::uint32_t>(textureInfos.size());
		writeTexture.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
		writeTexture.dstArrayElement = 0;
		writeTexture.dstBinding = textureBinding;
		writeTexture.dstSet = bindlessDescriptorSet;
		writeTexture.pImageInfo = textureInfos.data();
		writeSets[writeCount++] = writeTexture;

		if (!isBufferValid(materialBuffer))
		{
			return false;
		}
		VkDescriptorBufferInfo materialBufferInfo{
			.buffer = m_buffers[materialBuffer.index].buffer,
			.offset = 0,
			.range = VK_WHOLE_SIZE
		};
		VkWriteDescriptorSet writeMaterial{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
		writeMaterial.descriptorCount = 1;
		writeMaterial.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		writeMaterial.dstArrayElement = 0;
		writeMaterial.dstBinding = materialBinding;
		writeMaterial.dstSet = bindlessDescriptorSet;
		writeMaterial.pBufferInfo = &materialBufferInfo;
		writeSets[writeCount++] = writeMaterial;

		vkUpdateDescriptorSets(m_device, writeCount, writeSets.data(), 0, nullptr);

		return true;
	}

	void* ResourcesPool::getMapped(BufferHandle bufferHandle)
	{
		if (!isBufferValid(bufferHandle))return nullptr;
		return m_buffers[bufferHandle.index].mapped;
	}

	void ResourcesPool::destroySampler(SamplerHandle samplerHandle, std::uint64_t retireValue)
	{
		if (!isSamplerValid(samplerHandle))return;
		auto& sampler = m_samplers[samplerHandle.index];
		const VkSampler vkSampler = sampler.sampler;
		sampler.alive = false;
		sampler.sampler = VK_NULL_HANDLE;

		m_deferredDeleter->push(retireValue, [device = m_device, vkSampler]() {
			vkDestroySampler(device, vkSampler, nullptr);
		});
	}

	TextureHandle ResourcesPool::registerExternalTexture(VkImage image, VkImageView imageView)
	{
		const auto index = acquireIndex(m_images);
		auto& record = m_images[index];
		record.image = image;
		record.imageView = imageView;
		record.allocation = VK_NULL_HANDLE;
		record.ownsImage = false;
		return { index, record.generation };
	}

	void ResourcesPool::unregisterExternalTexture(TextureHandle textureHandle)
	{
		if (!isTextureValid(textureHandle))return;
		auto& record = m_images[textureHandle.index];
		record.alive = false;
		record.image = VK_NULL_HANDLE;
		record.imageView = VK_NULL_HANDLE;
		record.ownsImage = true;
	}
}
