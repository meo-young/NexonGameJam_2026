#include "StageSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UStageSubsystem& UStageSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
	check(World);
	UStageSubsystem* Subsystem = UGameInstance::GetSubsystem<UStageSubsystem>(World->GetGameInstance());
	check(Subsystem);
	return *Subsystem;
}

void UStageSubsystem::SetCurrentStageIndex(const int32 NewStageIndex)
{
	const int32 SafeStageIndex = FMath::Max(0, NewStageIndex);
	if (CurrentStageIndex == SafeStageIndex)
	{
		return;
	}

	const int32 PreviousStageIndex = CurrentStageIndex;
	CurrentStageIndex = SafeStageIndex;
	OnStageChanged.Broadcast(PreviousStageIndex, CurrentStageIndex);
}

void UStageSubsystem::AdvanceStage()
{
	SetCurrentStageIndex(CurrentStageIndex + 1);
}

void UStageSubsystem::SetCurrentPlayMode(const ENGJPlayMode NewPlayMode)
{
	CurrentPlayMode = NewPlayMode;
}

void UStageSubsystem::ResetStage()
{
	SetCurrentPlayMode(ENGJPlayMode::Normal);
	SetCurrentStageIndex(0);
}
