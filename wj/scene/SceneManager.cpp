#include"SceneManager.h"
#include<tiny_gltf.h>
#include<ktx.h>
#include<stb_image.h>
#include<Logger.h>
#include"glm/gtc/matrix_transform.hpp"
#include"glm/gtc/quaternion.hpp"

#include<filesystem>
#include<utility>

namespace Scene {

namespace{
	void loadModelMaterial(const tinygltf::Model& model, std::vector<Material>& materials)
	{
		WJ_LOG_INFO("load model materials");
		for (const auto& material : model.materials)
		{
			Material aMaterial{};
			aMaterial.baseColorFactor = glm::vec4(material.pbrMetallicRoughness.baseColorFactor[0], material.pbrMetallicRoughness.baseColorFactor[1], material.pbrMetallicRoughness.baseColorFactor[2], material.pbrMetallicRoughness.baseColorFactor[3]);
			aMaterial.roughnessFactor = material.pbrMetallicRoughness.roughnessFactor;
			aMaterial.metallicFactor = material.pbrMetallicRoughness.metallicFactor;
			aMaterial.baseColorTexIndex = model.textures[material.pbrMetallicRoughness.baseColorTexture.index].source;
			aMaterial.metallicRoughnessTexIndex = model.textures[material.pbrMetallicRoughness.metallicRoughnessTexture.index].source;
			aMaterial.normalTexIndex = model.textures[material.normalTexture.index].source;
			aMaterial.aoTexIndex = model.textures[material.occlusionTexture.index].source;
			materials.emplace_back(aMaterial);
		}
	}

	void modelNodeDFS(const tinygltf::Model& model, std::vector<NodeItem>& nodes,int nodeIndex,glm::mat4 parentNode)
	{
		NodeItem node;
		node.meshIndex = model.nodes[nodeIndex].mesh;
		glm::mat4 currentNodeMatrix = glm::mat4(1.0f);
		const auto& modelNode = model.nodes[nodeIndex];
		if (model.nodes[nodeIndex].matrix.size() == 16)
		{
			glm::mat4 local = glm::mat4(1.0f);
			for (int col = 0;col < 4;++col)
				for (int row = 0;row < 4;++row)
					local[col][row] = static_cast<float>(modelNode.matrix[col * 4 + row]);
			currentNodeMatrix = parentNode * local;
		}
		else
		{
			glm::mat4 T = modelNode.translation.size() == 3 ? glm::translate(glm::mat4(1.0f), glm::vec3(modelNode.translation[0], modelNode.translation[1], modelNode.translation[2])) : glm::mat4(1.0f);
			glm::mat4 R = modelNode.rotation.size() == 4 ? glm::mat4_cast(glm::quat(modelNode.rotation[3], modelNode.rotation[0], modelNode.rotation[1], modelNode.rotation[2])) : glm::mat4(1.0f);
			glm::mat4 S = modelNode.scale.size() == 3 ? glm::scale(glm::mat4(1.0f), glm::vec3(modelNode.scale[0], modelNode.scale[1], modelNode.scale[2])) : glm::mat4(1.0f);

			currentNodeMatrix = parentNode * T * R * S;
		}

		node.modelMatrix = currentNodeMatrix;

		if (node.meshIndex >= 0)
		{
			nodes.push_back(node);
		}

		for (const auto& childrenNodeIndex : model.nodes[nodeIndex].children)
		{
			modelNodeDFS(model, nodes,childrenNodeIndex, currentNodeMatrix);
		}
	}
}

	SceneManager::SceneManager()
	{
		WJ_LOG_DEBUG("scene manager");
	}
	SceneManager::~SceneManager()
	{
		WJ_LOG_DEBUG("scene manager");
	}
	std::uint64_t SceneManager::getVertexSize() const
	{
		if (meshes.empty())
		{
			WJ_LOG_ERROR("not scene data");
			return 0;
		}
		//std::cout << "vertices bytes: " << meshes[0].vertices.size() * sizeof(Vertex) << '\n';
		return meshes[0].vertices.size() * sizeof(Vertex);
	}
	
	const void* SceneManager::getVertexData() const
	{
		return meshes[0].vertices.data();
	}

