#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "NGJMainMenuWidget.generated.h"

class UButton;
class UCheckBox;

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
	/** BGM·효과음 CheckBox와 확인 버튼 이벤트를 등록합니다. */
	virtual void NativeOnInitialized() override;

	/** 현재 사운드 설정을 두 CheckBox에 표시합니다. */
	virtual void NativeConstruct() override;

	/** CheckBox와 확인 버튼 이벤트를 정리합니다. */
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
	/** BGM CheckBox 상태를 SoundSubsystem에 즉시 적용합니다. */
	UFUNCTION()
	void HandleBGMToggleChanged(bool bIsChecked);

	/** 효과음 CheckBox 상태를 SoundSubsystem에 즉시 적용합니다. */
	UFUNCTION()
	void HandleSFXToggleChanged(bool bIsChecked);

	/** 설정 완료 이벤트를 호출하고 현재 위젯을 닫습니다. */
	UFUNCTION()
	void HandleConfirmButtonClicked();


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** BGM 활성화 여부를 변경하는 CheckBox입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCheckBox> BGMToggle;

	/** 효과음 활성화 여부를 변경하는 CheckBox입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCheckBox> SFXToggle;

	/** 설정 화면을 닫는 확인 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ConfirmButton;
};
