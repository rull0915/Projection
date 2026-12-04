/**
 * @file    Mirror.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/12/02
 */

#include "pch.h"
#include "Mirror.h"

Mirror::Mirror(RHEngine::IComponentOwner* own)
	: WorldComponentBase(own)
	, m_pOwnTransform{ nullptr }
	, m_mainCameraTransform{}
	, m_mirrorCamera{}
	, m_mirrorCameraTransform{}
{
	ADD_PROPERTY(Mirror, m_mainCameraTransform);
	ADD_PROPERTY(Mirror, m_mirrorCamera);
}

void Mirror::Start()
{
	// 自身のトランスフォームを取得
	m_pOwnTransform = GetComponent<RHEngine::Transform>();

	// カメラのトランスフォームを取得
	m_mirrorCameraTransform = m_mirrorCamera->GetComponent<RHEngine::Transform>();
}

void Mirror::Update(const RHEngine::GameTimer& gameTimer)
{
	// 警告回避
	gameTimer;

	//--------------- カメラのTransformの計算 --------------------//

	// 各カメラのトランスフォームが設定されていなければ何もしない
	if (!m_mainCameraTransform || !m_mirrorCameraTransform || !m_pOwnTransform) return;

	// 鏡の情報を取得
	DirectX::SimpleMath::Vector3 mirrorPos = m_pOwnTransform->GetWorldPosition();
	DirectX::SimpleMath::Vector3 mirrorNormal = m_pOwnTransform->GetForward();

	// メインカメラの情報を取得
	DirectX::SimpleMath::Vector3 mainCameraPos = m_mainCameraTransform->GetWorldPosition();
	DirectX::SimpleMath::Vector3 mainCameraForward = m_mainCameraTransform->GetForward();
	DirectX::SimpleMath::Vector3 mainCameraUp = m_mainCameraTransform->GetUp();

	// メインカメラと鏡の距離を計算
	float mainCameraDistance = (mainCameraPos - mirrorPos).Dot(mirrorNormal);

	// 鏡の反射位置を計算
	DirectX::SimpleMath::Vector3 mirrorCameraPos = mainCameraPos - 2.0f * mainCameraDistance * mirrorNormal;

	// 反射カメラの各軸ベクトルを求める
	DirectX::SimpleMath::Vector3 reflectedForward =
		mainCameraForward -
		2.0f * mainCameraForward.Dot(mirrorNormal) * mirrorNormal;

	DirectX::SimpleMath::Vector3 reflectedUp =
		mainCameraUp -
		2.0f * mainCameraUp.Dot(mirrorNormal) * mirrorNormal;

	DirectX::SimpleMath::Vector3 reflectedRight = reflectedForward.Cross(reflectedUp);

	// 回転行列を作成
	DirectX::SimpleMath::Matrix rotationMatrix;
	rotationMatrix.Right(reflectedRight);
	rotationMatrix.Up(reflectedUp);
	rotationMatrix.Forward(reflectedForward);

	DirectX::SimpleMath::Quaternion rotation = DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(rotationMatrix);

	// 鏡のカメラに設定
	m_mirrorCameraTransform->SetWorldPosition(mirrorCameraPos);
	m_mirrorCameraTransform->SetWorldRotation(rotation);
}