    std::uint64_t SceneManager::getIndexSize() const
    {
		//std::cout << "indices bytes: " << meshes[0].indices.size() * sizeof(std::uint32_t) << '\n';
        return meshes[0].indices.size() * sizeof(std::uint32_t);
    }
    const void* SceneManager::getIndexData() const
    {
        return meshes[0].indices.data();
    }
	const std::vector<RHI::VertexBinding> SceneManager::getVertexBinding()const
	{
		return Vertex::getVertexBinding();
	}
	const std::vector<RHI::VertexAttribute> SceneManager::getVertexAttribute()const 
	{
		return Vertex::getVertexAttribute();
	}

	static bool keepRawImage(
		tinygltf::Image* image,
		const int imageIndex,
		std::string* error,
		std::string* warn,
		int width,
		int height,
		const unsigned char* bytes,
		int size,
		void* data)
	{
		int w = 0, h = 0, comp = 0;
		unsigned char* imageData = stbi_load_from_memory(bytes, size, &w, &h, &comp, STBI_rgb_alpha);
		if (imageData == nullptr)
		{
			if (error)
				*error = "failed to load image" + std::string(stbi_failure_reason());
			return false;
		}
		image->width = w;
		image->height = h;
		image->component = 4;
		image->bits = 8;
		image->pixel_type = TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE;
		image->image.resize(static_cast<std::size_t>(w * h * 4));

		memcpy(image->image.data(), imageData, static_cast<std::size_t>(w * h * 4));

		stbi_image_free(imageData);
		return true;
	}

	static const std::uint8_t* accessorData(const tinygltf::Model& model, const tinygltf::Accessor& accessor, std::size_t& stride)
	{
		const auto& bufferView = model.bufferViews[accessor.bufferView];
		const auto& buffer = model.buffers[bufferView.buffer];
		WJ_LOG_DEBUG("buffer and view name: {}{}", buffer.name, bufferView.name);

		stride = static_cast<std::size_t> (accessor.ByteStride(bufferView));

		return buffer.data.data() + bufferView.byteOffset + accessor.byteOffset;
	}

	static void readData(const tinygltf::Accessor accessor, const std::uint8_t* base, size_t i,std::size_t stribe,float* out,std::size_t count)
	{
		const std::uint8_t* p = base + i * stribe;
		for (std::size_t j = 0;j < count;++j)
		{
			switch (accessor.componentType)
			{
			case TINYGLTF_COMPONENT_TYPE_FLOAT:
				out[j] = reinterpret_cast<const float*>(p)[j];
				break;
			case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
				out[j] = accessor.normalized ? p[j] / 255.0f : (float)p[j];
				break;
			case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT: {
				uint16_t v = reinterpret_cast<const uint16_t*>(p)[j];
				out[j] = accessor.normalized ? v / 65535.0f : (float)v;
				break;
			}
			default: 
				break;
			}
		}
	}

