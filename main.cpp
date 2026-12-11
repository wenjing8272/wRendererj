//
#include"platform/WindowManager.h"
#include"platform/Input.h"
#include"rhi/RHITypes.h"
#include<rhi/RHIResource.h>
#include<rhi/DescriptorLayout.h>
#include"rhi/Vulkan/RenderContext.h"
#include"rhi/Vulkan/CommandList.h"
#include<Camera.h>
#include<SceneManager.h>
#include<Logger.h>
#include"rhi/RHIDevice.h"

//#include <iostream>
//#include<filesystem>
//#include<fstream>
#include<vector>
#include<string>
//#include<unordered_map>
//#include<thread>
#include<chrono>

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
		RHI::Vulkan::RenderContext renderContext;
		windowManager.createWindow();
		auto initFramebufferSize = windowManager.getFramebufferSize();
		Scene::Camera camera{ initFramebufferSize.width,initFramebufferSize.height };
		RHI::InitResource initRes{};
		initRes.native = windowManager.getNativeResources();
		initRes.frameBufferWidth = initFramebufferSize.width;
		initRes.frameBufferHeight = initFramebufferSize.height;
		initRes.appName = " wRenderj";
		renderContext.initRenderContext(initRes, windowManager.getRequiredInstanceExtensions());

		//wrj::WindowManager testWindow(100, 100);
		//testWindow.createWindow();
		//RHI::InitResource testRHI{
		//	.native = testWindow.getNativeResources(),
		//	.frameBufferWidth = testWindow.getFramebufferSize().width,
		//	.frameBufferHeight = testWindow.getFramebufferSize().height,
		//	.appName = "testRHI",
		//	.instanceExtensions = testWindow.getRequiredInstanceExtensions()
		//};
		//auto testRHIDevice = RHI::createRHIDevice(testRHI);

		std::vector<RHI::DynamicState> dynamics = { RHI::DynamicState::Viewport,RHI::DynamicState::Scissor };

		RHI::BufferResource stagingVertex{
			.size = manager.getVertexSize(),
			.usage = RHI::BufferUsage::TransferSrc,
			.property = RHI::MemoryProperty::HostVisible
		};
		RHI::BufferResource stagingIndex{
			.size = manager.getIndexSize(),
			.usage = RHI::BufferUsage::TransferSrc,
			.property = RHI::MemoryProperty::HostVisible
		};
		renderContext.createBuffer(stagingVertex);
		renderContext.createBuffer(stagingIndex);
		renderContext.copyBuffer(stagingVertex.handle, manager.getVertexData(), manager.getVertexSize());
		renderContext.copyBuffer(stagingIndex.handle, manager.getIndexData(), manager.getIndexSize());

		RHI::BufferResource vertexBuffer{
			.size = manager.getVertexSize(),
			.usage = RHI::BufferUsage::TransferDst | RHI::BufferUsage::VertexBuffer,
			.property = RHI::MemoryProperty::DeviceLocal
		};
		RHI::BufferResource indexBuffer{
			.size = manager.getIndexSize(),
			.usage = RHI::BufferUsage::IndexBuffer | RHI::BufferUsage::TransferDst,
			.property = RHI::MemoryProperty::DeviceLocal
		};
		renderContext.createBuffer(vertexBuffer);
		renderContext.createBuffer(indexBuffer);
		renderContext.uploadBuffer(stagingVertex.handle, vertexBuffer.handle, manager.getVertexSize());
		renderContext.uploadBuffer(stagingIndex.handle, indexBuffer.handle, manager.getIndexSize());
		renderContext.destroyBuffer(stagingVertex.handle);
		renderContext.destroyBuffer(stagingIndex.handle);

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
		//auto testPipelinHandle = renderContext.createGraphicsPipeline(test);
		
		auto pipelineHandle = renderContext.createGraphicsPipeline(test);

		WJ_LOG_DEBUG("uniform buffer size: {}", sizeof(UniformBuffer));

		std::vector<RHI::UniformBufferResource> uniformBuffers;
		uniformBuffers.resize(static_cast<std::size_t>(RHI::MAX_FRAMES_IN_FLIGHT));
		for (std::size_t i = 0;i < RHI::MAX_FRAMES_IN_FLIGHT;++i)
		{
			auto& uniformBuffer = uniformBuffers[i];
			uniformBuffer.size = sizeof(UniformBuffer);
			uniformBuffer.usage = RHI::BufferUsage::UniformBuffer;
			uniformBuffer.property = RHI::MemoryProperty::HostVisible;
		}

		if (!renderContext.createUniformBuffer(uniformBuffers))
		{
			WJ_LOG_FATAL("Failed to create uniform buffers");
		}

		renderContext.writeFrameDescriptorSet(uniformBuffers);

		RHI::SamplerResource gSampler{};
		if (!renderContext.createSampler(gSampler))
		{
			WJ_LOG_ERROR("Failed to create sampler");
		}
		const auto& textures = manager.getTextures();
		for (const auto& texture : textures)
		{
			WJ_LOG_INFO("texture width: {},texture height: {},texture name: {}", texture.width, texture.height, texture.name);
		}

		std::vector<RHI::TextureResource> gTextures;
		gTextures.resize(textures.size());
		for (std::size_t i = 0;i < textures.size();++i)
		{
			RHI::BufferResource textureBuffer{
				.size = textures[i].width * textures[i].height * 4,
				.usage = RHI::BufferUsage::TransferSrc,
				.property = RHI::MemoryProperty::HostVisible,
				.debugName = "texture buffer"
			};
			renderContext.createBuffer(textureBuffer);
			renderContext.copyBuffer(textureBuffer.handle, textures[i].texData.data(), textures[i].width * textures[i].height * 4);
			auto& gTexture = gTextures[i];
			gTexture.extent = { textures[i].width,textures[i].height };
			if (!textures[i].isSrgb)
			{
				gTexture.format = RHI::Format::R8G8B8A8_UNorm;
			}
			gTexture.usage = RHI::TextureUsage::Sampled | RHI::TextureUsage::TransferDst;
			renderContext.createTexture(gTexture);
			renderContext.uploadTexture(textureBuffer.handle, gTexture);

			renderContext.destroyBuffer(textureBuffer.handle);
		}

        const auto& materials = manager.getMaterials();

        RHI::BufferResource statingMatBuffer{
			.size = static_cast<std::uint64_t>(materials.size() * sizeof(materials[0])),
            .usage = RHI::BufferUsage::TransferSrc,
            .property = RHI::MemoryProperty::HostVisible,
            .debugName = "statingMatBuffer"
        };
		if(!renderContext.createBuffer(statingMatBuffer))
        {
            WJ_LOG_ERROR("Failed to create statingMatBuffer");
        }
        RHI::BufferResource gMaterials{
			.size = static_cast<std::uint64_t>(materials.size() * sizeof(materials[0])),
            .usage = RHI::BufferUsage::TransferDst | RHI::BufferUsage::StorageBuffer,
            .property = RHI::MemoryProperty::DeviceLocal,
            .debugName = "gMaterial"
        };
        if(!renderContext.createBuffer(gMaterials))
        {
            WJ_LOG_ERROR("Failed to create gMaterial");
        }

        renderContext.copyBuffer(statingMatBuffer.handle,materials.data(),static_cast<std::uint64_t>(materials.size() * sizeof(materials[0])));
        renderContext.uploadBuffer(statingMatBuffer.handle,gMaterials.handle,static_cast<std::uint64_t>(materials.size() * sizeof(materials[0])));

		if (!renderContext.writebindlessDescriptorSet(gTextures, gSampler,gMaterials.handle))
		{
			WJ_LOG_ERROR("write texture descriptor failed");
		}
        std::vector<RHI::TextureResource> depthTextures;
        depthTextures.resize(RHI::MAX_FRAMES_IN_FLIGHT);
        for(std::uint32_t i = 0;i < RHI::MAX_FRAMES_IN_FLIGHT;++i)
        {
            auto& depthTexture = depthTextures[i];
            depthTexture.usage = RHI::TextureUsage::DepthAttachment;
            depthTexture.format = RHI::Format::D32_SFloat;
            depthTexture.aspect = RHI::AspectFlags::Depth;
            depthTexture.extent = initFramebufferSize;
            if(!renderContext.createTexture(depthTexture))
            {
                WJ_LOG_ERROR("Failed to create depth texture");
            }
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
				renderContext.recreateSwapchain({ framebufferSize.width, framebufferSize.height });
				for(std::uint32_t i = 0;i < RHI::MAX_FRAMES_IN_FLIGHT;++i)
                {
                    auto& depthTexture = depthTextures[i];
                    renderContext.destroyTexture(depthTexture.handle);
				    depthTexture.extent = framebufferSize;
				    if (!renderContext.createTexture(depthTexture))
				    {
					    WJ_LOG_ERROR("Failed to recreate depth texture");
				    }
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

			auto frame = renderContext.begin();
			if (!frame)
			{
				swapchainDirty = true;
				continue;
			}
			memcpy(uniformBuffers[frame->frameIndex].mapped, &ubo, sizeof(UniformBuffer));
			frame->commandList->beginRendering(frame->image, frame->imageView, frame->area,depthTextures[frame->frameIndex].handle);
			frame->commandList->bindPipeline(pipelineHandle);
			frame->commandList->bindDescriptorSet(frame->frameIndex);
			frame->commandList->setViewport({ .x = 0.0f,.y = 0.0f,.width = static_cast<float>(frame->area.extent.width),.height = static_cast<float>(frame->area.extent.height),.minDepth = 0.0f,.maxDepth = 1.0f });
			frame->commandList->setScissor({ .offset = {0,0},.extent = frame->area.extent });
			frame->commandList->bindVertexBuffer(vertexBuffer.handle);
			frame->commandList->bindIndexBuffer(indexBuffer.handle);
			const auto& meshes = manager.getMesh();
			for (const auto& m : meshes)
			{
				for (const auto& sub : m.submeshes)
				{
					frame->commandList->drawIndex(sub.indexCount, 1, sub.firstIndex,0,0);
				}
			}
			frame->commandList->endRendering(frame->image);
			if (!renderContext.end(*frame))swapchainDirty = true;
		}
	}
	catch (const std::exception& e)
	{
		WJ_LOG_ERROR("Exception: {}", e.what());
		return -1;
	}
	return 0;
}
