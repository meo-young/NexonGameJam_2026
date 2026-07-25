#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "UI/Chat/NGJChatTypes.h"
#include "NGJChatBubbleWidget.generated.h"

class UHorizontalBox;
class UImage;
class USizeBox;
class UTextBlock;
class UTexture2D;

/** 타자 효과가 한 글자 진행될 때 호출되는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNGJChatBubbleTypingUpdated);

/** 말풍선의 타자 효과가 모두 끝났을 때 호출되는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNGJChatBubbleTypingFinished);

UCLASS()
class NEXONGAMEJAM_API UNGJChatBubbleWidget : public UNGJUserWidget
{
	GENERATED_BODY()

public:
	UNGJChatBubbleWidget(const FObjectInitializer& ObjectInitializer);

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 기존 텍스트 설정을 유지하면서 3분할 말풍선 배경을 구성합니다. */
	virtual void NativeOnInitialized() override;

	/** 위젯이 제거될 때 실행 중인 타이머를 정리합니다. */
	virtual void NativeDestruct() override;

	

// ─────────────────────────────────────────────────────────────
// Chat Bubble Function
// ─────────────────────────────────────────────────────────────
public:
	/**
	 * 말풍선에 출력할 대화 데이터를 설정합니다.
	 * 델리게이트를 연결한 뒤 StartTyping을 호출해야 합니다.
	 */
	void ConfigureMessage(const FNGJChatMessage& InMessage, float InTypingInterval);

	/** 설정된 대화를 타자 효과와 함께 출력합니다. */
	void StartTyping();

	/** 진행 중인 타자 효과를 중단합니다. */
	void StopTyping();


	
// ─────────────────────────────────────────────────────────────
// Chat Bubble Event
// ─────────────────────────────────────────────────────────────
public:
	/** 타자 효과가 한 글자 진행될 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "대화|말풍선")
	FNGJChatBubbleTypingUpdated OnTypingUpdated;

	/** 타자 효과가 모두 끝났을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "대화|말풍선")
	FNGJChatBubbleTypingFinished OnTypingFinished;

protected:
	/**
	 * 대화 데이터가 설정되었을 때 블루프린트에서 호출됩니다.
	 * 하나의 말풍선 클래스를 사용할 경우 화자에 따라 색상과 모양을 변경할 수 있습니다.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "대화|말풍선")
	void OnMessageConfigured(ENGJChatSpeaker Speaker);

private:
	/** 좌·중앙·우 텍스처를 이용해 가변 폭 말풍선 배경을 생성합니다. */
	void BuildBubbleBackground();

	/** 화자에 맞춰 말풍선 꼬리 방향과 텍스트 정렬을 적용합니다. */
	void ApplySpeakerStyle();

	/** 전체 문장의 실제 글꼴 너비를 측정해 말풍선 너비와 줄바꿈 위치를 설정합니다. */
	void UpdateBubbleWidth();

	/** 현재까지 타이핑된 텍스트 너비만큼 말풍선 중앙 조각을 늘립니다. */
	void UpdateBubbleWidthForVisibleText(const FString& VisibleText);

	/** 다음 글자를 출력합니다. */
	void TypeNextCharacter();

	/** 전체 문장을 즉시 출력하고 완료 이벤트를 호출합니다. */
	void FinishTyping();


	
// ─────────────────────────────────────────────────────────────
// Chat Bubble Option
// ─────────────────────────────────────────────────────────────
protected:
	/** 짧은 문장은 내용에 맞게 줄어들고, 긴 문장은 이 너비에서 자동으로 줄바꿈됩니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선", meta = (ClampMin = "1.0"))
	float MaxBubbleWidth = 520.0f;

	/** 아주 짧은 문장에 적용할 말풍선의 최소 너비입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선", meta = (ClampMin = "0.0"))
	float MinBubbleWidth = 80.0f;

	/**
	 * 말풍선 배경의 왼쪽과 오른쪽 여백을 합한 값입니다.
	 * UMG Border의 좌우 Padding 합계와 동일하게 설정합니다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선", meta = (ClampMin = "0.0"))
	float BubbleHorizontalPadding = 40.0f;

	/** 말풍선 배경의 왼쪽 고정 조각입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선|디자인")
	TSoftObjectPtr<UTexture2D> BubbleLeftTexture;

	/** 말풍선 폭에 맞춰 가로로 늘어나는 중앙 조각입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선|디자인")
	TSoftObjectPtr<UTexture2D> BubbleMiddleTexture;

	/** 말풍선 배경의 오른쪽 고정 조각입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선|디자인")
	TSoftObjectPtr<UTexture2D> BubbleRightTexture;

	/** 3분할 배경 위에 배치되는 텍스트 여백입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선|디자인")
	FMargin BubbleTextPadding = FMargin(26.0f, 10.0f, 26.0f, 18.0f);

	

// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 실제 대화 문장을 출력하는 텍스트 위젯입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;

	/** 말풍선의 최소·최대 너비를 제한하는 선택 위젯입니다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> BubbleSizeBox;

	/** 화자에 따라 좌우 반전되는 3분할 배경 컨테이너입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> BubbleBackground;

	/** 배경의 왼쪽 고정 조각입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UImage> BubbleLeftImage;

	/** 배경의 가변 폭 중앙 조각입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UImage> BubbleMiddleImage;

	/** 배경의 오른쪽 고정 조각입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UImage> BubbleRightImage;


	
// ─────────────────────────────────────────────────────────────
// Chat Bubble State
// ─────────────────────────────────────────────────────────────
private:
	/** 현재 말풍선의 정렬 방향을 결정하는 화자입니다. */
	ENGJChatSpeaker CurrentSpeaker = ENGJChatSpeaker::Player;

	/** 현재 출력 중인 전체 문장입니다. */
	FString FullMessage;

	/** 다음에 출력할 글자의 인덱스입니다. */
	int32 CurrentCharacterIndex = 0;

	/** 글자 하나가 출력되는 시간 간격입니다. */
	float TypingInterval = 0.04f;

	/** 타자 효과를 반복 실행하는 타이머입니다. */
	FTimerHandle TypingTimerHandle;
};
