//
#include"Logger.h"
#include"platform/WindowManager.h"
#include"platform/Input.h"
#include"RHITypes.h"
#include"RHIDevice.h"
#include"Camera.h"
#include"SceneManager.h"
#include"UI.h"
#include"imgui.h"
#include"Renderer.h"

#include<chrono>

// Log guard: constructed first in main and destroyed last on normal exit,
// so it still captures messages logged during shutdown.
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
		Platform::WindowManager windowManager(1920, 1080);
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

		const auto& input = windowManager.input();
		Scene::CameraController controller{};
		auto lastTime = std::chrono::steady_clock::now();

		Render::Renderer renderer{ *device, manager, initFramebufferSize.width, initFramebufferSize.height };

		UI::UI ui{};
		ui.init(*device, windowManager);

		while (!windowManager.windowShouldClose())
		{
			const auto nowTime = std::chrono::steady_clock::now();
			float deltaT = std::chrono::duration<float>(nowTime - lastTime).count();
			lastTime = nowTime;

			if (deltaT > 0.1f)deltaT = 0.1f;

			windowManager.pollEvents();
			auto framebufferSize = windowManager.getFramebufferSize();
			const bool framebufferResized = windowManager.input().consumeFramebufferResized();
			if (renderer.getSwapchainDirty() || framebufferResized)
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
				renderer.resize(framebufferSize.width, framebufferSize.height);
			}

			controller.move = glm::vec3{ 0.0f };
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

			ui.newFrame();
			ui.draw(deltaT);
			ImGui::Render();

			renderer.render(manager, camera,ui);
		}
	}
	catch (const std::exception& e)
	{
		WJ_LOG_ERROR("Exception: {}", e.what());
		return -1;
	}
	return 0;
}
