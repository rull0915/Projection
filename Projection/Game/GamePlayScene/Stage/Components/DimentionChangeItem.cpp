/**
 * @file    DimentionChangeItem.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/12/23
 */

#include "pch.h"
#include "DimentionChangeItem.h"

#include "Physics/HitContact.h"
#include "Components/World/Collider/3D/ColliderBase.h"
#include "Game/GamePlayScene/Player/Player.h"

DimentionChangeItem::DimentionChangeItem(RHEngine::IComponentOwner* own)
	: WorldComponentBase(own)
	, m_hitted{ false }
{
}

// トリガーで衝突したら
void DimentionChangeItem::OnTriggerEnter(RHEngine::HitContact & contact)
{
	if (m_hitted) return;

	// プレイヤーとぶつかったら
	if (contact.other->GetTag() == "Player")
	{
		// プレイヤーコンポーネントを取得
		if (Player* pPlayer = contact.other->GetComponent<Player>())
		{
			// 次元変更回数を1増やす
			pPlayer->SetChangeCount(pPlayer->GetChangeCount() + 1);

			m_hitted = true;
		}

		// 自身を削除
		GetOwn()->Destroy();
	}
}
