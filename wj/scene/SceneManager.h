#pragma once
#include"RHITypes.h"
#include<glm/glm.hpp>
#include<Common.h>

#include<vector>
#include<string>
#include<cstdint>

namespace Scene {
	struct Vertex 
	{
		glm::vec3 position{ 0.0f,0.0f,0.0f };
		glm::vec3 normal{ 0.0f,0.0f,1.0f };
		glm::vec2 uv{ 0.0f,0.0f };
        
        static std::vector<RHI::VertexBinding> getVertexBinding()
        {
            return {{.binding = 0,.stride = sizeof(Vertex)}};
        }
        static std::vector<RHI::VertexAttribute> getVertexAttribute()
        {
            return {{
                {.location = 0,.binding = 0,.format = RHI::Format::R32G32B32_SFloat,.offset = offsetof(Vertex,position)},
                {.location = 1,.binding = 0,.format = RHI::Format::R32G32B32_SFloat,.offset = offsetof(Vertex,normal)},
                {.location = 2,.binding = 0,.format = RHI::Format::R32G32_SFloat,.offset = offsetof(Vertex,uv)}
            }};
        }
	};

	struct Submesh {
		std::uint32_t firstIndex;
		std::uint32_t indexCount;
		std::uint32_t materialIndex;
	};

	struct MeshData {
		std::vector<Vertex> vertices;
		std::vector<std::uint32_t> indices;
		RHI::IndexType indexType = RHI::IndexType::U32;

		std::vector<Submesh> submeshes;
	};

	struct NodeItem {
		std::uint32_t meshIndex;
		glm::mat4 modelMatrix;
	};

	struct TextureData
	{
		std::uint32_t width{ 0 };
		std::uint32_t height{ 0 };
		std::string name = "";
		bool isSrgb{ true };
		std::vector<std::uint8_t> texData;
	};

	class SceneManager {
	public:
		SceneManager();
		~SceneManager();
		SceneManager(const SceneManager& otherManager) = delete;
		SceneManager& operator=(const SceneManager& otherManager) = delete;
		SceneManager(SceneManager&& otherManager) = delete;
		SceneManager& operator=(SceneManager&& otherManager) = delete;

		const std::vector<RHI::VertexBinding> getVertexBinding()const;
		const std::vector<RHI::VertexAttribute> getVertexAttribute()const;

		bool loadglTF(const std::string& path);

		std::uint64_t getVertexSize() const;
		const void* getVertexData() const;

        std::uint64_t getIndexSize() const;
        const void* getIndexData() const;

		const std::vector<MeshData>& getMesh()const { return meshes; }
		const std::vector<TextureData>& getTextures()const { return textures; }
        const std::vector<Material>& getMaterials()const{return materials;}
		const std::vector<NodeItem>& getNodes()const { return nodes; }
		std::uint64_t getVersion()const { return m_version; }
	private:

		std::uint64_t m_version{ 0 };

		std::vector<std::uint32_t> m_indices;
		std::vector<MeshData> meshes;

		std::vector<TextureData> textures;
        std::vector<Material> materials;

		std::vector<NodeItem> nodes;
	};
}
