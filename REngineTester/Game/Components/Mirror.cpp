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

	// 鏡の向きの計算
	DirectX::SimpleMath::Vector3 mirrorCameraForward = mirrorPos - mirrorCameraPos;

	DirectX::SimpleMath::Matrix rotationMatrix;
	//rotationMatrix.Right(mirrorCameraRight);
	//rotationMatrix.Up(mirrorCameraUp);
	rotationMatrix.Forward(mirrorCameraForward);

	DirectX::SimpleMath::Quaternion rotation = DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(rotationMatrix);

	// 鏡のカメラに設定
	m_mirrorCameraTransform->SetWorldPosition(mirrorCameraPos);
	m_mirrorCameraTransform->SetLocalRotation(rotation);

	//--------------------- カメラの設定の計算 ----------------------//

	// 焦点距離と表示したい鏡面サイズから画角(FOV)を計算する
	float distance = (mirrorCameraPos - mirrorPos).Length();
	float size = m_pOwnTransform->GetWorldScale().x;

	float mirrorFieldOfView = 2 * std::atan(size / (2 * distance));

	m_mirrorCamera->SetFov(mirrorFieldOfView);
}
