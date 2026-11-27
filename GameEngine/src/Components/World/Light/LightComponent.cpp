/**
 * @file    LightComponent.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/10/11
 */

#include "pch.h"
#include "Components/World/Light/LightComponent.h"
#include "Renderer/Renderer.h"
#include "Components/World/Transform/Transform.h"

namespace RHEngine
{
	// コンストラクタ
	LightComponent::LightComponent(IComponentOwner* pOwner)
		: WorldComponentBase(pOwner)
		, m_lightType{ LightType::None }
		, m_color{ 1, 1, 1, 1 }
		, m_intensity{ 1.0f }
		, m_radius{ 1.0f }
		, m_length{ 1.0f }
		, m_innerAngle{ 0.0f, DirectX::XM_PIDIV2 - FLT_EPSILON }
		, m_outerAngle{ 0.0f, DirectX::XM_PIDIV2 - FLT_EPSILON }
	{
		ADD_PROPERTY(LightComponent, m_lightType);
		ADD_PROPERTY(LightComponent, m_color);
		ADD_PROPERTY(LightComponent, m_intensity);
	}

	std::vector<Property> LightComponent::GetProperties()
	{
		// プロパティ一覧を格納する配列
		std::vector<Property> properties{};

		// デフォルトのプロパティを取得
		properties = PropertyObject::GetProperties();

		// 1つのfloat変数を追加するラムダ式
		auto addOnceFloat = [&properties](const std::string& name, void* pValue)
			{
				properties.push_back(
					Property(
						name, PropertyType::Float, pValue
					)
				);
			};

		// 1つのRange変数を追加するラムダ式
		auto addOnceRange = [&properties](const std::string& name, void* pValue)
			{
				properties.push_back(
					Property(
						name, PropertyType::Range, pValue
					)
				);
			};

		// ライトタイプで分岐
		switch (m_lightType)
		{
		case RHEngine::LightType::Spot:

			addOnceFloat("length", &m_length);
			addOnceRange("innerAngle", &m_innerAngle);
			addOnceRange("outerAngle", &m_outerAngle);

			break;
		case RHEngine::LightType::Point:

			// 半径を追加
			addOnceFloat("radius", &m_radius);

			break;

			// 平行光源は追加変数なし
		case RHEngine::LightType::None:

			addOnceFloat("length", &m_length);
			addOnceRange("innerAngle", &m_innerAngle);
			addOnceRange("outerAngle", &m_outerAngle);
			addOnceFloat("radius", &m_radius);

			break;
		default:
			break;
		}

		return properties;
	}

	LightComponent::~LightComponent()
	{}

	void LightComponent::OnValidate()
	{
		// 内角度と外角度の関係を保証する
		if (m_innerAngle > m_outerAngle)
		{
			m_innerAngle = m_outerAngle;
		}

		// 強度は0以上を保証する
		if (m_intensity < 0.0f)
		{
			m_intensity = 0.0f;
		}

		// 半径は0以上を保証する
		if (m_radius < 0.0f)
		{
			m_radius = 0.0f;
		}
	}

	void LightComponent::DebugRender(Renderer& renderer)
	{
		// タイプによって変更
		switch (m_lightType)
		{
		case RHEngine::LightType::Point:
			DebugDrawPointLight(renderer);
			break;
		case RHEngine::LightType::Spot:
			DebugDrawSpotLight(renderer);
			break;
		case RHEngine::LightType::Directional:
			DebugDrawDirectionalLight(renderer);
			break;
		default:
			break;
		}
	}

	void LightComponent::DebugDrawPointLight(Renderer& renderer)
	{
		// 中心座標を取得
		Transform* pTransform = GetComponent<Transform>();

		DirectX::SimpleMath::Vector3 center = pTransform->GetWorldPosition();

		renderer.Draw().Primitive().DrawCircle(
			center, DirectX::SimpleMath::Vector3::Up, m_radius, 16, m_color, false
		);
		renderer.Draw().Primitive().DrawCircle(
			center, DirectX::SimpleMath::Vector3::Right, m_radius, 16, m_color, false
		);
		renderer.Draw().Primitive().DrawCircle(
			center, DirectX::SimpleMath::Vector3::Forward, m_radius, 16, m_color, false
		);
	}

