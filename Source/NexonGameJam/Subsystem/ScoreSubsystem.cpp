#include "ScoreSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UScoreSubsystem& UScoreSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(
		WorldContextObject,
		EGetWorldErrorMode::Assert
	);
	check(World);

	UScoreSubsystem* Subsystem =
		UGameInstance::GetSubsystem<UScoreSubsystem>(World->GetGameInstance());
	check(Subsystem);
	return *Subsystem;
}

void UScoreSubsystem::ResetScore()
{
	TotalScore = 0;
}

int32 UScoreSubsystem::CalculateTimeScore(
	const float TotalTime,
	const float RemainingTime
) const
{
	if (TotalTime <= 0)
	{
		return 0;
	}

	const float RemainingRatio = FMath::Clamp(
		RemainingTime / TotalTime,
		0.0f,
		1.0f
	);
	return FMath::RoundToInt(
		RemainingRatio * 100.0f * TimePercentageMultiplier
	);
}

int32 UScoreSubsystem::AddTimeScore(
	const float TotalTime,
	const float RemainingTime,
	const float ScoreMultiplier
)
{
	const int32 BaseScore = CalculateTimeScore(TotalTime, RemainingTime);
	const int32 EarnedScore = FMath::RoundToInt(
		static_cast<float>(BaseScore) * FMath::Max(0.0f, ScoreMultiplier)
	);
	TotalScore = FMath::Max(0, TotalScore + EarnedScore);
	return EarnedScore;
}
