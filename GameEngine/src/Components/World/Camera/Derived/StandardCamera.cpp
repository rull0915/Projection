/**
 * @file    StandardCamera.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/05/20
 */

#include "pch.h"
#include "Components/World/Camera/Derived/StandardCamera.h"

#include "Components/World/Transform/Transform.h"
#include "System/WindowManager.h"

namespace RHEngine
{
	StandardCamera::StandardCamera(IComponentOwner* pOwner)
		: CameraBase(pOwner)
		, m_projectionType{ ProjectionType::None }
		, m_nearZ{ 0.1f }
		, m_farZ{ 1000.0f }
		, m_fov{ DirectX::XM_PI / 4 }
		, m_size{ 5.0f }
	{
		ADD_PROPERTY(StandardCamera, m_projectionType);
		ADD_PROPERTY(StandardCamera, m_nearZ);
		ADD_PROPERTY(StandardCamera, m_farZ);

		UpdateView();
		UpdateProj();
	}

	std::vector<Property> StandardCamera::GetProperties()
	{
		// デフォルトのプロパティを取得
		std::vector<Property> properties = PropertyObject::GetProperties();

		switch (m_projectionType)
		{
		case RHEngine::StandardCamera::ProjectionType::None:
			properties.push_back(CREATE_PROPERTY(m_fov));
			properties.push_back(CREATE_PROPERTY(m_size));
			break;
		case RHEngine::StandardCamera::ProjectionType::Perspective:
			properties.push_back(CREATE_PROPERTY(m_fov));
			break;
		case RHEngine::StandardCamera::ProjectionType::Orthographic:
			properties.push_back(CREATE_PROPERTY(m_size));
			break;
		default:
			break;
		}

		return properties;
	}

	void StandardCamera::UpdateView()
	{
		// 位置をそのまま行列に
		SetView(
			GetOwn()->GetComponent<Transform>()->GetWorldMatrix().Invert()
		);
	}

	void StandardCamera::UpdateProj()
	{
		// アスペクト比を取得
		float aspect = WindowManager::Instance().GetAspect();

		switch (m_projectionType)
		{
		case RHEngine::StandardCamera::ProjectionType::Perspective:
			// 各設定から射影行列を作成
			SetProj
			(
				DirectX::SimpleMath::Matrix::CreatePerspectiveFieldOfView(
					m_fov,
					aspect,
					m_nearZ,
					m_farZ
				)
			);
			break;
		case RHEngine::StandardCamera::ProjectionType::Orthographic:
			// 各設定から射影行列を作成
			SetProj
			(
				DirectX::SimpleMath::Matrix::CreateOrthographic(
					m_size * aspect * 2,
					m_size * 2,
					m_nearZ,
					m_farZ
				)
			);
			break;
		default:
			SetProj(DirectX::SimpleMath::Matrix::Identity);
			break;
		}
	}

	void StandardCamera::OnValidate()
	{
		if (m_nearZ < 0.001f) m_nearZ = 0.001f;
		if (m_farZ < 0.002f) m_farZ = 0.002f;
		if (m_nearZ > m_farZ - 0.001f) m_nearZ = m_farZ - 0.001f;

		CameraBase::OnValidate();
	}
}	// namespace RHEngine
