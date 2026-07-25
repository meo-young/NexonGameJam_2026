#pragma once

#include "CoreMinimal.h"
#include "Data/Stage/NGJPlayMode.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StageSubsystem.generated.h"

/** 현재 스테이지 인덱스가 변경되었을 때 이전 값과 새로운 값을 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FNGJStageChanged,
	int32, PreviousStageIndex,
	int32, CurrentStageIndex
);

/**
 * 게임 전체에서 현재 스테이지 인덱스를 관리하는 서브시스템입니다.
 * GameInstanceSubsystem이므로 레벨이 변경되어도 현재 인덱스가 유지됩니다.
 */
UCLASS()
class NEXONGAMEJAM_API UStageSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// Singleton
// ─────────────────────────────────────────────────────────────
public:
	/** WorldContextObject으로 StageSubsystem을 반환합니다. */
	static UStageSubsystem& Get(const UObject* WorldContextObject);


// ─────────────────────────────────────────────────────────────
// Stage Event
// ─────────────────────────────────────────────────────────────
public:
	/** 현재 스테이지 인덱스가 변경되었을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "스테이지")
	FNGJStageChanged OnStageChanged;


// ─────────────────────────────────────────────────────────────
// Stage Function
// ─────────────────────────────────────────────────────────────
public:
	/** 현재 스테이지 인덱스를 반환합니다. 인덱스는 0부터 시작합니다. */
	UFUNCTION(BlueprintPure, Category = "스테이지")
	int32 GetCurrentStageIndex() const { return CurrentStageIndex; }

	/** 현재 스테이지 인덱스를 변경하고 OnStageChanged 이벤트를 호출합니다. */
	UFUNCTION(BlueprintCallable, Category = "스테이지")
	void SetCurrentStageIndex(int32 NewStageIndex);

	/** 현재 스테이지 인덱스를 1 증가시킵니다. */
	UFUNCTION(BlueprintCallable, Category = "스테이지")
	void AdvanceStage();

	/** 현재 스테이지 인덱스를 0으로 초기화합니다. */
	UFUNCTION(BlueprintCallable, Category = "스테이지")
	void ResetStage();

	UFUNCTION(BlueprintPure, Category = "Stage")
	ENGJPlayMode GetCurrentPlayMode() const { return CurrentPlayMode; }

	UFUNCTION(BlueprintCallable, Category = "Stage")
	void SetCurrentPlayMode(ENGJPlayMode NewPlayMode);


// ─────────────────────────────────────────────────────────────
// Stage State
// ─────────────────────────────────────────────────────────────
private:
	/** 현재 진행 중인 스테이지의 0 기반 인덱스입니다. */
	UPROPERTY(VisibleAnywhere, BlueprintGetter = GetCurrentStageIndex, Category = "스테이지")
	int32 CurrentStageIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintGetter = GetCurrentPlayMode, Category = "Stage")
	ENGJPlayMode CurrentPlayMode = ENGJPlayMode::Normal;
};
