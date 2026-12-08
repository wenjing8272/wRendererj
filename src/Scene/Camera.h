#pragma once
#include<glm/glm.hpp>
#include<Common.h>

namespace Scene {
	struct CameraController
	{
		glm::vec3 move{ 0.0f };
		glm::vec2 look{ 0.0f };
		float deltaTime{ 0.0f };
		std::uint32_t width;
		std::uint32_t height;
	};

	class Camera
	{
	public:
		Camera(std::uint32_t width,std::uint32_t height);
		~Camera();
		Camera(const Camera& otherCamera) = delete;
		Camera& operator=(const Camera& otherCamera) = delete;
		Camera(Camera&& otherCamera) = delete;
		Camera& operator=(Camera&& otherCamera) = delete;

		void updateUbo(const CameraController& controller);

		const UniformBuffer& getUniformbuffer()const { return m_ubo; }
	private:
		UniformBuffer m_ubo{};
		glm::vec3 m_position{ 0.0f,0.0f,3.0f };
		glm::vec3 worldOrigin{ 0.0f };
		glm::vec3 worldUp{ 0.0f,1.0f,0.0f };
		float zNear{ 0.1f };
		float zFar{ 1000.0f };
		float fov{ 60.0f };
	};
}