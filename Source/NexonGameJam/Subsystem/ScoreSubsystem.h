#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ScoreSubsystem.generated.h"

/**
 * Calculates time-based scores and owns the accumulated score for one run.
 * A full timer is worth 100 percent multiplied by the score multiplier.
 */
UCLASS()
class NEXONGAMEJAM_API UScoreSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UScoreSubsystem& Get(const UObject* WorldContextObject);

	/** Starts a new normal stage or Endless Mode run with zero score. */
	UFUNCTION(BlueprintCallable, Category = "Score")
	void ResetScore();

	/** Returns round(RemainingTime / TotalTime * 100 * 3). */
	UFUNCTION(BlueprintPure, Category = "Score")
	int32 CalculateTimeScore(float TotalTime, float RemainingTime) const;

	/** Calculates one answer's score, applies a multiplier, and adds it to the run total. */
	UFUNCTION(BlueprintCallable, Category = "Score")
	int32 AddTimeScore(
		float TotalTime,
		float RemainingTime,
		float ScoreMultiplier = 1.0f
	);

	UFUNCTION(BlueprintPure, Category = "Score")
	int32 GetTotalScore() const { return TotalScore; }

private:
	static constexpr float TimePercentageMultiplier = 3.0f;

	UPROPERTY(Transient)
	int32 TotalScore = 0;
};
