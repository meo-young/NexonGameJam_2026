#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "NGJEndlessModeData.generated.h"

class UTexture2D;

/**
 * Global configuration for Endless Mode.
 * Create a DataTable with this row type and use a single row named "Default".
 */
USTRUCT(BlueprintType)
struct NEXONGAMEJAM_API FNGJEndlessModeData : public FTableRowBase
{
	GENERATED_BODY()

	/** Candidate answers. Runtime selection ignores empty, duplicate, and over-three-letter entries. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Words")
	TArray<FString> Words;

	/** Time limit for the first round. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Timer", meta = (ClampMin = "1"))
	int32 InitialTimeLimit = 30;

	/** Lowest time limit that later rounds can reach. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Timer", meta = (ClampMin = "1"))
	int32 MinimumTimeLimit = 10;

	/** Number of seconds removed whenever the round increases by one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Timer", meta = (ClampMin = "0"))
	int32 TimeDecreasePerRound = 1;

	/** AI가 오답을 말했을 때 현재 라운드 제한 시간에서 차감할 초입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Timer", meta = (ClampMin = "0"))
	int32 IncorrectAnswerTimePenalty = 5;

	/** Score multiplier used by the first round. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Score", meta = (ClampMin = "0.0"))
	float InitialScoreMultiplier = 1.0f;

	/** Amount added to the score multiplier whenever the round increases by one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Score", meta = (ClampMin = "0.0"))
	float ScoreMultiplierIncreasePerRound = 0.1f;

	/** Highest score multiplier that later rounds can reach. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Score", meta = (ClampMin = "0.0"))
	float MaximumScoreMultiplier = 3.0f;

	/** Duration for which the success character images remain visible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Flow", meta = (ClampMin = "0.0"))
	float SuccessImageDisplayDuration = 1.0f;

	/** Duration for which the Fail character images remain visible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Flow", meta = (ClampMin = "0.0"))
	float FailImageDisplayDuration = 1.0f;

	/** Delay after restoring the default images before showing the next answer popup. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Flow", meta = (ClampMin = "0.0"))
	float NextRoundPopupDelay = 0.5f;

	/** Additional OpenAI instructions that define the Endless Mode character. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|AI", meta = (MultiLine = true))
	FString AICharacterInstructions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Background|Default")
	TSoftObjectPtr<UTexture2D> LeftBackgroundImage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Background|Default")
	TSoftObjectPtr<UTexture2D> RightBackgroundImage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Background|Fail")
	TSoftObjectPtr<UTexture2D> LeftFailBackgroundImage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Background|Fail")
	TSoftObjectPtr<UTexture2D> RightFailBackgroundImage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Background|Success")
	TSoftObjectPtr<UTexture2D> LeftSuccessBackgroundImage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endless|Background|Success")
	TSoftObjectPtr<UTexture2D> RightSuccessBackgroundImage;

	/** Returns the clamped time limit for a one-based round number. */
	int32 GetTimeLimitForRound(const int32 Round) const
	{
		const int32 SafeInitialTime = FMath::Max(1, InitialTimeLimit);
		const int32 SafeMinimumTime = FMath::Clamp(
			MinimumTimeLimit,
			1,
			SafeInitialTime
		);
		const int64 CompletedRounds =
			static_cast<int64>(FMath::Max(1, Round) - 1);
		const int64 TotalDecrease =
			CompletedRounds * FMath::Max(0, TimeDecreasePerRound);

		return static_cast<int32>(FMath::Max<int64>(
			SafeMinimumTime,
			static_cast<int64>(SafeInitialTime) - TotalDecrease
		));
	}

	/** Returns the clamped score multiplier for a one-based round number. */
	float GetScoreMultiplierForRound(const int32 Round) const
	{
		const float SafeInitialMultiplier = FMath::Max(0.0f, InitialScoreMultiplier);
		const float SafeMaximumMultiplier = FMath::Max(
			SafeInitialMultiplier,
			MaximumScoreMultiplier
		);
		const float CompletedRounds = static_cast<float>(FMath::Max(1, Round) - 1);
		const float RoundMultiplier =
			SafeInitialMultiplier
			+ CompletedRounds * FMath::Max(0.0f, ScoreMultiplierIncreasePerRound);

		return FMath::Min(RoundMultiplier, SafeMaximumMultiplier);
	}
};
