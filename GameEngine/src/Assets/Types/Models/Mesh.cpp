/**
 * @file    Mesh.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/10/25
 */

#include "pch.h"
#include "Assets/Types/Model/Mesh.h"

namespace RHEngine
{
	Mesh::Mesh(const Microsoft::WRL::ComPtr<ID3D11Buffer>& vertexBuffer, int vertexCount, int polygonCount, const Microsoft::WRL::ComPtr<ID3D11Buffer>& indexBuffer, std::vector<SubMesh> subMeshes)
		: m_vertexBuffer{ vertexBuffer }
		, m_indexBuffer{ indexBuffer }
		, m_subMeshes{ subMeshes }
		, m_vertexCount{ vertexCount }
		, m_polygonCount{ polygonCount }
		, m_subMeshCount{ static_cast<int>(subMeshes.size()) }
	{
	}

	std::vector<Property> RHEngine::Mesh::GetProperties()
	{
		std::vector<Property> properties;

		Property vertexInfo;
		vertexInfo.name = "Vertex:";
		vertexInfo.type = PropertyType::Int;
		vertexInfo.typeIndex = std::type_index(typeid(int));
		vertexInfo.value = &m_vertexCount;

		Property indexInfo;
		indexInfo.name = "Polygon:";
		indexInfo.type = PropertyType::Int;
		indexInfo.typeIndex = std::type_index(typeid(int));
		indexInfo.value = &m_polygonCount;

		Property subMeshInfo;
		subMeshInfo.name = "SubMesh:";
		subMeshInfo.type = PropertyType::Int;
		subMeshInfo.typeIndex = std::type_index(typeid(int));
		subMeshInfo.value = &m_subMeshCount;

		properties.push_back(subMeshInfo);
		properties.push_back(vertexInfo);
		properties.push_back(indexInfo);

		return properties;
	}
}	// namespace RHEngine
