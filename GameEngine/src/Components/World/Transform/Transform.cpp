/**
 * @file    Transform.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/04/02
 */

#include "pch.h"
#include "Components/World/Transform/Transform.h"

using namespace DirectX;

namespace RHEngine
{
	Transform::Transform(IComponentOwner* pOwner)
		: WorldComponentBase(pOwner)
		, m_localPosition{ 0, 0, 0 }
		, m_localRotation{ DirectX::SimpleMath::Quaternion::Identity }
		, m_localScale{ 1, 1, 1 }
		, m_worldMatrix{}
		, m_isDirty{ true }
		, m_nowVersion{ 0 }
		, m_pParent{ nullptr }
		, m_children{}
		, m_addCache{ 0, 0, 0 }
		, m_changeCache{ false }
	{
		ADD_PROPERTY(Transform, m_localPosition);
		ADD_PROPERTY(Transform, m_localRotation);
		ADD_PROPERTY(Transform, m_localScale);
	}

	Transform::~Transform()
	{
		// 親がいれば親から自分を削除
		if (m_pParent)
		{
			m_pParent->RemoveChild(this);
		}
		// 子供を解放
		RemoveChildren();
	}

	/// <summary>
	/// 親を設定する関数
	/// </summary>
	/// <param name="parent"></param>
	void Transform::SetParent(Transform* pParent)
	{
		// 親が変わらないなら何もしない
		if (m_pParent == pParent) return;

		// 自分を親にしようとしていたら
		if (pParent == this)
		{
			LOG_WARN("Cannot set itself as parent.");
			return;
		}

		// 子孫を親にしようとしていたら
		if (IsDescendantOf(pParent))
		{
			LOG_WARN("Cannot set a descendant as parent.");
			return;
		}

		// 自身がDontDestroyOnLoadなら
		if (GetOwn()->IsDontDestroyOnLoad())
		{
			LOG_WARN("Cannot set parent to a DontDestroyOnLoad GameObject.");
			return;
		}

		// ワールド行列を取得
		auto& world = GetWorldMatrix();

		// 別の親に所属していたら
		if (m_pParent) m_pParent->RemoveChild(this);    // 親から自分を削除

		// 親のワールド行列を取得
		SimpleMath::Matrix parentWorld = (pParent ? pParent->GetWorldMatrix() : SimpleMath::Matrix::Identity);

		// 新しいローカル行列を算出
		SimpleMath::Matrix newLocal = world * parentWorld.Invert();

		// ローカル情報にセット
		SimpleMath::Vector3 s; SimpleMath::Quaternion r; SimpleMath::Vector3 t;
		newLocal.Decompose(s, r, t);

		m_localPosition = t;
		m_localRotation = r;
		m_localScale = s;

		m_pParent = pParent;

		// 新しい親に自分を追加
		if (m_pParent) m_pParent->AddChild(this);

		// 変化フラグを立てる
		SetDirty();
	}

	/// <summary>
	/// 全ての子供を解放する関数
	/// </summary>
	void Transform::RemoveChildren()
	{
		// 現在の子リストをコピーする
		auto tempChildren = m_children;

		// コピーしたリストを使って処理
		for (auto* pChild : tempChildren)
		{
			pChild->SetParent(nullptr);
		}
		m_children.clear();
	}

	bool Transform::IsDescendantOf(Transform* pTarget)
	{
		Transform* pCurrent = pTarget;

		// pCurrentがnullになるまでループ
		while (pCurrent != nullptr)
		{
			// 自分と同じかチェック
			if (pCurrent == this)
			{
				return true;
			}

			// 親を辿る
			pCurrent = pCurrent->m_pParent;
		}

		// 最後まで到達した時
		return false;
	}

	void Transform::UpdateCache() const
	{
		using namespace DirectX::SimpleMath;

		// 各ワールド成分を親から継承
		if (m_pParent) {
			m_worldScaleMatrix = Matrix::CreateScale(m_localScale) * m_pParent->GetWorldScaleMatrix();
			m_worldRotationMatrix = Matrix::CreateFromQuaternion(m_localRotation) * m_pParent->GetWorldRotationMatrix();

			// 親のワールド行列を使用して座標変換
			Vector3 worldPos = Vector3::Transform(m_localPosition, m_pParent->GetWorldMatrix());
			m_worldPositionMatrix = Matrix::CreateTranslation(worldPos);
		}
		else {
			m_worldScaleMatrix = Matrix::CreateScale(m_localScale);
			m_worldRotationMatrix = Matrix::CreateFromQuaternion(m_localRotation);
			m_worldPositionMatrix = Matrix::CreateTranslation(m_localPosition);
		}

		// --- ワールド行列の更新 --- //
		m_worldMatrix = m_worldScaleMatrix * m_worldRotationMatrix * m_worldPositionMatrix;

		// フラグのリセット
		m_isDirty = false;
	}

