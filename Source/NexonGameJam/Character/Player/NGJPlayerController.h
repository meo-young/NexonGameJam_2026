#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "NGJPlayerController.generated.h"

class UNGJChatWidget;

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
	
};
