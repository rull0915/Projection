#pragma once

#include "Components/World/WorldComponentBase.h"

class TestComponent : public RHEngine::WorldComponentBase
{
public:
	DECLARE_COMPONENT_TYPE(WorldComponentBase);

public:
	TestComponent(RHEngine::IComponentOwner* own)
		: WorldComponentBase(own)
	{
	}
	~TestComponent() = default;

	void Start() override;

	void Update(const RHEngine::GameTimer& gameTimer) override;
};
