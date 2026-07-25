#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "NGJExitWidget.generated.h"

class UButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNGJExitCancelled);

/** 게임 종료 여부를 확인하고 사용자의 선택을 처리하는 팝업 위젯입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJExitWidget : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 예·아니요 버튼의 클릭 이벤트를 등록합니다. */
	virtual void NativeOnInitialized() override;

	/** 팝업이 열린 상태에서 ESC를 누르면 게임으로 돌아갑니다. */
	virtual FReply NativeOnPreviewKeyDown(
		const FGeometry& InGeometry,
		const FKeyEvent& InKeyEvent
	) override;

	/** 위젯 제거 시 예·아니요 버튼의 클릭 이벤트를 정리합니다. */
	virtual void NativeDestruct() override;


// ─────────────────────────────────────────────────────────────
// Exit Function
// ─────────────────────────────────────────────────────────────
public:
	/** 아니요 버튼 또는 ESC로 종료를 취소했을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "Exit")
	FNGJExitCancelled OnExitCancelled;

protected:
	/** 예 버튼을 누르면 실행 중인 게임을 완전히 종료합니다. */
	UFUNCTION()
	void HandleYesButtonClicked();

	/** 아니요 버튼을 누르면 종료 팝업만 화면에서 제거합니다. */
	UFUNCTION()
	void HandleNoButtonClicked();


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 게임 종료를 확정하는 예 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> YesButton;

	/** 게임 종료를 취소하고 팝업을 닫는 아니요 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> NoButton;
};
