//
#include"platform/WindowManager.h"
#include"platform/Input.h"
#include"RHITypes.h"
#include"DescriptorLayout.h"
#include"RHIDevice.h"
#include"RHICommandList.h"
#include<Camera.h>
#include<SceneManager.h>
#include<Logger.h>

//#include <iostream>
//#include<filesystem>
//#include<fstream>
#include<vector>
#include<string>
//#include<unordered_map>
//#include<thread>
#include<chrono>
#include<cstring>

struct LoggerGuard {
	explicit LoggerGuard(LogOptions& logOp)
	{
		LogSystem::init(logOp);
	}
	~LoggerGuard()
	{
		LogSystem::shutdown();
	}
};

constexpr float veraticy = 2.0f;

int main()
{
	LogOptions logOp;
	LoggerGuard guard(logOp);

	WJ_LOG_INFO("init renderer");

	try {
		Scene::SceneManager manager{};
		manager.loadglTF("Asset/DamagedHelmet/DamagedHelmet.gltf");
		bool swapchainDirty = false;
		wrj::WindowManager windowManager(1920, 1080);
		windowManager.createWindow();
		auto initFramebufferSize = windowManager.getFramebufferSize();
		Scene::Camera camera{ initFramebufferSize.width,initFramebufferSize.height };
		RHI::InitResource initRes{};
		initRes.native = windowManager.getNativeResources();
		initRes.frameBufferWidth = initFramebufferSize.width;
		initRes.frameBufferHeight = initFramebufferSize.height;
		initRes.appName = " wRenderj";
		initRes.instanceExtensions = windowManager.getRequiredInstanceExtensions();
		auto device = RHI::createRHIDevice(initRes);
		if (!device)
		{
			WJ_LOG_ERROR("Failed to create rhi device");
			return -1;
		}

		std::vector<RHI::DynamicState> dynamics = { RHI::DynamicState::Viewport,RHI::DynamicState::Scissor };

		auto stagingVertex = device->createBuffer({
			.size = manager.getVertexSize(),
			.usage = RHI::BufferUsage::TransferSrc,
			.property = RHI::MemoryProperty::HostVisible
			}, manager.getVertexData());
		auto stagingIndex = device->createBuffer({
			.size = manager.getIndexSize(),
			.usage = RHI::BufferUsage::TransferSrc,
			.property = RHI::MemoryProperty::HostVisible
			}, manager.getIndexData());

		auto vertexBuffer = device->createBuffer({
			.size = manager.getVertexSize(),
			.usage = RHI::BufferUsage::TransferDst | RHI::BufferUsage::VertexBuffer,
			.property = RHI::MemoryProperty::DeviceLocal
			});
		auto indexBuffer = device->createBuffer({
			.size = manager.getIndexSize(),
			.usage = RHI::BufferUsage::IndexBuffer | RHI::BufferUsage::TransferDst,
			.property = RHI::MemoryProperty::DeviceLocal
			});
		device->uploadBuffer(stagingVertex, vertexBuffer, manager.getVertexSize());
		device->uploadBuffer(stagingIndex, indexBuffer, manager.getIndexSize());
		device->destroy(stagingVertex);
		device->destroy(stagingIndex);

		RHI::GraphicsPipeline test{
			.vertexName = "mainVert",
			.fragmentName = "mainFrag",
			.shaderFile = "test.spv",
			.vertexBinding = manager.getVertexBinding(),
			.vertexAttribute = manager.getVertexAttribute(),
			.primitiveTopology = RHI::PrimitiveTopology::TriangleList,
			.rasterizer = {.polygonMode = RHI::PolygonMode::Fill,.cullMode = RHI::CullMode::None,.frontFace = RHI::FrontFace::Clockwise},
			.depthBiasEnable = false,
			.sampleCount = RHI::SampleCount::e1,
			.dynamicStates = dynamics,
			.debugName = "testPipeline"
		};
		auto pipelineHandle = device->createGraphicsPipeline(test);

		WJ_LOG_DEBUG("uniform buffer size: {}", sizeof(UniformBuffer));

		std::vector<RHI::BufferHandle> uniformBuffers(RHI::MAX_FRAMES_IN_FLIGHT);
		std::vector<void*> uniformBuffersMapped(RHI::MAX_FRAMES_IN_FLIGHT, nullptr);
		for (std::size_t i = 0;i < RHI::MAX_FRAMES_IN_FLIGHT;++i)
		{
			uniformBuffers[i] = device->createBuffer({
				.size = sizeof(UniformBuffer),
				.usage = RHI::BufferUsage::UniformBuffer,
				.property = RHI::MemoryProperty::HostVisible,
				.debugName = "uniformBuffer"
				});
			uniformBuffersMapped[i] = device->map(uniformBuffers[i]);
		}
		device->writeFrameDescriptorSet(uniformBuffers);

		auto samplerHandle = device->createSampler({});

		const auto& textures = manager.getTextures();
		std::vector<RHI::TextureHandle> gTextures;
		gTextures.reserve(textures.size());
		for (const auto& texture : textures)
		{
			WJ_LOG_INFO("texture width: {},texture height: {},texture name: {}", texture.width, texture.height, texture.name);

			RHI::TextureResource gTexture{};
			gTexture.extent = { texture.width,texture.height };
			if (!texture.isSrgb)
			{
				gTexture.format = RHI::Format::R8G8B8A8_UNorm;
			}
			gTexture.usage = RHI::TextureUsage::Sampled | RHI::TextureUsage::TransferDst;
			auto textureHandle = device->createTexture(gTexture);
			device->uploadTexture(textureHandle, texture.texData.data(), texture.width * texture.height * 4);
			gTextures.push_back(textureHandle);
		}

		const auto& materials = manager.getMaterials();
		const std::uint64_t materialSize = static_cast<std::uint64_t>(materials.size() * sizeof(materials[0]));

		auto stagingMaterial = device->createBuffer({
			.size = materialSize,
			.usage = RHI::BufferUsage::TransferSrc,
			.property = RHI::MemoryProperty::HostVisible,
			.debugName = "stagingMatBuffer"
			}, materials.data());
		auto materialBuffer = device->createBuffer({
			.size = materialSize,
			.usage = RHI::BufferUsage::TransferDst | RHI::BufferUsage::StorageBuffer,
			.property = RHI::MemoryProperty::DeviceLocal,
			.debugName = "gMaterial"
			});
		device->uploadBuffer(stagingMaterial, materialBuffer, materialSize);
		device->destroy(stagingMaterial);

		if (!device->writebindlessDescriptorSet(gTextures, samplerHandle, materialBuffer))
		{
			WJ_LOG_ERROR("write texture descriptor failed");
		}

		std::vector<RHI::TextureHandle> depthTextures(RHI::MAX_FRAMES_IN_FLIGHT);
		for (std::uint32_t i = 0;i < RHI::MAX_FRAMES_IN_FLIGHT;++i)
		{
			RHI::TextureResource depthTexture{};
			depthTexture.usage = RHI::TextureUsage::DepthAttachment;
			depthTexture.format = RHI::Format::D32_SFloat;
			depthTexture.aspect = RHI::AspectFlags::Depth;
			depthTexture.extent = initFramebufferSize;
			depthTextures[i] = device->createTexture(depthTexture);
		}

		const auto& input = windowManager.input();
		Scene::CameraController controller{};
		auto lastTime = std::chrono::steady_clock::now();
		WJ_LOG_DEBUG("material size: {}", sizeof(Material));

		while (!windowManager.windowShouldClose())
		{
			const auto nowTime = std::chrono::steady_clock::now();
			float deltaT = std::chrono::duration<float>(nowTime - lastTime).count();
			lastTime = nowTime;

			if (deltaT > 0.1f)deltaT = 0.1f;

			windowManager.pollEvents();
			auto framebufferSize = windowManager.getFramebufferSize();
			if (swapchainDirty || windowManager.input().consumeFramebufferResized())
			{

				while (framebufferSize.width == 0 || framebufferSize.height == 0)
				{
					windowManager.waitEvents();
					if (windowManager.windowShouldClose())
					{
						return 0;
					}
					framebufferSize = windowManager.getFramebufferSize();
				}
				WJ_LOG_DEBUG("recreate swapchain");
				device->resize(framebufferSize.width, framebufferSize.height);
				for (std::uint32_t i = 0;i < RHI::MAX_FRAMES_IN_FLIGHT;++i)
				{
					device->destroy(depthTextures[i]);
					RHI::TextureResource depthTexture{};
					depthTexture.usage = RHI::TextureUsage::DepthAttachment;
					depthTexture.format = RHI::Format::D32_SFloat;
					depthTexture.aspect = RHI::AspectFlags::Depth;
					depthTexture.extent = framebufferSize;
					depthTextures[i] = device->createTexture(depthTexture);
				}
				swapchainDirty = false;
			}

			//controller.move = glm::vec3{ 0.0f };
			controller.deltaTime = deltaT;
			controller.height = framebufferSize.height;
			controller.width = framebufferSize.width;
			if (input.isKeyPressed(GLFW_KEY_W))
			{
				controller.move.z = -deltaT * veraticy;
			}
			if (input.isKeyPressed(GLFW_KEY_S))
			{
				controller.move.z = deltaT * veraticy;
			}
			if (input.isKeyPressed(GLFW_KEY_A))
			{
				controller.move.x = -deltaT * veraticy;
			}
			if (input.isKeyPressed(GLFW_KEY_D))
			{
				controller.move.x = deltaT * veraticy;
			}
			camera.updateUbo(controller);

			const auto& ubo = camera.getUniformbuffer();

			auto frame = device->beginFrame();
			if (!frame)
			{
				swapchainDirty = true;
				continue;
			}
			memcpy(uniformBuffersMapped[frame->frameIndex], &ubo, sizeof(UniformBuffer));
			const RHI::Area2D renderArea{ {0,0}, frame->extent };
			frame->commandList->beginRendering(frame->backBuffer, renderArea, depthTextures[frame->frameIndex]);
			frame->commandList->bindPipeline(pipelineHandle);
			frame->commandList->bindDescriptorSet(frame->frameIndex);
			frame->commandList->setViewport({ .x = 0.0f,.y = 0.0f,.width = static_cast<float>(renderArea.extent.width),.height = static_cast<float>(renderArea.extent.height),.minDepth = 0.0f,.maxDepth = 1.0f });
			frame->commandList->setScissor(renderArea);
			frame->commandList->bindVertexBuffer(vertexBuffer);
			frame->commandList->bindIndexBuffer(indexBuffer);
			const auto& meshes = manager.getMesh();
			for (const auto& m : meshes)
			{
				for (const auto& sub : m.submeshes)
				{
					frame->commandList->drawIndex(sub.indexCount, 1, sub.firstIndex,0,0);
				}
			}
			frame->commandList->endRendering(frame->backBuffer);
			if (!device->endFrame())swapchainDirty = true;
		}
	}
	catch (const std::exception& e)
	{
		WJ_LOG_ERROR("Exception: {}", e.what());
		return -1;
	}
	return 0;
}
