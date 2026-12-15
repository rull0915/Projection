/**
 * @file    GameMath.h
 * @author  Hoshino Ryunosuke
 * @date    2026/06/27
 *
 * @brief   数学関数
 */
#pragma once

namespace MyMath
{
	// ベクトルを特定のベクトルに変換するクォータニオンを返す関数
	DirectX::SimpleMath::Quaternion FromToRotation(DirectX::SimpleMath::Vector3 from, DirectX::SimpleMath::Vector3 to);
}
