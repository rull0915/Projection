/**
 * @file    ControllerUI.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/12/30
 */

#include "pch.h"
#include "ControllerUI.h"

#include "Input/PadInput.h"

ControllerUI::ControllerUI(RHEngine::IComponentOwner* own)
	: BothComponentBase(own)
	, m_targets{}
	, m_oldConnnected{ false }
{
	ADD_PROPERTY(ControllerUI, m_targets);
}

void ControllerUI::Start()
{
	bool connected = RHEngine::Input::Pad::IsConnected();

	for (auto& target : m_targets)
	{
		target->SetActive(connected);
	}

	m_oldConnnected = connected;
}

void ControllerUI::Update(const RHEngine::GameTimer & gameTimer)
{
	bool connected = RHEngine::Input::Pad::IsConnected();

	if (connected != m_oldConnnected)
	{
		m_oldConnnected = connected;

		for (auto& target : m_targets)
		{
			target->SetActive(connected);
		}
	}
}

