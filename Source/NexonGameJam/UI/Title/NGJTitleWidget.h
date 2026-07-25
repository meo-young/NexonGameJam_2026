#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "NGJTitleWidget.generated.h"

class UButton;
class UWorld;
class UNGJDescriptionWidget;
class UNGJMainMenuWidget;
class UNGJNameWidget;
class FReply;
struct FGeometry;
struct FPointerEvent;

/** 타이틀 메뉴의 시작·게임 설명·종료 동작을 처리하는 위젯입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJTitleWidget : public UNGJUserWidget
{
	GENERATED_BODY()

public:
	UNGJTitleWidget(const FObjectInitializer& ObjectInitializer);

protected:
	/** 세 메뉴 버튼의 클릭 이벤트를 등록합니다. */
	virtual void NativeOnInitialized() override;

	/** 타이틀 화면이 표시될 때 UI 전용 입력 모드와 마우스 커서를 설정합니다. */
	virtual void NativeConstruct() override;

	/** 버튼 이벤트와 열려 있는 설명 위젯을 정리합니다. */
	virtual void NativeDestruct() override;

	/** 버튼 이외 영역의 클릭을 소비하고 마우스 커서 설정을 유지합니다. */
	virtual FReply NativeOnMouseButtonDown(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent
	) override;

	/** Fade 연출과 함께 스테이지 선택 레벨로 이동합니다. */
	UFUNCTION()
	void HandleStartButtonClicked();

	UFUNCTION()
	void HandlePlayerNameConfirmed(FString PlayerName);

	/** 게임 설명 위젯을 화면 최상단에 표시합니다. */
	UFUNCTION()
	void HandleDescriptionButtonClicked();

	/** 사운드 설정 위젯을 화면 최상단에 표시합니다. */
	UFUNCTION()
	void HandleSettingButtonClicked();

	/** 설정 위젯이 닫히면 타이틀 화면의 입력 포커스를 복구합니다. */
	UFUNCTION()
	void HandleSettingsConfirmed();

	/** 실행 중인 게임을 종료합니다. */
	UFUNCTION()
	void HandleExitButtonClicked();

	UFUNCTION()
	void HandleStartButtonHovered();

	UFUNCTION()
	void HandleStartButtonUnhovered();

	UFUNCTION()
	void HandleDescriptionButtonHovered();

	UFUNCTION()
	void HandleDescriptionButtonUnhovered();

	UFUNCTION()
	void HandleExitButtonHovered();

	UFUNCTION()
	void HandleExitButtonUnhovered();

	void ApplyButtonVisualState(UButton* Button, bool bHovered);

	void ResetButtonVisualStates();

	/** Fade 전환 중 메뉴 버튼이 다시 눌리지 않도록 활성 상태를 변경합니다. */
	void SetMenuButtonsEnabled(bool bEnabled);

	/** 뷰포트의 마우스 캡처를 해제하고 타이틀 UI 입력 모드를 적용합니다. */
	void ApplyTitleInputMode();

protected:
	/** 시작 버튼으로 이동할 스테이지 선택 레벨입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "타이틀|레벨")
	TSoftObjectPtr<UWorld> StageSelectLevel;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Title|UI")
	TSubclassOf<UNGJNameWidget> NameWidgetClass;

	/** 게임 설명 버튼으로 생성할 위젯 클래스입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "타이틀|UI")
	TSubclassOf<UNGJDescriptionWidget> DescriptionWidgetClass;

	/** 설정 버튼으로 생성할 메인 메뉴 위젯 클래스입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "타이틀|UI")
	TSubclassOf<UNGJMainMenuWidget> MainMenuWidgetClass;

	/** 검정 화면으로 변하는 Fade Out 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "타이틀|화면 전환", meta = (ClampMin = "0.0"))
	float TransitionFadeOutDuration = 0.75f;

	/** 스테이지 선택 화면에서 검정 화면이 사라지는 Fade In 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "타이틀|화면 전환", meta = (ClampMin = "0.0"))
	float TransitionFadeInDuration = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "타이틀|버튼 연출", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NormalButtonOpacity = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "타이틀|버튼 연출", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HoveredButtonOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "타이틀|버튼 연출", meta = (ClampMin = "0.0"))
	float NormalButtonScale = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "타이틀|버튼 연출", meta = (ClampMin = "0.0"))
	float HoveredButtonScale = 1.0f;

	/** 게임 시작 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> StartButton;

	/** 게임 설명 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> DescriptionButton;

	/** 게임 종료 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ExitButton;

	/** 사운드 설정 화면을 여는 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SettingButton;

private:
	/** 현재 화면에 표시 중인 게임 설명 위젯입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UNGJDescriptionWidget> DescriptionWidgetInstance;

	/** 현재 화면에 표시 중인 사운드 설정 위젯입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UNGJMainMenuWidget> MainMenuWidgetInstance;

	UPROPERTY(Transient)
	TObjectPtr<UNGJNameWidget> NameWidgetInstance;
};
