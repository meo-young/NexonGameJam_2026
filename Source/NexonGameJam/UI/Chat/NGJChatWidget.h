#pragma once

#include "CoreMinimal.h"
#include "Types/SlateEnums.h"
#include "UI/NGJUserWidget.h"
#include "UI/Chat/NGJChatTypes.h"
#include "NGJChatWidget.generated.h"

class UTextBlock;
class UButton;
class UDataTable;
class UEditableText;
class UImage;
class UOpenAISubsystem;
class UScrollBox;
class UStageSubsystem;
class UTexture2D;
class UVerticalBox;
class UWidget;
class UNGJChatBubbleWidget;
class FReply;
class SEditableText;
struct FCharacterEvent;
struct FGeometry;
struct FNGJStageChatData;

/** 준비된 모든 대화가 화면에 출력되었을 때 호출되는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNGJChatSequenceFinished);

/** 정답 후속 대화와 완료 대기까지 끝났을 때 정답과 시도 횟수를 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FNGJCorrectAnswerFound,
	FString, AnswerWord,
	int32, AttemptCount
);

/** HP가 모두 소진된 뒤 결과 화면을 표시할 수 있도록 시도 횟수를 전달합니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FNGJChatHPDepleted,
	int32, AttemptCount
);

UCLASS()
class NEXONGAMEJAM_API UNGJChatWidget : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 위젯 초기화 시 입력 이벤트를 등록하고 입력창을 숨깁니다. */
	virtual void NativeOnInitialized() override;

	/** OpenAI 이벤트를 등록하고 시작 대화 배열을 재생합니다. */
	virtual void NativeConstruct() override;

	/** 위젯 제거 시 OpenAI 이벤트와 타이머를 정리합니다. */
	virtual void NativeDestruct() override;



// ─────────────────────────────────────────────────────────────
// Chat Function
// ─────────────────────────────────────────────────────────────
public:
	/** 채팅 입력창에 키보드 포커스를 설정합니다. */
	UFUNCTION(BlueprintCallable, Category = "대화")
	void FocusChatInput();

	/** 현재 채팅 입력창이 화면에 표시되어 입력 가능한 상태인지 반환합니다. */
	UFUNCTION(BlueprintPure, Category = "대화")
	bool IsChatInputActive() const;

	/**
	 * 전달받은 대화 배열을 처음부터 순서대로 재생합니다.
	 * 기존 말풍선과 대화 배열은 모두 초기화됩니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "대화")
	void StartConversation(const TArray<FNGJChatMessage>& Messages);

	/**
	 * StageSubsystem의 현재 스테이지 인덱스와 일치하는 DataTable 행을 찾아 재생합니다.
	 * 일치하는 행을 찾지 못하면 false를 반환합니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "대화|스테이지")
	bool StartCurrentStageConversation();

	/**
	 * 현재 대화 배열의 마지막에 새로운 대화를 추가합니다.
	 * 다른 말풍선이 출력 중이면 순서를 기다렸다가 자동으로 출력됩니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "대화")
	void QueueMessage(const FNGJChatMessage& Message);



// ─────────────────────────────────────────────────────────────
// Chat Event
// ─────────────────────────────────────────────────────────────
public:
	/** 현재 준비된 모든 말풍선의 출력이 끝났을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "대화")
	FNGJChatSequenceFinished OnConversationFinished;

	/** 정답 후속 대화와 완료 대기까지 모두 끝났을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "대화|스테이지")
	FNGJCorrectAnswerFound OnCorrectAnswerFound;

	/** 오답으로 HP가 0이 되고 결과 화면 대기 시간이 끝나면 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "채팅|HP")
	FNGJChatHPDepleted OnHPDepleted;

protected:
	/** Enter 입력으로 플레이어의 프롬프트를 전송합니다. */
	UFUNCTION()
	void HandleChatCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	/** 붙여넣기 등으로 들어온 영문을 입력창에서 제거합니다. */
	UFUNCTION()
	void HandleChatTextChanged(const FText& Text);

	/** 전송 버튼을 눌렀을 때 현재 입력된 프롬프트를 전송합니다. */
	UFUNCTION()
	void HandleSendButtonClicked();

	/** OpenAI 응답을 AI 대화로 배열에 추가합니다. */
	UFUNCTION()
	void HandleResponseReceived(FString ResponseText);

	/** OpenAI 요청 실패 시 입력창을 다시 활성화합니다. */
	UFUNCTION()
	void HandleRequestFailed(int32 StatusCode, FString ErrorMessage);

	/** 현재 말풍선의 텍스트가 갱신될 때 스크롤을 아래로 이동합니다. */
	UFUNCTION()
	void HandleBubbleTypingUpdated();

	/** 현재 말풍선의 타자 효과가 끝났을 때 다음 대화를 준비합니다. */
	UFUNCTION()
	void HandleBubbleTypingFinished();

	/** StageSubsystem의 현재 스테이지가 변경되면 해당 스테이지 대화를 재생합니다. */
	UFUNCTION()
	void HandleStageChanged(int32 PreviousStageIndex, int32 CurrentStageIndex);



