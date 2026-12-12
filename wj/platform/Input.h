#pragma once
#include <array>
#include <GLFW/glfw3.h>

namespace Platform {
	struct CursorPosition
	{
		double x{ 0.0 };
		double y{ 0.0 };
	};

	// 集中管理键盘/鼠标/窗口事件回调，WindowManager 只负责窗口生命周期。
	class Input
	{
	public:
		explicit Input(GLFWwindow* window);
		Input(const Input&) = delete;
		Input& operator=(const Input&) = delete;
		Input(Input&&) = delete;
		Input& operator=(Input&&) = delete;

		bool isKeyPressed(int key) const;
		bool isMouseButtonPressed(int button) const;
		CursorPosition getCursorPosition() const;
		// 取走"帧缓冲尺寸已变化"标志（读后清零）
		bool consumeFramebufferResized();


	private:
		static Input* fromWindow(GLFWwindow* window);
		static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
		static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
		static void cursorPositionCallback(GLFWwindow* window, double x, double y);
		static void framebufferSizeCallback(GLFWwindow* window, int width, int height);

		GLFWwindow* m_window{ nullptr };
		std::array<bool, GLFW_KEY_LAST + 1> m_keys{};
		std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> m_mouseButtons{};
		CursorPosition m_cursorPosition{};
		bool m_framebufferResized{ false };
	};
}
