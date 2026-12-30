/**
 * @file    TestComponent.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/02
 *
 * @brief   エンジン機能テスト用コンポーネント
 */

#pragma once

#include "Components/World/WorldComponentBase.h"

struct Charactor : public RHEngine::PropertyObject
{
	std::variant<int, float> type;
	std::string name{};
	int hp{};

	Charactor()
	{
		ADD_PROPERTY(Charactor, type);
		ADD_PROPERTY(Charactor, name);
		ADD_PROPERTY(Charactor, hp);
	}
};

class TestComponent : public RHEngine::WorldComponentBase
{
public:
	DECLARE_COMPONENT_TYPE(WorldComponentBase);

private:
	std::vector<int> m_numbers;
	std::string m_name;

public:
	TestComponent(RHEngine::IComponentOwner* own)
		: WorldComponentBase(own)
	{
		ADD_PROPERTY(TestComponent, m_numbers);
		ADD_PROPERTY(TestComponent, m_name);
	}
	~TestComponent() = default;

	void Start() override;

	void Update(const RHEngine::GameTimer& gameTimer) override;
};
