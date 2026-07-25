#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "UI/Chat/NGJChatTypes.h"
#include "NGJChatBubbleWidget.generated.h"

class UHorizontalBox;
class UAudioComponent;
class UImage;
class UTextLayoutWidget;
class USizeBox;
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
	void ConfigureMessage(
		const FNGJChatMessage& InMessage,
		float InTypingInterval,
		const FString& InAnswerWord = FString()
	);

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

	/** TextBlock과 RichTextBlock에서 공통으로 사용할 글꼴 정보를 반환합니다. */
	FSlateFontInfo GetMessageFont() const;

	/** 현재 텍스트 위젯 종류에 맞춰 일반 텍스트 또는 강조 텍스트를 설정합니다. */
	void SetMessageText(const FString& PlainText, bool bApplyAnswerStyle);

	/** 현재 텍스트 위젯에 최소 너비를 설정합니다. */
	void SetMessageMinDesiredWidth(float MinDesiredWidth);

	/** Rich Text 마크업 문자를 화면에 그대로 표시할 수 있도록 이스케이프합니다. */
	FString EscapeRichText(const FString& Text) const;

	/** 공백과 문장부호를 무시하고 정답 전체가 일치하는 원본 구간을 찾습니다. */
	bool FindAnswerRange(
		const FString& SourceText,
		const FString& AnswerWord,
		int32& OutStartIndex,
		int32& OutLength
	) const;

	/** 정답 전체가 존재할 때에만 해당 원문 구간에 Answer 태그를 추가합니다. */
	FString BuildHighlightedRichText(const FString& SourceText) const;

	/** 전체 문장의 실제 글꼴 너비를 측정해 말풍선 너비와 줄바꿈 위치를 설정합니다. */
	void UpdateBubbleWidth();

	/** 최종 문장을 기준으로 타이핑 전에 말풍선 너비를 확정합니다. */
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
	float MaxBubbleWidth = 560.0f;

	/** 타이핑 중 현재까지 출력된 텍스트 너비에 맞춰 말풍선 가로 길이를 늘립니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선")
	bool bGrowBubbleDuringTyping = true;

	/** 아주 짧은 문장에 적용할 말풍선의 최소 너비입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선", meta = (ClampMin = "0.0"))
	float MinBubbleWidth = 80.0f;

	/** 배경 텍스처 원본 크기와 무관하게 적용할 말풍선의 최소 높이입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선", meta = (ClampMin = "0.0"))
	float MinBubbleHeight = 64.0f;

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
	FMargin BubbleTextPadding = FMargin(26.0f, 6.0f, 26.0f, 18.0f);

	/** 실제 폰트 폭과 측정값의 차이로 마지막 글자가 잘리지 않도록 남겨 두는 안전 여백입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선|디자인", meta = (ClampMin = "0.0"))
	float TextWidthSafetyMargin = 0.0f;

	/** 측정된 글자 폭과 Rich Text의 실제 렌더링 폭 차이를 보정하는 값입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선|디자인", meta = (ClampMin = "0.0"))
	float TextMeasurementPadding = 12.0f;

	/** 최종 문장 높이를 미리 확보할 때 추가하는 수직 안전 여백입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선|디자인", meta = (ClampMin = "0.0"))
	float BubbleVerticalSafetyMargin = 4.0f;

	/** 줄 수와 글꼴 높이로 말풍선 높이를 계산할 때 적용하는 행간 배율입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선|디자인", meta = (ClampMin = "1.0"))
	float BubbleLineHeightScale = 1.15f;

	

// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 실제 대화 문장을 출력하는 텍스트 위젯입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextLayoutWidget> MessageText;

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

	/** AI가 실제 정답을 말한 경우 빨간색으로 강조할 정답 전체 문자열입니다. */
	FString HighlightAnswerWord;

	/** 최종 문장에서 최초로 발견된 정답 구간의 시작 인덱스입니다. */
	int32 AnswerHighlightStartIndex = INDEX_NONE;

	/** 최초 정답 구간의 원본 문자열 길이입니다. */
	int32 AnswerHighlightLength = 0;

	/** 다음에 출력할 글자의 인덱스입니다. */
	int32 CurrentCharacterIndex = 0;

	/** 글자 하나가 출력되는 시간 간격입니다. */
	float TypingInterval = 0.04f;

	/** 타자 효과를 반복 실행하는 타이머입니다. */
	FTimerHandle TypingTimerHandle;

	/** 현재 타이핑 효과가 진행되는 동안 재생 중인 SFX 컴포넌트입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> TypingAudioComponent;
};
