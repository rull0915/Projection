#include "pch.h"
#include "TestComponent.h"

void TestComponent::Start()
{
	// シーン変更時に破棄しない設定に
	GetOwn()->DontDestroyOnLoad();
}

void TestComponent::Update(const RHEngine::GameTimer&)
{

}
