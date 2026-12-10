#include"Camera.h"
#include<glm/gtc/matrix_transform.hpp>

#include<Logger.h>

namespace Scene {
	Camera::~Camera()
	{
		WJ_LOG_DEBUG("destroy camera");
	}
	Camera::Camera(std::uint32_t width, std::uint32_t height)
	{
		WJ_LOG_DEBUG("create camera");
		assert(height != 0);
		m_ubo.cameraPosition = { m_position,1.0f };
		m_ubo.viewMatrix = glm::lookAt(m_position, worldOrigin, worldUp);
		m_ubo.projectionMatrix = glm::perspective(glm::radians(fov), static_cast<float>(width) / static_cast<float>(height), zNear, zFar);
	}

	void Camera::updateUbo(const CameraController& controller)
	{
		m_position.x += controller.move.x;
		m_position.y += controller.move.y;
		m_position.z += controller.move.z;

		m_ubo.viewMatrix = glm::lookAt(m_position, worldOrigin, worldUp);
		m_ubo.projectionMatrix = glm::perspective(glm::radians(fov), static_cast<float>(controller.width) / static_cast<float>(controller.height), zNear, zFar);
		m_ubo.cameraPosition = { m_position ,1.0f };
	}
}