// ─────────────────────────────────────────────────────────────
// Chat Internal Function
// ─────────────────────────────────────────────────────────────
private:
	/** 입력창에 작성된 문장을 검사한 뒤 전송합니다. */
	void SubmitCurrentPrompt();

	/** 입력한 프롬프트의 글자 수와 문자 구성이 채팅 규칙에 맞는지 검사합니다. */
	bool ValidatePrompt(const FString& Prompt);

	/** 키보드로 직접 입력한 영문을 EditableText에 추가되기 전에 차단합니다. */
	FReply HandleChatInputKeyChar(const FGeometry& Geometry, const FCharacterEvent& CharacterEvent);

	/** 잘못된 입력이 감지되었을 때 입력 영역의 좌우 흔들림을 시작합니다. */
	void PlayInvalidInputShake();

	/** 진행 시간에 맞춰 입력 영역의 좌우 위치를 갱신합니다. */
	void UpdateInvalidInputShake();

	/** 흔들림을 중단하고 입력 영역을 원래 위치로 복원합니다. */
	void StopInvalidInputShake();

	/** 오류 문구를 표시하고 입력 영역의 쉐이크와 Fade Out을 시작합니다. */
	void ShowChatInputError(const FText& ErrorMessage);

	/** 진행 시간에 맞춰 오류 문구의 투명도를 갱신합니다. */
	void UpdateChatErrorFade();

	/** 오류 문구 Fade Out을 중단하고 텍스트를 숨깁니다. */
	void HideChatInputError();

	/** 배열에서 다음 대화를 꺼내 알맞은 말풍선을 생성합니다. */
	void DisplayNextMessage();

	/** 플레이어 또는 AI 화자에 맞는 말풍선 클래스를 반환합니다. */
	TSubclassOf<UNGJChatBubbleWidget> GetBubbleClass(ENGJChatSpeaker Speaker) const;

	/** DataTable에서 지정한 스테이지 인덱스와 일치하는 행을 반환합니다. */
	const FNGJStageChatData* FindStageDataByIndex(int32 StageIndex) const;

	/** 지정한 스테이지 인덱스와 일치하는 DataTable 대화를 재생합니다. */
	bool StartStageConversationByIndex(int32 StageIndex);

	/** 플레이어 프롬프트 아래에 AI 응답 대기 말풍선을 생성합니다. */
	void ShowAIWaitingBubble();

	/** 플레이어 말풍선 완료 뒤 BubbleDisplayDelay만큼 AI 대기 말풍선 생성을 지연합니다. */
	void ScheduleAIWaitingBubble();

	/** AI 대기 말풍선 지연 시간이 끝나면 '. . .' 말풍선을 생성합니다. */
	void HandleAIWaitingBubbleDelayFinished();

	/** 대기 중인 AI 말풍선에 실제 응답을 저장하고 재생을 준비합니다. */
	void ResolveAIWaitingBubble(const FText& ResponseText);

	/** '. . .' 타자 효과가 끝난 뒤 실제 응답 출력까지의 최소 대기 시간을 시작합니다. */
	void StartAIResponseDelay();

	/** 최소 대기 시간이 끝나면 준비된 AI 응답의 출력을 시도합니다. */
	void HandleAIResponseDelayFinished();

	/** 대기 말풍선과 최소 대기 시간이 준비되면 저장된 AI 응답의 타자 효과를 시작합니다. */
	bool StartPendingAIResponseTyping();

	/** 정답 AI 응답 뒤에 현재 스테이지의 정답 후속 대화를 재생합니다. */
	void StartCorrectAnswerConversation();

	/** 지정한 이미지를 StageBackground에 적용합니다. */
	bool ApplyStageBackgroundImage(
		const TSoftObjectPtr<UTexture2D>& BackgroundImage,
		bool bClearWhenNull = false
	);

	/** 현재 스테이지의 성공 배경을 표시합니다. */
	void ShowSuccessBackground();

	/** 현재 스테이지의 실패 배경을 표시하고 기본 배경 복구를 예약합니다. */
	void ShowFailureBackground();

	/** 현재 스테이지의 기본 배경으로 돌아갑니다. */
	void RestoreDefaultBackground();

	/** 정답 후속 대화가 모두 끝난 뒤 결과 화면 전환을 예약합니다. */
	void ScheduleCorrectAnswerCompletion();

	/** 입력 프롬프트의 표시 여부와 포커스를 갱신합니다. */
	void UpdatePromptAvailability();

	/** 마지막 말풍선이 끝난 뒤 설정된 시간만큼 기다렸다가 입력창을 활성화합니다. */
	void SchedulePromptActivation();

	/** 입력창 활성화 지연 시간이 끝났을 때 입력 가능 상태를 갱신합니다. */
	void ActivatePromptAfterDelay();

	/** 입력 프롬프트를 표시하거나 숨깁니다. */
	void SetPromptInputActive(bool bActive);

	/** AI 응답이 현재 스테이지의 정답 단어와 일치하는지 검사합니다. */
	bool IsCorrectAIResponse(const FString& ResponseText) const;

	/** 정답 AI 말풍선 표시 시간이 끝난 뒤 게임 종료 이벤트를 호출합니다. */
	void CompleteGameWithCorrectAnswer();

	/** 현재 HP를 HPCountText에 CurrentHP/MaxHP 형식으로 표시합니다. */
	void UpdateHPText();

	/** 오답 AI 응답 하나를 처리하고 HP가 소진되었는지 반환합니다. */
	bool ConsumeHPForIncorrectAIResponse();

	/** HP가 0이 된 뒤 결과 화면 이벤트를 호출할 타이머를 시작합니다. */
	void ScheduleHPDepletionCompletion();

	/** HP 소진 결과 화면 이벤트를 호출합니다. */
	void CompleteGameWithHPDepleted();



