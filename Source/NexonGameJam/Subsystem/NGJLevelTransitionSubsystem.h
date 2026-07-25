#pragma once

#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NGJLevelTransitionSubsystem.generated.h"

class SImage;
class UWorld;

/**
 * 레벨 전환 전후에 전체 화면 검정 페이드를 표시합니다.
 * GameInstanceSubsystem이므로 레벨이 교체되는 동안에도 오버레이와 전환 상태가 유지됩니다.
 */
UCLASS()
class NEXONGAMEJAM_API UNGJLevelTransitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** WorldContextObject으로 레벨 전환 서브시스템을 반환합니다. */
	static UNGJLevelTransitionSubsystem& Get(const UObject* WorldContextObject);

	/**
	 * 검정색으로 Fade Out한 뒤 지정한 레벨을 열고 Fade In합니다.
	 * 이미 전환 중이거나 레벨이 비어 있으면 false를 반환합니다.
	 */
	bool TransitionToLevel(
		const TSoftObjectPtr<UWorld>& Level,
		float FadeOutDuration = 0.75f,
		float FadeInDuration = 0.75f
	);

	/**
	 * 검정색으로 Fade Out한 뒤 이름으로 지정한 레벨을 열고 Fade In합니다.
	 * 현재 레벨 재시작처럼 소프트 월드 참조가 없는 전환에 사용합니다.
	 */
	bool TransitionToLevel(
		FName LevelName,
		float FadeOutDuration = 0.75f,
		float FadeInDuration = 0.75f
	);

	/** 현재 레벨 전환 연출이 진행 중인지 반환합니다. */
	bool IsTransitioning() const;

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	enum class ETransitionState : uint8
	{
		Idle,
		FadingOut,
		ReadyToLoad,
		WaitingForLoad,
		FadingIn
	};

	/** Core Ticker에서 검정 오버레이의 투명도를 갱신합니다. */
	bool TickTransition(float DeltaTime);

	/** 새 맵 로드가 끝나면 검정 화면에서 Fade In을 시작합니다. */
	void HandlePostLoadMap(UWorld* LoadedWorld);

	/** 전체 화면 검정 오버레이를 GameViewport 최상단에 추가합니다. */
	bool AddFadeOverlay();

	/** GameViewport에서 검정 오버레이를 제거합니다. */
	void RemoveFadeOverlay();

	/** 검정 오버레이의 불투명도를 0~1 범위로 설정합니다. */
	void SetFadeOpacity(float Opacity);

	ETransitionState TransitionState = ETransitionState::Idle;
	TSoftObjectPtr<UWorld> PendingLevel;
	FName PendingLevelName = NAME_None;
	TSharedPtr<SImage> FadeImage;

	float TransitionElapsed = 0.0f;
	float CurrentFadeOutDuration = 0.75f;
	float CurrentFadeInDuration = 0.75f;

	FTSTicker::FDelegateHandle TransitionTickerHandle;
	FDelegateHandle PostLoadMapHandle;
};