    static std::uint32_t readIndexData(const tinygltf::Accessor& accessor,const std::uint8_t* indexData,std::size_t i,std::size_t indexStribe)
    {
        const std::uint8_t* p = indexData + i * indexStribe;
        switch(accessor.componentType)
        {
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
            return *p;
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
            return *reinterpret_cast<const std::uint16_t*>(p);
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
            return *reinterpret_cast<const std::uint32_t*>(p);
        default:
			assert("failed to index data,because index format error");
			return 0;
        }
    }
	bool SceneManager::loadglTF(const std::string& path)
	{
		WJ_LOG_INFO("current directory: {}", std::filesystem::current_path().string());

		tinygltf::Model model;
		tinygltf::TinyGLTF loader;

		std::string error;
		std::string warn;
		loader.SetImageLoader(keepRawImage, nullptr);

		const bool loaderResult = path.ends_with(".glb") ?
			loader.LoadBinaryFromFile(&model, &error, &warn, path) :
			loader.LoadASCIIFromFile(&model, &error, &warn, path);

		if (!warn.empty())
			WJ_LOG_WARN("loader gltf warn: {}", warn.c_str());
		if (!loaderResult)
		{
			WJ_LOG_ERROR("loader gltf error: {}", error.c_str());
			return false;
		}

		meshes.clear();
		textures.clear();
		materials.clear();

		for (const auto& mesh : model.meshes)
		{
			MeshData meshData{};

			for (const auto& prim : mesh.primitives) {
				WJ_LOG_DEBUG("primitive mode: {}", prim.mode);
				if (prim.mode != -1 && prim.mode != TINYGLTF_MODE_TRIANGLES)continue;

				const auto posIt = prim.attributes.find("POSITION");
				if (posIt == prim.attributes.end())continue;
				const auto& posAcc = model.accessors[posIt->second];
				std::size_t posStribe{ 0 };
				const std::uint8_t* posData = accessorData(model, posAcc, posStribe);

				const tinygltf::Accessor* normalAcc{ nullptr };
				std::size_t normalStribe{ 0 };
				const std::uint8_t* normalData{ nullptr };
				if (const auto normalIt = prim.attributes.find("NORMAL");normalIt != prim.attributes.end())
				{
					normalAcc = &model.accessors[normalIt->second];
					normalData = accessorData(model, *normalAcc, normalStribe);
				}

				const tinygltf::Accessor* textureUVAcc{ nullptr };
				std::size_t textureUVStribe{ 0 };
				const std::uint8_t* textureUVData{ nullptr };
				if (const auto textureUVIt = prim.attributes.find("TEXCOORD_0");textureUVIt != prim.attributes.end())
				{
					textureUVAcc = &model.accessors[textureUVIt->second];
					textureUVData = accessorData(model, *textureUVAcc, textureUVStribe);
				}

				const std::uint32_t baseVertex = static_cast<std::uint32_t> (meshData.vertices.size());
				meshData.vertices.resize(baseVertex + posAcc.count);
				for (std::size_t i = 0;i < posAcc.count;++i)
				{
					Vertex& v = meshData.vertices[baseVertex + i];

					readData(posAcc, posData, i, posStribe, &v.position.x, 3);
					if (normalAcc != nullptr)readData(*normalAcc, normalData, i, normalStribe, &v.normal.x, 3);
					if (textureUVAcc != nullptr)readData(*textureUVAcc, textureUVData, i, textureUVStribe, &v.uv.x, 2);
				}
				Submesh submesh{};
				submesh.firstIndex = meshData.indices.size();
				submesh.materialIndex = prim.material;

				WJ_LOG_DEBUG("vertex total: {}", posAcc.count);
				if (prim.indices >= 0)
				{
					WJ_LOG_DEBUG("use indices of model");
					const auto& indexAcc = model.accessors[prim.indices];
					std::size_t indexStribe{ 0 };
					const std::uint8_t* indexData = accessorData(model, indexAcc, indexStribe);
					for (std::size_t i = 0;i < indexAcc.count;++i)
					{
						meshData.indices.push_back(baseVertex + readIndexData(indexAcc, indexData, i, indexStribe));
						//std::cout << "index "<< baseVertex + i << ": " << meshData.indices.back() << '\n';
					}
				}
				else
				{
					WJ_LOG_DEBUG("use vertex of model to construct indices");
					for (std::size_t i = 0;i < posAcc.count;++i)
					{
						meshData.indices.push_back(baseVertex + static_cast<std::uint32_t>(i));
					}
				}
				submesh.indexCount = meshData.indices.size() - submesh.firstIndex;
				meshData.submeshes.emplace_back(submesh);
			}
			meshes.emplace_back(meshData);
		}

		textures.resize(model.images.size());
		for (const auto& material : model.materials)
		{
			if (int metallicRoughness = material.pbrMetallicRoughness.metallicRoughnessTexture.index;metallicRoughness != -1)
			{
				textures[model.textures[metallicRoughness].source].isSrgb = false;
			}
			if (int normalIndex = material.normalTexture.index;normalIndex != -1)
			{
				textures[model.textures[normalIndex].source].isSrgb = false;
			}
			if (int occlusion = material.occlusionTexture.index;occlusion != -1)
			{
				textures[model.textures[occlusion].source].isSrgb = false;
			}
		}
		for (std::size_t i = 0;i < model.images.size();++i)
		{
			auto& tex = textures[i];
			tex.width = model.images[i].width;
			tex.height = model.images[i].height;
			tex.name = std::move(model.images[i].name);
			tex.texData = std::move(model.images[i].image);
		}
        loadModelMaterial(model,materials);
		if (model.defaultScene < 0 || model.defaultScene >= model.scenes.size())
		{
			WJ_LOG_ERROR("no has scene,casacascas");
		}
		const auto& roots = model.scenes[model.defaultScene].nodes;
		for (int root : roots)
		{
			modelNodeDFS(model, nodes, root, glm::mat4(1.0f));
		}
		++m_version;
		return true;
	}
}