	void Transform::SetWorldPosition(const DirectX::SimpleMath::Vector3& pos)
	{
		if (m_pParent == nullptr) {
			// 親がいなければワールド＝ローカル
			m_localPosition = pos;
		}
		else {
			// 親がいる場合、親の逆行列をかけて「ローカル座標」に変換して保存
			SimpleMath::Matrix invParentWorld = m_pParent->GetWorldMatrix().Invert();
			m_localPosition = SimpleMath::Vector3::Transform(pos, invParentWorld);
		}
		// 行列の再計算フラグを立てる
		SetDirty();
	}

	void Transform::SetWorldRotation(const DirectX::SimpleMath::Quaternion& rot)
	{
		if (m_pParent == nullptr) {
			// 親がいなければワールド＝ローカル
			m_localRotation = rot;
		}
		else {
			// 親のワールド回転を取得
			DirectX::SimpleMath::Quaternion parentWorldRotation = m_pParent->GetWorldRotation();
			DirectX::SimpleMath::Quaternion invParentRotation;

			parentWorldRotation.Inverse(invParentRotation);

			m_localRotation = rot * invParentRotation;
		}
		// 行列の再計算フラグを立てる
		SetDirty();
	}

	void Transform::SetWorldMatrix(const DirectX::SimpleMath::Matrix& mat)
	{
		// 親がいる場合
		if (m_pParent)
		{
			// 親の逆行列を取得
			auto invParent = m_pParent->GetWorldMatrix().Invert();

			// 自身のローカルに変換
			auto local = mat * invParent;

			// 分解し変数に代入
			local.Decompose(
				m_localScale,
				m_localRotation,
				m_localPosition
			);
		}
		// 親がいない場合
		else
		{
			auto world = mat;

			// 分解し変数に代入
			world.Decompose(
				m_localScale,
				m_localRotation,
				m_localPosition
			);
		}

		SetDirty();
	}

	void Transform::LookAt(const DirectX::SimpleMath::Vector3& target, const DirectX::SimpleMath::Vector3& up)
	{
		DirectX::SimpleMath::Vector3 currentPos = GetWorldPosition();

		// 前方向を算出
		DirectX::SimpleMath::Vector3 forward = target - currentPos;
		forward.Normalize();

		// 前方向に対するUpの平行成分を除去
		DirectX::SimpleMath::Vector3 realUp = up - forward * up.Dot(forward);
		realUp.Normalize();

		// 右方向を算出
		DirectX::SimpleMath::Vector3 right = forward.Cross(realUp);
		right.Normalize();

		DirectX::SimpleMath::Matrix rotationMatrix;
		rotationMatrix.Right(right);
		rotationMatrix.Up(realUp);
		rotationMatrix.Forward(forward);

		DirectX::SimpleMath::Quaternion rotation = DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(rotationMatrix);

		SetWorldRotation(rotation);
	}

	void Transform::ReflectCache()
	{
		if (!m_changeCache) return;

		AddWorldPosition(m_addCache);
		m_addCache = { 0, 0, 0 };
		m_changeCache = false;
	}

	/// <summary>
	/// Dirtyフラグをセットする関数
	/// </summary>
	void Transform::SetDirty()
	{
		if (m_isDirty) return;
		m_isDirty = true;
		m_nowVersion++;

		// 子オブジェクトのフラグもセット
		for (auto* pChild : m_children) pChild->SetDirty();
	}
	 
	const SimpleMath::Vector3 Transform::GetWorldPosition() const
	{
		if (m_pParent)
		{
			// 最新のワールド行列を取得
			auto& world = GetWorldPositionMatrix();

			// 位置成分を返す
			return world.Translation();
		}

		return m_localPosition;
	}

	const SimpleMath::Quaternion Transform::GetWorldRotation() const
	{
		if (m_pParent)
		{
			// キャッシュ更新
			if (m_isDirty) UpdateCache();

			// 回転行列からクォータニオンを作る
			return SimpleMath::Quaternion::CreateFromRotationMatrix(m_worldRotationMatrix);
		}
		return m_localRotation;
	}

	const SimpleMath::Vector3 Transform::GetWorldEulerAngle() const
	{
		if (m_pParent)
		{
			return GetWorldRotation().ToEuler();
		}
		return GetLocalEulerAngle();
	}

	const DirectX::SimpleMath::Vector3 Transform::GetWorldScale() const 
	{
		if (m_pParent)
		{
			// キャッシュ更新
			if (m_isDirty) UpdateCache();

			return { m_worldScaleMatrix._11, m_worldScaleMatrix._22, m_worldScaleMatrix._33 };
		}
		return m_localScale;
	}
}	// namespace RHEngine
