#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "NGJMainMenuWidget.generated.h"

class UButton;
class UProgressBar;
class USlider;

/** 메인 메뉴 설정 확인이 완료되었을 때 호출되는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNGJMainMenuSettingsConfirmed);

/** 메인 메뉴에서 BGM과 효과음 설정을 변경하는 위젯입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJMainMenuWidget : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** BGM·효과음 Slider와 확인 버튼 이벤트를 등록합니다. */
	virtual void NativeOnInitialized() override;

	/** 현재 사운드 볼륨을 두 Slider와 ProgressBar에 표시합니다. */
	virtual void NativeConstruct() override;

	/** Slider와 확인 버튼 이벤트를 정리합니다. */
	virtual void NativeDestruct() override;


// ─────────────────────────────────────────────────────────────
// Settings Event
// ─────────────────────────────────────────────────────────────
public:
	/** 확인 버튼으로 설정 화면을 닫을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "Settings")
	FNGJMainMenuSettingsConfirmed OnSettingsConfirmed;


// ─────────────────────────────────────────────────────────────
// Settings Function
// ─────────────────────────────────────────────────────────────
protected:
	/** BGM Slider 값을 SoundSubsystem과 ProgressBar에 즉시 적용합니다. */
	UFUNCTION()
	void HandleBGMVolumeChanged(float Value);

	/** 효과음 Slider 값을 SoundSubsystem과 ProgressBar에 즉시 적용합니다. */
	UFUNCTION()
	void HandleSFXVolumeChanged(float Value);

	/** 설정 완료 이벤트를 호출하고 현재 위젯을 닫습니다. */
	UFUNCTION()
	void HandleConfirmButtonClicked();


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 현재 BGM 볼륨을 표시하는 ProgressBar입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BGMBar;

	/** BGM 볼륨을 조절하는 Slider입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> BGMSlider;

	/** 현재 효과음 볼륨을 표시하는 ProgressBar입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> SFXBar;

	/** 효과음 볼륨을 조절하는 Slider입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> SFXSlider;

	/** 설정 화면을 닫는 확인 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ConfirmButton;
};
