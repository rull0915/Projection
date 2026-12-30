/**
 * @file    BGMPlayer.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/12/30
 */

#include "pch.h"
#include "BGMPlayer.h"

BGMPlayer::BGMPlayer(RHEngine::IComponentOwner* own)
	: WorldComponentBase(own)
{
}

void BGMPlayer::Start()
{
	// シーンロード時に破棄されないように
	GetOwn()->DontDestroyOnLoad();
}
