#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "GameFramework/PlayerController.h"
#include "NGJPlayerController.generated.h"

class UNGJChatWidget;
class FWeakWidgetPath;
class FWidgetPath;
class SWidget;
struct FFocusEvent;

UCLASS()
class NEXONGAMEJAM_API ANGJPlayerController : public APlayerController
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// Player Controller Function
// ─────────────────────────────────────────────────────────────
public:
	/**
	 * 게임 시작 시 채팅 위젯을 생성하고 입력 모드를 설정하는 함수입니다.
	 */
	virtual void BeginPlay() override;

	/** 컨트롤러가 종료될 때 애플리케이션 활성화 이벤트를 정리합니다. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;


// ─────────────────────────────────────────────────────────────
// Input Focus Function
// ─────────────────────────────────────────────────────────────
private:
	/** UI 입력 모드와 마우스 커서 설정을 채팅 화면에 맞게 적용합니다. */
	void ApplyChatInputMode();

	/** Alt+Tab 등으로 애플리케이션 활성화 상태가 변경될 때 호출됩니다. */
	void HandleApplicationActivationChanged(bool bIsActive);

	/** 마우스 클릭으로 Slate 포커스가 PIE 게임 Viewport에 돌아올 때 호출됩니다. */
	void HandleSlateFocusChanging(
		const FFocusEvent& FocusEvent,
		const FWeakWidgetPath& OldFocusedWidgetPath,
		const TSharedPtr<SWidget>& OldFocusedWidget,
		const FWidgetPath& NewFocusedWidgetPath,
		const TSharedPtr<SWidget>& NewFocusedWidget
	);

	/** 기존 예약을 취소하고 채팅 포커스 복구를 다시 예약합니다. */
	void ScheduleChatFocusRestore();

	/** 애플리케이션 복귀 후 채팅 입력 포커스를 다시 설정합니다. */
	bool RestoreChatFocus(float DeltaTime);


// ─────────────────────────────────────────────────────────────
// Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/**
	 * 지정한 Widget Class로 위젯을 생성하고 Viewport에 추가합니다.
	 * TWidget은 반드시 UUserWidget을 상속해야 합니다.
	 * 생성에 실패하면 nullptr을 반환합니다.
	 */
	template <typename TWidget>
	TWidget* CreateWidgetInstance(TSubclassOf<TWidget> WidgetClass, int32 ZOrder = 0)
	{
		static_assert(TIsDerivedFrom<TWidget, UUserWidget>::IsDerived, "TWidget은 UUserWidget을 상속해야 합니다.");

		if (!ensureMsgf(WidgetClass, TEXT("생성할 Widget Class가 설정되지 않았습니다.")))
		{
			return nullptr;
		}

		TWidget* WidgetInstance = CreateWidget<TWidget>(this, WidgetClass);

		if (!ensure(WidgetInstance))
		{
			return nullptr;
		}

		WidgetInstance->AddToViewport(ZOrder);
		return WidgetInstance;
	}


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 게임 시작 시 생성할 채팅 위젯 클래스입니다. */
	UPROPERTY(EditDefaultsOnly, Category = "변수|UI")
	TSubclassOf<UNGJChatWidget> ChatWidgetClass;

	/** 생성되어 Viewport에 추가된 채팅 위젯 인스턴스입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UNGJChatWidget> ChatWidgetInstance;


// ─────────────────────────────────────────────────────────────
// Input Focus Option
// ─────────────────────────────────────────────────────────────
private:
	/** 애플리케이션 복귀 후 OS 포커스가 안정될 때까지 기다리는 시간입니다. */
	UPROPERTY(EditDefaultsOnly, Category = "변수|UI", meta = (ClampMin = "0.0"))
	float FocusRestoreDelay = 0.1f;


// ─────────────────────────────────────────────────────────────
// Input Focus State
// ─────────────────────────────────────────────────────────────
private:
	/** Slate 애플리케이션 활성화 상태 변경 이벤트 핸들입니다. */
	FDelegateHandle ApplicationActivationHandle;

	/** Slate 내부 포커스 변경 이벤트 핸들입니다. */
	FDelegateHandle SlateFocusChangingHandle;

	/** 애플리케이션 복귀 후 포커스를 지연 복구하는 티커 핸들입니다. */
	FTSTicker::FDelegateHandle FocusRestoreTickerHandle;
};