	void LightComponent::DebugDrawSpotLight(Renderer& renderer)
	{
		// Transformを取得
		Transform* pTransform = GetComponent<Transform>();

		// 中心座標と照射方向を取得
		const auto center = pTransform->GetWorldPosition();

		auto direction = pTransform->GetForward();
		direction.Normalize();

		// 照射範囲の終点
		const auto end = center + direction * m_length;

		// 角度から境界円の半径を算出
		const float outerRadius = m_length * std::tanf(m_outerAngle);
		const float innerRadius = m_length * std::tanf(m_innerAngle);

		constexpr uint16_t division = 32;

		// 外側の境界円
		renderer.Draw().Primitive().DrawCircle(
			end, direction, outerRadius, division, m_color, false
		);

		// 内側の境界円
		renderer.Draw().Primitive().DrawCircle(
			end, direction, innerRadius, division, m_color, false
		);

		// 円錐の側面を描画するための基底ベクトル
		const auto up = (std::abs(direction.y) > 0.9f)
			? DirectX::SimpleMath::Vector3::UnitX
			: DirectX::SimpleMath::Vector3::UnitY;

		auto vU = direction.Cross(up);
		vU.Normalize();

		auto vV = direction.Cross(vU);
		vV.Normalize();

		// 円錐側面の線を描画
		constexpr uint16_t lineDivision = 4;
		const float step = DirectX::XM_2PI / lineDivision;

		for (uint16_t i = 0; i < lineDivision; ++i)
		{
			// 角度を算出
			const float theta = step * i;

			// 円錐の側面の点を算出
			const auto radial =
				vU * std::cos(theta) + vV * std::sin(theta);

			// 外側の円錐
			const auto outerPoint = end + radial * outerRadius;

			renderer.Draw().Primitive().DrawLine(
				center, outerPoint, m_color
			);

			// 内側の円錐
			const auto innerPoint = end + radial * innerRadius;

			renderer.Draw().Primitive().DrawLine(
				center, innerPoint, m_color
			);
		}
	}

	void LightComponent::DebugDrawDirectionalLight(Renderer& renderer)
	{
		// Transformを取得
		Transform* pTransform = GetComponent<Transform>();

		// 始点と方向を取得
		const auto origin = pTransform->GetWorldPosition();	///< 矢印の始点
		auto direction = pTransform->GetForward();			///< 矢印の方向
		direction.Normalize();

		// 表示距離
		constexpr float length = 3.0f;

		// 円
		constexpr uint16_t division = 16;
		constexpr float radius = 1.0f;

		renderer.Draw().Primitive().DrawCircle(
			origin, direction, radius, division, m_color, false
		);

		// 円錐の側面を描画するための基底ベクトル
		const auto up = (std::abs(direction.y) > 0.9f)
			? DirectX::SimpleMath::Vector3::UnitX
			: DirectX::SimpleMath::Vector3::UnitY;

		auto vU = direction.Cross(up);
		vU.Normalize();

		auto vV = direction.Cross(vU);
		vV.Normalize();

		// 方向線の表示本数
		constexpr uint16_t lineDivision = 8;

		for (uint16_t i = 0; i < lineDivision; ++i)
		{
			// 角度を算出
			const float theta = DirectX::XM_2PI * i / lineDivision;

			// 円周上の点を算出
			const auto radial =
				vU * std::cos(theta) + vV * std::sin(theta);

			const auto pointOnCircle = origin + radial * radius;

			renderer.Draw().Primitive().DrawLine(
				pointOnCircle, pointOnCircle + direction * length, m_color
			);
		}
	}
}	// namespace RHEngine
