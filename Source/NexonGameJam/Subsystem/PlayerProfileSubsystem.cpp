#include "PlayerProfileSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UPlayerProfileSubsystem& UPlayerProfileSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(
		WorldContextObject,
		EGetWorldErrorMode::Assert
	);
	check(World);

	UPlayerProfileSubsystem* Subsystem =
		UGameInstance::GetSubsystem<UPlayerProfileSubsystem>(World->GetGameInstance());
	check(Subsystem);
	return *Subsystem;
}

bool UPlayerProfileSubsystem::SetPlayerName(const FString& NewPlayerName)
{
	const FString TrimmedPlayerName = NewPlayerName.TrimStartAndEnd();
	if (TrimmedPlayerName.IsEmpty())
	{
		return false;
	}

	if (PlayerName == TrimmedPlayerName)
	{
		return true;
	}

	PlayerName = TrimmedPlayerName;
	OnPlayerNameChanged.Broadcast(PlayerName);
	return true;
}

void UPlayerProfileSubsystem::ClearPlayerName()
{
	if (PlayerName.IsEmpty())
	{
		return;
	}

	PlayerName.Empty();
	OnPlayerNameChanged.Broadcast(PlayerName);
}
