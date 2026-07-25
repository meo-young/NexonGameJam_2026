#pragma once

#include "CoreMinimal.h"
#include "Data/Endless/NGJEndlessModeData.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EndlessModeSubsystem.generated.h"

class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FNGJEndlessRoundStarted,
	int32, Round,
	FString, AnswerWord,
	int32, TimeLimit
);

/** Owns the persistent runtime state of an Endless Mode run. */
UCLASS()
class NEXONGAMEJAM_API UEndlessModeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UEndlessModeSubsystem& Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Loads the single Endless Mode configuration row and rebuilds its valid word pool. */
	UFUNCTION(BlueprintCallable, Category = "Endless")
	bool InitializeFromDataTable(UDataTable* DataTable);

	/** Clears all run progress while preserving the loaded configuration. */
	UFUNCTION(BlueprintCallable, Category = "Endless")
	void ResetRun();

	/** Selects a non-repeating answer and begins the next round. */
	UFUNCTION(BlueprintCallable, Category = "Endless")
	bool StartNextRound();

	/** Marks the active round as cleared and preserves its score for the next round. */
	UFUNCTION(BlueprintCallable, Category = "Endless")
	bool CompleteCurrentRound();

	/** Ends the active round without increasing the clear count. */
	UFUNCTION(BlueprintCallable, Category = "Endless")
	void EndCurrentRound();

	UFUNCTION(BlueprintPure, Category = "Endless")
	bool IsConfigurationValid() const { return bConfigurationValid; }

	UFUNCTION(BlueprintPure, Category = "Endless")
	bool IsRoundActive() const { return bRoundActive; }

	UFUNCTION(BlueprintPure, Category = "Endless")
	int32 GetCurrentRound() const { return CurrentRound; }

	UFUNCTION(BlueprintPure, Category = "Endless")
	int32 GetClearedRoundCount() const { return ClearedRoundCount; }

	UFUNCTION(BlueprintPure, Category = "Endless")
	const FString& GetCurrentAnswerWord() const { return CurrentAnswerWord; }

	UFUNCTION(BlueprintPure, Category = "Endless")
	int32 GetCurrentTimeLimit() const;

	const FNGJEndlessModeData& GetConfiguration() const
	{
		return Configuration;
	}

	UPROPERTY(BlueprintAssignable, Category = "Endless")
	FNGJEndlessRoundStarted OnRoundStarted;

private:
	bool BuildValidWordPool();
	FString MakeWordKey(const FString& Word) const;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> ConfigurationDataTable;

	UPROPERTY(Transient)
	FNGJEndlessModeData Configuration;

	UPROPERTY(Transient)
	TArray<FString> ValidWords;

	UPROPERTY(Transient)
	TSet<FString> UsedWordKeys;

	UPROPERTY(Transient)
	FString CurrentAnswerWord;

	UPROPERTY(Transient)
	FString PreviousAnswerWord;

	UPROPERTY(Transient)
	int32 CurrentRound = 0;

	UPROPERTY(Transient)
	int32 ClearedRoundCount = 0;

	UPROPERTY(Transient)
	bool bConfigurationValid = false;

	UPROPERTY(Transient)
	bool bRoundActive = false;
};