// ─────────────────────────────────────────────────────────────
// Chat Option
// ─────────────────────────────────────────────────────────────
protected:
	/** 스테이지별 시작 대화가 등록된 DataTable입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "대화|스테이지")
	TObjectPtr<UDataTable> StageChatDataTable;

	/** 게임 시작 시 순서대로 출력할 대화 배열입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|시작 데이터")
	TArray<FNGJChatMessage> InitialMessages;

	/** 플레이어 대화를 표시할 말풍선 위젯 클래스입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선")
	TSubclassOf<UNGJChatBubbleWidget> PlayerBubbleClass;

	/** AI 대화를 표시할 말풍선 위젯 클래스입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "대화|말풍선")
	TSubclassOf<UNGJChatBubbleWidget> AIBubbleClass;

	/** 글자 하나가 출력되는 시간 간격입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|연출", meta = (ClampMin = "0.0"))
	float TypingInterval = 0.04f;

	/** 한 말풍선이 끝난 뒤 다음 말풍선이 나타날 때까지의 대기 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|연출", meta = (ClampMin = "0.0"))
	float BubbleDisplayDelay = 0.5f;

	/** 정답 후속 대화가 모두 끝난 뒤 닉네임 입력 화면으로 전환하기까지의 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|연출", meta = (ClampMin = "0.0"))
	float PostAnswerCompletionDelay = 1.0f;

	/** 각 말풍선 아래에 적용할 간격입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|연출", meta = (ClampMin = "0.0"))
	float BubbleSpacing = 50.0f;

	/** OpenAI 응답을 기다리는 동안 AI 말풍선에 표시할 문장입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|연출")
	FText AIWaitingText = FText::FromString(TEXT(". . ."));

	/** '. . .' 타자 효과가 끝난 뒤 실제 AI 응답을 출력하기 전까지의 최소 대기 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|연출", meta = (ClampMin = "0.0"))
	float AIResponseDelay = 1.0f;

	/** 오답 배경을 표시한 뒤 기본 배경으로 돌아오기까지의 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|배경", meta = (ClampMin = "0.0"))
	float FailureBackgroundDisplayDuration = 1.0f;

	/** 스테이지 시작 시 플레이어가 보유하는 최대 HP입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "채팅|HP", meta = (ClampMin = "1"))
	int32 MaxHP = 10;

	/** HP가 0이 된 뒤 RankStatusWidget을 표시하기 전 대기 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "채팅|HP", meta = (ClampMin = "0.0"))
	float HPDepletionResultDelay = 1.0f;

	/** OpenAI 요청이 실패했을 때 AI 말풍선에 표시할 문장입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|연출")
	FText AIRequestFailedText = FText::FromString(TEXT("응답을 불러오지 못했습니다."));

	/** 플레이어가 한 번에 입력할 수 있는 최대 글자 수입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|입력", meta = (ClampMin = "1"))
	int32 MaxChatInputLength = 30;

	/** 잘못된 입력이 감지되었을 때 입력 영역이 흔들리는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|입력", meta = (ClampMin = "0.0"))
	float InvalidInputShakeDuration = 0.25f;

	/** 잘못된 입력이 감지되었을 때 입력 영역이 좌우로 이동하는 최대 거리입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|입력", meta = (ClampMin = "0.0"))
	float InvalidInputShakeDistance = 10.0f;

	/** 입력 영역의 흔들림 위치를 갱신하는 시간 간격입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|입력", meta = (ClampMin = "0.01"))
	float InvalidInputShakeInterval = 0.025f;

	/** 오류 문구가 완전한 불투명도로 유지되는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|입력", meta = (ClampMin = "0.0"))
	float ChatErrorDisplayDuration = 0.75f;

	/** 오류 문구가 점차 투명해지는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|입력", meta = (ClampMin = "0.0"))
	float ChatErrorFadeDuration = 0.5f;

	/** 오류 문구의 투명도를 갱신하는 시간 간격입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|입력", meta = (ClampMin = "0.01"))
	float ChatErrorFadeInterval = 0.025f;



// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 현재 스테이지의 배경 이미지를 표시하는 위젯입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> StageBackground;

	/** 생성된 말풍선을 세로 방향으로 쌓는 패널입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> ConversationList;

	/** 대화가 추가될 때 마지막 말풍선으로 이동하는 스크롤 영역입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> ConversationScrollBox;

	/** 플레이어가 채팅을 입력하는 텍스트 위젯입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableText> ChatInputBox;

	/** 플레이어가 채팅을 입력했을 때 발생하는 에러를 출력하는 텍스트 위젯입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ChatErrorText;

	/** 남은 HP를 CurrentHP/MaxHP 형식으로 표시하는 텍스트입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HPCountText;

	/** 입력창과 전송 버튼을 함께 숨기기 위한 부모 위젯입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ChatInputContainer;

	/** 마우스 또는 터치로 프롬프트를 전송하는 선택 버튼입니다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SendButton;

	/** 채팅 요청과 응답 이벤트를 처리하는 OpenAI 서브시스템입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UOpenAISubsystem> OpenAISubsystem;

	/** 현재 스테이지 인덱스와 변경 이벤트를 관리하는 StageSubsystem입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UStageSubsystem> StageSubsystem;



// ─────────────────────────────────────────────────────────────
// Chat State
// ─────────────────────────────────────────────────────────────
protected:
	/** 화면에 출력했거나 앞으로 출력할 모든 대화를 순서대로 보관합니다. */
	UPROPERTY(BlueprintReadOnly, Category = "대화|상태")
	TArray<FNGJChatMessage> ConversationMessages;

	/** 현재 재생 중인 DataTable 스테이지 인덱스입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "대화|상태")
	int32 CurrentStageIndex = INDEX_NONE;

	/** 현재 스테이지에서 AI가 말해야 하는 정답 단어입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "대화|상태")
	FString CurrentAnswerWord;

	/** 현재 스테이지에서 플레이어가 AI에게 요청한 채팅 횟수입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "대화|상태")
	int32 PlayerAttemptCount = 0;

	/** 현재 남아 있는 HP입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "채팅|HP")
	int32 CurrentHP = 10;

	/** 현재 스테이지에서 정답 AI 응답 뒤에 출력할 후속 대화입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "대화|상태")
	TArray<FNGJChatMessage> CurrentCorrectAnswerMessages;

	/** 현재 스테이지의 기본 배경 이미지입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "대화|배경")
	TSoftObjectPtr<UTexture2D> CurrentDefaultBackgroundImage;

	/** 현재 스테이지의 성공 배경 이미지입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "대화|배경")
	TSoftObjectPtr<UTexture2D> CurrentSuccessBackgroundImage;

	/** 현재 스테이지의 실패 배경 이미지입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "대화|배경")
	TSoftObjectPtr<UTexture2D> CurrentFailureBackgroundImage;

private:
	/** 다음에 화면에 출력할 대화의 배열 인덱스입니다. */
	/** 영문 제거를 위해 텍스트를 갱신하는 동안 OnTextChanged가 재진입하는 것을 방지합니다. */
	bool bUpdatingChatInputText = false;

	/** 영문 키 입력을 삽입 전에 차단하기 위한 Slate 입력 위젯입니다. */
	TSharedPtr<SEditableText> SlateChatInput;

	/** 쉐이크를 시작하기 전 입력 영역의 Render Translation입니다. */
	FVector2D InputContainerBaseTranslation = FVector2D::ZeroVector;

	/** 현재 입력 영역 쉐이크의 누적 진행 시간입니다. */
	float InvalidInputShakeElapsed = 0.0f;

	/** 입력 영역 쉐이크가 진행 중인지 나타냅니다. */
	bool bInvalidInputShakeActive = false;

	/** 현재 오류 문구 Fade Out의 누적 진행 시간입니다. */
	float ChatErrorFadeElapsed = 0.0f;

	int32 NextMessageIndex = 0;

	/** 현재 타자 효과를 재생 중인 말풍선입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UNGJChatBubbleWidget> ActiveBubble;

	/** '. . .'을 표시하고 실제 OpenAI 응답을 기다리는 AI 말풍선입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UNGJChatBubbleWidget> WaitingAIBubble;

	/** ConversationMessages 배열에서 대기 중인 AI 메시지의 인덱스입니다. */
	int32 WaitingAIMessageIndex = INDEX_NONE;

	/** 플레이어 말풍선 출력 중 먼저 도착한 AI 응답을 임시 보관합니다. */
	FText PendingAIResponseText;

	/** 플레이어 말풍선의 타자 효과가 끝난 뒤 대기 말풍선을 생성해야 하는 상태입니다. */
	bool bAIWaitingBubblePending = false;

	/** 현재 AI 대기 문구의 타자 효과를 재생 중인지 나타냅니다. */
	bool bTypingAIWaitingText = false;

	/** 현재 실제 AI 응답의 타자 효과를 재생 중인지 나타냅니다. */
	bool bTypingAIResponse = false;

	/** 대기 문구 출력 후 실제 AI 응답까지의 최소 대기 시간이 지났는지 나타냅니다. */
	bool bAIResponseDelayElapsed = false;

	/** OpenAI 응답을 기다리는 중인지 나타냅니다. */
	bool bWaitingForAIResponse = false;

	/** 수신한 AI 응답이 정답이며 타자 효과 종료를 기다리는 상태입니다. */
	bool bCorrectAnswerPending = false;

	/** 현재 출력 중인 AI 응답이 정상 수신되어 오답 HP 판정 대상인지 나타냅니다. */
	bool bPendingAIResponseConsumesHP = false;

	/** 정답 처리가 끝나 더 이상 채팅 입력을 받지 않는 상태입니다. */
	bool bGameFinished = false;

	/** 현재 정답 후속 대화를 순서대로 출력 중인지 나타냅니다. */
	bool bPlayingCorrectAnswerMessages = false;

	/** 다음 정답 후속 말풍선 생성과 동시에 성공 배경을 적용해야 하는 상태입니다. */
	bool bApplySuccessBackgroundOnNextMessage = false;

	/** 다음 말풍선을 지연 생성하기 위한 타이머입니다. */
	FTimerHandle NextMessageTimerHandle;

	/** 마지막 말풍선이 끝난 뒤 입력창 표시를 지연하기 위한 타이머입니다. */
	FTimerHandle PromptActivationTimerHandle;

	/** 잘못된 입력에 대한 입력 영역 쉐이크를 반복 갱신하는 타이머입니다. */
	FTimerHandle InvalidInputShakeTimerHandle;

	/** 오류 문구가 표시된 뒤 투명도를 반복 갱신하는 타이머입니다. */
	FTimerHandle ChatErrorFadeTimerHandle;

	/** 정답 후속 대화가 끝난 뒤 닉네임 입력 화면 전환을 지연하는 타이머입니다. */
	FTimerHandle CorrectAnswerTimerHandle;

	/** '. . .' 출력 후 실제 AI 응답을 잠시 지연하기 위한 타이머입니다. */
	FTimerHandle AIResponseDelayTimerHandle;

	/** 플레이어 말풍선 완료 후 '. . .' 생성을 지연하기 위한 타이머입니다. */
	FTimerHandle AIWaitingBubbleTimerHandle;

	/** HP가 0이 된 뒤 결과 화면 이벤트를 지연 호출하는 타이머입니다. */
	FTimerHandle HPDepletionTimerHandle;

	/** 실패 배경을 기본 배경으로 복구하는 타이머입니다. */
	FTimerHandle FailureBackgroundTimerHandle;
};
