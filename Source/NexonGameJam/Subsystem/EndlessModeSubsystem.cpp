#include "EndlessModeSubsystem.h"

#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace
{
	const FSoftObjectPath DefaultEndlessDataTablePath(
		TEXT("/Game/_Nexon/DataTable/DT_EndlessStageData.DT_EndlessStageData")
	);
	const FName DefaultConfigurationRowName(TEXT("Default"));
}

UEndlessModeSubsystem& UEndlessModeSubsystem::Get(
	const UObject* WorldContextObject
)
{
	UWorld* World = GEngine->GetWorldFromContextObject(
		WorldContextObject,
		EGetWorldErrorMode::Assert
	);
	check(World);

	UEndlessModeSubsystem* Subsystem =
		UGameInstance::GetSubsystem<UEndlessModeSubsystem>(
			World->GetGameInstance()
		);
	check(Subsystem);
	return *Subsystem;
}

void UEndlessModeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UDataTable* DefaultDataTable = Cast<UDataTable>(
		DefaultEndlessDataTablePath.TryLoad()
	);
	if (!InitializeFromDataTable(DefaultDataTable))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("DT_EndlessStageData could not initialize Endless Mode.")
		);
	}
}

void UEndlessModeSubsystem::Deinitialize()
{
	OnRoundStarted.Clear();
	ConfigurationDataTable = nullptr;
	Configuration = FNGJEndlessModeData();
	ValidWords.Reset();
	UsedWordKeys.Reset();
	CurrentAnswerWord.Reset();
	PreviousAnswerWord.Reset();
	CurrentRound = 0;
	ClearedRoundCount = 0;
	bConfigurationValid = false;
	bRoundActive = false;

	Super::Deinitialize();
}

bool UEndlessModeSubsystem::InitializeFromDataTable(UDataTable* DataTable)
{
	ConfigurationDataTable = nullptr;
	Configuration = FNGJEndlessModeData();
	bConfigurationValid = false;

	if (!DataTable)
	{
		return false;
	}

	const FNGJEndlessModeData* ConfigurationRow =
		DataTable->FindRow<FNGJEndlessModeData>(
			DefaultConfigurationRowName,
			TEXT("EndlessModeSubsystem::InitializeFromDataTable"),
			false
		);

	if (!ConfigurationRow)
	{
		TArray<FNGJEndlessModeData*> Rows;
		DataTable->GetAllRows<FNGJEndlessModeData>(
			TEXT("EndlessModeSubsystem::InitializeFromDataTable"),
			Rows
		);

		if (Rows.Num() == 1)
		{
			ConfigurationRow = Rows[0];
		}
	}

	if (!ConfigurationRow)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Endless DataTable needs a Default row or exactly one row.")
		);
		return false;
	}

	ConfigurationDataTable = DataTable;
	Configuration = *ConfigurationRow;
	bConfigurationValid = BuildValidWordPool();
	ResetRun();
	return bConfigurationValid;
}

void UEndlessModeSubsystem::ResetRun()
{
	UsedWordKeys.Reset();
	CurrentAnswerWord.Reset();
	PreviousAnswerWord.Reset();
	CurrentRound = 0;
	ClearedRoundCount = 0;
	bRoundActive = false;
}

bool UEndlessModeSubsystem::StartNextRound()
{
	if (!bConfigurationValid || bRoundActive || ValidWords.IsEmpty())
	{
		return false;
	}

	TArray<int32> AvailableWordIndices;
	AvailableWordIndices.Reserve(ValidWords.Num());

	for (int32 WordIndex = 0; WordIndex < ValidWords.Num(); ++WordIndex)
	{
		if (!UsedWordKeys.Contains(MakeWordKey(ValidWords[WordIndex])))
		{
			AvailableWordIndices.Add(WordIndex);
		}
	}

	if (AvailableWordIndices.IsEmpty())
	{
		UsedWordKeys.Reset();

		for (int32 WordIndex = 0; WordIndex < ValidWords.Num(); ++WordIndex)
		{
			if (ValidWords.Num() == 1
				|| !ValidWords[WordIndex].Equals(
					PreviousAnswerWord,
					ESearchCase::IgnoreCase
				))
			{
				AvailableWordIndices.Add(WordIndex);
			}
		}
	}

	if (AvailableWordIndices.IsEmpty())
	{
		return false;
	}

	const int32 SelectedPoolIndex = FMath::RandRange(
		0,
		AvailableWordIndices.Num() - 1
	);
	CurrentAnswerWord = ValidWords[AvailableWordIndices[SelectedPoolIndex]];
	PreviousAnswerWord = CurrentAnswerWord;
	UsedWordKeys.Add(MakeWordKey(CurrentAnswerWord));
	++CurrentRound;
	bRoundActive = true;

	OnRoundStarted.Broadcast(
		CurrentRound,
		CurrentAnswerWord,
		GetCurrentTimeLimit()
	);
	return true;
}

bool UEndlessModeSubsystem::CompleteCurrentRound()
{
	if (!bRoundActive)
	{
		return false;
	}

	bRoundActive = false;
	++ClearedRoundCount;
	return true;
}

void UEndlessModeSubsystem::EndCurrentRound()
{
	bRoundActive = false;
}

int32 UEndlessModeSubsystem::GetCurrentTimeLimit() const
{
	return Configuration.GetTimeLimitForRound(FMath::Max(1, CurrentRound));
}

bool UEndlessModeSubsystem::BuildValidWordPool()
{
	ValidWords.Reset();
	TSet<FString> UniqueWordKeys;

	for (const FString& SourceWord : Configuration.Words)
	{
		const FString Word = SourceWord.TrimStartAndEnd();
		bool bContainsWhitespace = false;
		for (const TCHAR Character : Word)
		{
			if (FChar::IsWhitespace(Character))
			{
				bContainsWhitespace = true;
				break;
			}
		}

		if (Word.IsEmpty() || Word.Len() > 3 || bContainsWhitespace)
		{
			continue;
		}

		const FString WordKey = MakeWordKey(Word);
		if (UniqueWordKeys.Contains(WordKey))
		{
			continue;
		}

		UniqueWordKeys.Add(WordKey);
		ValidWords.Add(Word);
	}

	if (ValidWords.IsEmpty())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Endless Mode has no valid answer words (1-3 letters required).")
		);
		return false;
	}

	return true;
}

FString UEndlessModeSubsystem::MakeWordKey(const FString& Word) const
{
	return Word.TrimStartAndEnd().ToLower();
}
