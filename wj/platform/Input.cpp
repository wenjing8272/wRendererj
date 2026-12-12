#include "Input.h"

namespace Platform {
	Input::Input(GLFWwindow* window) : m_window(window)
	{
		glfwSetWindowUserPointer(m_window, this);
		glfwSetKeyCallback(m_window, keyCallback);
		glfwSetMouseButtonCallback(m_window, mouseButtonCallback);
		glfwSetCursorPosCallback(m_window, cursorPositionCallback);
		glfwSetFramebufferSizeCallback(m_window, framebufferSizeCallback);

		double x = 0.0, y = 0.0;
		glfwGetCursorPos(m_window, &x, &y);
		m_cursorPosition = { x, y };
	}
	bool Input::isKeyPressed(int key) const
	{
		if (key < 0 || key > GLFW_KEY_LAST)return false;
		return m_keys[static_cast<std::size_t>(key)];
	}
	bool Input::isMouseButtonPressed(int button) const
	{
		if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST)return false;
		return m_mouseButtons[static_cast<std::size_t>(button)];
	}
	CursorPosition Input::getCursorPosition() const
	{
		return m_cursorPosition;
	}
	bool Input::consumeFramebufferResized()
	{
		bool isResized = m_framebufferResized;
		m_framebufferResized = false;
		return isResized;
	}
	Input* Input::fromWindow(GLFWwindow* window)
	{
		return reinterpret_cast<Input*>(glfwGetWindowUserPointer(window));
	}
	void Input::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
	{
		auto input = fromWindow(window);
		if (input == nullptr || key < 0 || key > GLFW_KEY_LAST)return;
		if (action == GLFW_PRESS)
		{
			input->m_keys[static_cast<std::size_t>(key)] = true;
			if (key == GLFW_KEY_ESCAPE)glfwSetWindowShouldClose(window, GLFW_TRUE);
		}
		else if (action == GLFW_RELEASE)
		{
			input->m_keys[static_cast<std::size_t>(key)] = false;
		}
	}
	void Input::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
	{
		auto input = fromWindow(window);
		if (input == nullptr || button < 0 || button > GLFW_MOUSE_BUTTON_LAST)return;
		if (action == GLFW_PRESS)
		{
			input->m_mouseButtons[static_cast<std::size_t>(button)] = true;
		}
		else if (action == GLFW_RELEASE)
		{
			input->m_mouseButtons[static_cast<std::size_t>(button)] = false;
		}
	}
	void Input::cursorPositionCallback(GLFWwindow* window, double x, double y)
	{
		auto input = fromWindow(window);
		if (input == nullptr)return;
		input->m_cursorPosition = { x, y };
	}
	void Input::framebufferSizeCallback(GLFWwindow* window, int width, int height)
	{
		auto input = fromWindow(window);
		if (input == nullptr)return;
		input->m_framebufferResized = true;
	}
}
