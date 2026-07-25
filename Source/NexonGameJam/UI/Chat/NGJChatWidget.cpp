#include "NGJChatWidget.h"

#include "Components/Button.h"
#include "Components/EditableText.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Data/Chat/NGJStageChatData.h"
#include "Engine/DataTable.h"
#include "Input/Reply.h"
#include "Subsystem/OpenAISubsystem.h"
#include "Subsystem/StageSubsystem.h"
#include "TimerManager.h"
#include "UI/Chat/NGJChatBubbleWidget.h"
#include "Widgets/Input/SEditableText.h"

namespace
{
	enum class EHangulJamoType : uint8
	{
		None,
		Consonant,
		Vowel,
		Other
	};

	bool IsEnglishLetter(const TCHAR Character)
	{
		return (Character >= TEXT('A') && Character <= TEXT('Z'))
			|| (Character >= TEXT('a') && Character <= TEXT('z'));
	}

	EHangulJamoType GetHangulJamoType(const TCHAR Character)
	{
		const uint32 CodePoint = static_cast<uint32>(Character);

		if ((CodePoint >= 0x1100 && CodePoint <= 0x115F)
			|| (CodePoint >= 0x11A8 && CodePoint <= 0x11FF)
			|| (CodePoint >= 0x3131 && CodePoint <= 0x314E)
			|| (CodePoint >= 0x3165 && CodePoint <= 0x3186)
			|| (CodePoint >= 0xA960 && CodePoint <= 0xA97F)
			|| (CodePoint >= 0xD7CB && CodePoint <= 0xD7FB))
		{
			return EHangulJamoType::Consonant;
		}

		if ((CodePoint >= 0x1160 && CodePoint <= 0x11A7)
			|| (CodePoint >= 0x314F && CodePoint <= 0x3163)
			|| (CodePoint >= 0x3187 && CodePoint <= 0x318E)
			|| (CodePoint >= 0xD7B0 && CodePoint <= 0xD7C6))
		{
			return EHangulJamoType::Vowel;
		}

		if ((CodePoint >= 0x1100 && CodePoint <= 0x11FF)
			|| (CodePoint >= 0x3130 && CodePoint <= 0x318F)
			|| (CodePoint >= 0xA960 && CodePoint <= 0xA97F)
			|| (CodePoint >= 0xD7B0 && CodePoint <= 0xD7FF))
		{
			return EHangulJamoType::Other;
		}

		return EHangulJamoType::None;
	}

	bool IsInputHangulJamo(const TCHAR Character)
	{
		return GetHangulJamoType(Character) != EHangulJamoType::None;
	}

	bool IsHangulSyllable(const TCHAR Character)
	{
		const uint32 CodePoint = static_cast<uint32>(Character);
		return CodePoint >= 0xAC00 && CodePoint <= 0xD7A3;
	}

	bool IsDisallowedSpecialCharacter(const TCHAR Character)
	{
		if (Character == TEXT('?') || Character == TEXT('!'))
		{
			return false;
		}

		if (FChar::IsWhitespace(Character)
			|| FChar::IsAlnum(Character)
			|| IsInputHangulJamo(Character)
			|| IsHangulSyllable(Character))
		{
			return false;
		}

		const uint32 CodePoint = static_cast<uint32>(Character);
		const bool bIsUnicodeSurrogate = CodePoint >= 0xD800 && CodePoint <= 0xDFFF;
		return FChar::IsPrint(Character) || bIsUnicodeSurrogate;
	}

	bool IsAnswerDecorationCharacter(const TCHAR Character)
	{
		return FChar::IsWhitespace(Character)
			|| Character == TEXT('.')
			|| Character == TEXT(',')
			|| Character == TEXT('?')
			|| Character == TEXT('!')
			|| Character == TEXT(':')
			|| Character == TEXT(';')
			|| Character == TEXT('"')
			|| Character == TEXT('\'')
			|| Character == TEXT('*')
			|| Character == TEXT('#')
			|| Character == TEXT('~')
			|| Character == TEXT('(')
			|| Character == TEXT(')')
			|| Character == TEXT('[')
			|| Character == TEXT(']')
			|| Character == TEXT('{')
			|| Character == TEXT('}')
			|| Character == TEXT('<')
			|| Character == TEXT('>');
	}

	FString NormalizeAnswerText(const FString& Text)
	{
		FString NormalizedText = Text.TrimStartAndEnd();

		while (!NormalizedText.IsEmpty()
			&& IsAnswerDecorationCharacter(NormalizedText[0]))
		{
			NormalizedText.RemoveAt(0);
		}

		while (!NormalizedText.IsEmpty()
			&& IsAnswerDecorationCharacter(NormalizedText[NormalizedText.Len() - 1]))
		{
			NormalizedText.LeftChopInline(1);
		}

		return NormalizedText.TrimStartAndEnd();
	}

}

void UNGJChatWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(
		ChatInputBox
		&& ChatErrorText
		&& HPCountText
		&& ChatInputContainer
		&& ConversationList
		&& ConversationScrollBox
	))
	{
		return;
	}

	SetCursor(EMouseCursor::Default);
	ChatInputBox->SetCursor(EMouseCursor::Default);
	ChatInputBox->SetClearKeyboardFocusOnCommit(false);
	ChatInputBox->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandleChatCommitted);
	ChatInputBox->OnTextChanged.AddUniqueDynamic(this, &ThisClass::HandleChatTextChanged);

	SlateChatInput = StaticCastSharedRef<SEditableText>(ChatInputBox->TakeWidget());
	SlateChatInput->SetOnKeyCharHandler(
		FOnKeyChar::CreateUObject(this, &ThisClass::HandleChatInputKeyChar)
	);

	if (SendButton)
	{
		SendButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSendButtonClicked);
	}

	ChatErrorText->SetText(FText::GetEmpty());
	ChatErrorText->SetRenderOpacity(0.0f);
	ChatErrorText->SetVisibility(ESlateVisibility::Hidden);
	CurrentHP = FMath::Max(1, MaxHP);
	UpdateHPText();

	SetPromptInputActive(false);
}

void UNGJChatWidget::NativeConstruct()
{
	Super::NativeConstruct();

	OpenAISubsystem = &UOpenAISubsystem::Get(this);
	OpenAISubsystem->OnResponseReceived.AddUniqueDynamic(this, &ThisClass::HandleResponseReceived);
	OpenAISubsystem->OnRequestFailed.AddUniqueDynamic(this, &ThisClass::HandleRequestFailed);

	StageSubsystem = &UStageSubsystem::Get(this);
	StageSubsystem->OnStageChanged.AddUniqueDynamic(this, &ThisClass::HandleStageChanged);

	if (!StartCurrentStageConversation())
	{
		StartConversation(InitialMessages);
	}
}

void UNGJChatWidget::NativeDestruct()
{
	StopInvalidInputShake();
	HideChatInputError();

	if (ChatInputBox)
	{
		ChatInputBox->OnTextChanged.RemoveDynamic(this, &ThisClass::HandleChatTextChanged);
	}

	if (SlateChatInput)
	{
		SlateChatInput->SetOnKeyCharHandler(FOnKeyChar());
		SlateChatInput.Reset();
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NextMessageTimerHandle);
		World->GetTimerManager().ClearTimer(PromptActivationTimerHandle);
		World->GetTimerManager().ClearTimer(CorrectAnswerTimerHandle);
		World->GetTimerManager().ClearTimer(AIResponseDelayTimerHandle);
		World->GetTimerManager().ClearTimer(AIWaitingBubbleTimerHandle);
		World->GetTimerManager().ClearTimer(HPDepletionTimerHandle);
		World->GetTimerManager().ClearTimer(FailureBackgroundTimerHandle);
	}

	if (ActiveBubble)
	{
		ActiveBubble->StopTyping();
		ActiveBubble = nullptr;
	}

	WaitingAIBubble = nullptr;
	WaitingAIMessageIndex = INDEX_NONE;
	PendingAIResponseText = FText::GetEmpty();

	if (OpenAISubsystem)
	{
		OpenAISubsystem->OnResponseReceived.RemoveDynamic(this, &ThisClass::HandleResponseReceived);
		OpenAISubsystem->OnRequestFailed.RemoveDynamic(this, &ThisClass::HandleRequestFailed);
		OpenAISubsystem = nullptr;
	}

	if (StageSubsystem)
	{
		StageSubsystem->OnStageChanged.RemoveDynamic(this, &ThisClass::HandleStageChanged);
		StageSubsystem = nullptr;
	}

	Super::NativeDestruct();
}

void UNGJChatWidget::FocusChatInput()
{
	if (!IsChatInputActive())
	{
		return;
	}

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		ChatInputBox->SetUserFocus(PlayerController);
	}

	ChatInputBox->SetKeyboardFocus();
}

bool UNGJChatWidget::IsChatInputActive() const
{
	return ChatInputBox
		&& ChatInputContainer
		&& ChatInputContainer->GetVisibility() == ESlateVisibility::Visible
		&& ChatInputContainer->GetIsEnabled()
		&& ChatInputBox->GetIsEnabled();
}

void UNGJChatWidget::StartConversation(const TArray<FNGJChatMessage>& Messages)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NextMessageTimerHandle);
		World->GetTimerManager().ClearTimer(PromptActivationTimerHandle);
		World->GetTimerManager().ClearTimer(CorrectAnswerTimerHandle);
		World->GetTimerManager().ClearTimer(AIResponseDelayTimerHandle);
		World->GetTimerManager().ClearTimer(AIWaitingBubbleTimerHandle);
		World->GetTimerManager().ClearTimer(HPDepletionTimerHandle);
		World->GetTimerManager().ClearTimer(FailureBackgroundTimerHandle);
	}

	if (ActiveBubble)
	{
		ActiveBubble->StopTyping();
		ActiveBubble->OnTypingUpdated.RemoveDynamic(this, &ThisClass::HandleBubbleTypingUpdated);
		ActiveBubble->OnTypingFinished.RemoveDynamic(this, &ThisClass::HandleBubbleTypingFinished);
		ActiveBubble = nullptr;
	}

	if (ConversationList)
	{
		ConversationList->ClearChildren();
	}

	ConversationMessages = Messages;
	NextMessageIndex = 0;
	bWaitingForAIResponse = false;
	bCorrectAnswerPending = false;
	bGameFinished = false;
	CurrentStageIndex = INDEX_NONE;
	CurrentAnswerWord.Empty();
	PlayerAttemptCount = 0;
	CurrentHP = FMath::Max(1, MaxHP);
	CurrentCorrectAnswerMessages.Reset();
	CurrentDefaultBackgroundImage.Reset();
	CurrentSuccessBackgroundImage.Reset();
	CurrentFailureBackgroundImage.Reset();
	WaitingAIBubble = nullptr;
	WaitingAIMessageIndex = INDEX_NONE;
	PendingAIResponseText = FText::GetEmpty();
	bAIWaitingBubblePending = false;
	bTypingAIWaitingText = false;
	bTypingAIResponse = false;
	bAIResponseDelayElapsed = false;
	bPendingAIResponseConsumesHP = false;
	bPlayingCorrectAnswerMessages = false;
	bApplySuccessBackgroundOnNextMessage = false;
	UpdateHPText();
	SetPromptInputActive(false);
	DisplayNextMessage();
}

bool UNGJChatWidget::StartCurrentStageConversation()
{
	if (!StageSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("StageSubsystem을 찾지 못했습니다."));
		return false;
	}

	return StartStageConversationByIndex(StageSubsystem->GetCurrentStageIndex());
}

const FNGJStageChatData* UNGJChatWidget::FindStageDataByIndex(const int32 StageIndex) const
{
	if (!StageChatDataTable)
	{
		return nullptr;
	}

	TArray<FNGJStageChatData*> StageRows;
	StageChatDataTable->GetAllRows<FNGJStageChatData>(TEXT("FindStageDataByIndex"), StageRows);

	for (const FNGJStageChatData* StageData : StageRows)
	{
		if (StageData && StageData->StageIndex == StageIndex)
		{
			return StageData;
		}
	}

	return nullptr;
}

bool UNGJChatWidget::StartStageConversationByIndex(const int32 StageIndex)
{
	if (!StageChatDataTable)
	{
		UE_LOG(LogTemp, Error, TEXT("StageChatDataTable이 설정되지 않았습니다."));
		return false;
	}

	const FNGJStageChatData* StageData = FindStageDataByIndex(StageIndex);
	if (!StageData)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("StageChatDataTable에서 StageIndex %d에 해당하는 행을 찾지 못했습니다."),
			StageIndex
		);
		return false;
	}

	StartConversation(StageData->Messages);
	CurrentStageIndex = StageIndex;
	CurrentAnswerWord = StageData->AnswerWord.TrimStartAndEnd();
	CurrentCorrectAnswerMessages = StageData->CorrectAnswerMessages;
	CurrentDefaultBackgroundImage = StageData->BackgroundImage;
	CurrentSuccessBackgroundImage = StageData->SuccessBackgroundImage;
	CurrentFailureBackgroundImage = StageData->FailureBackgroundImage;

	if (!ApplyStageBackgroundImage(CurrentDefaultBackgroundImage, true))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("StageIndex %d의 BackgroundImage가 비어 있습니다."),
			StageIndex
		);
	}

	if (CurrentAnswerWord.IsEmpty())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("StageIndex %d의 AnswerWord가 비어 있어 정답 판정을 수행하지 않습니다."),
			StageIndex
		);
	}

	return true;
}

void UNGJChatWidget::ShowAIWaitingBubble()
{
	if (WaitingAIBubble || !ConversationList)
	{
		return;
	}

	if (!ensureMsgf(AIBubbleClass, TEXT("AI Chat Bubble Class가 설정되지 않았습니다.")))
	{
		return;
	}

	UNGJChatBubbleWidget* Bubble = CreateWidget<UNGJChatBubbleWidget>(GetOwningPlayer(), AIBubbleClass);
	if (!ensure(Bubble))
	{
		return;
	}

	FNGJChatMessage WaitingMessage;
	WaitingMessage.Speaker = ENGJChatSpeaker::AI;
	WaitingMessage.Text = AIWaitingText;

	WaitingAIMessageIndex = ConversationMessages.Add(WaitingMessage);
	NextMessageIndex = WaitingAIMessageIndex + 1;
	WaitingAIBubble = Bubble;
	ActiveBubble = Bubble;
	bTypingAIWaitingText = true;

	UVerticalBoxSlot* BubbleSlot = ConversationList->AddChildToVerticalBox(Bubble);
	BubbleSlot->SetHorizontalAlignment(HAlign_Right);
	BubbleSlot->SetVerticalAlignment(VAlign_Top);
	BubbleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, BubbleSpacing));

	Bubble->ConfigureMessage(WaitingMessage, TypingInterval);
	Bubble->OnTypingUpdated.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingUpdated);
	Bubble->OnTypingFinished.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingFinished);
	Bubble->StartTyping();

	if (ConversationScrollBox)
	{
		ConversationScrollBox->ScrollToEnd();
	}
}

void UNGJChatWidget::ScheduleAIWaitingBubble()
{
	if (!bAIWaitingBubblePending)
	{
		return;
	}

	if (BubbleDisplayDelay <= 0.0f || !GetWorld())
	{
		HandleAIWaitingBubbleDelayFinished();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		AIWaitingBubbleTimerHandle,
		this,
		&ThisClass::HandleAIWaitingBubbleDelayFinished,
		BubbleDisplayDelay,
		false
	);
}

void UNGJChatWidget::HandleAIWaitingBubbleDelayFinished()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AIWaitingBubbleTimerHandle);
	}

	if (!bAIWaitingBubblePending || ActiveBubble || WaitingAIBubble)
	{
		return;
	}

	bAIWaitingBubblePending = false;
	ShowAIWaitingBubble();
}

void UNGJChatWidget::ResolveAIWaitingBubble(const FText& ResponseText)
{
	if (ResponseText.IsEmpty())
	{
		return;
	}

	PendingAIResponseText = ResponseText;
	StartPendingAIResponseTyping();
}

void UNGJChatWidget::StartAIResponseDelay()
{
	bAIResponseDelayElapsed = false;

	if (AIResponseDelay <= 0.0f || !GetWorld())
	{
		HandleAIResponseDelayFinished();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		AIResponseDelayTimerHandle,
		this,
		&ThisClass::HandleAIResponseDelayFinished,
		AIResponseDelay,
		false
	);
}

void UNGJChatWidget::HandleAIResponseDelayFinished()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AIResponseDelayTimerHandle);
	}

	bAIResponseDelayElapsed = true;
	StartPendingAIResponseTyping();
}

bool UNGJChatWidget::StartPendingAIResponseTyping()
{
	if (ActiveBubble
		|| !WaitingAIBubble
		|| !bAIResponseDelayElapsed
		|| PendingAIResponseText.IsEmpty())
	{
		return false;
	}

	FNGJChatMessage ResponseMessage;
	ResponseMessage.Speaker = ENGJChatSpeaker::AI;
	ResponseMessage.Text = PendingAIResponseText;
	PendingAIResponseText = FText::GetEmpty();

	if (ConversationMessages.IsValidIndex(WaitingAIMessageIndex))
	{
		ConversationMessages[WaitingAIMessageIndex] = ResponseMessage;
	}

	ActiveBubble = WaitingAIBubble;
	bTypingAIResponse = true;
	ActiveBubble->ConfigureMessage(ResponseMessage, TypingInterval);
	ActiveBubble->OnTypingUpdated.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingUpdated);
	ActiveBubble->OnTypingFinished.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingFinished);
	ActiveBubble->StartTyping();
	return true;
}

void UNGJChatWidget::StartCorrectAnswerConversation()
{
	SetPromptInputActive(false);
	bPlayingCorrectAnswerMessages = true;

	int32 AddedMessageCount = 0;
	for (const FNGJChatMessage& Message : CurrentCorrectAnswerMessages)
	{
		if (!Message.Text.IsEmpty())
		{
			ConversationMessages.Add(Message);
			++AddedMessageCount;
		}
	}

	bApplySuccessBackgroundOnNextMessage = AddedMessageCount > 0;

	if (AddedMessageCount == 0)
	{
		ShowSuccessBackground();
		bPlayingCorrectAnswerMessages = false;
		OnConversationFinished.Broadcast();
		ScheduleCorrectAnswerCompletion();
		return;
	}

	if (BubbleDisplayDelay <= 0.0f)
	{
		DisplayNextMessage();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		NextMessageTimerHandle,
		this,
		&ThisClass::DisplayNextMessage,
		BubbleDisplayDelay,
		false
	);
}

bool UNGJChatWidget::ApplyStageBackgroundImage(
	const TSoftObjectPtr<UTexture2D>& BackgroundImage,
	const bool bClearWhenNull
)
{
	if (!StageBackground)
	{
		UE_LOG(LogTemp, Error, TEXT("StageBackground 위젯이 바인딩되지 않았습니다."));
		return false;
	}

	if (BackgroundImage.IsNull())
	{
		if (bClearWhenNull)
		{
			StageBackground->SetBrushFromTexture(nullptr, false);
		}
		return false;
	}

	StageBackground->SetBrushFromSoftTexture(BackgroundImage, false);
	return true;
}

void UNGJChatWidget::ShowSuccessBackground()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FailureBackgroundTimerHandle);
	}

	if (!ApplyStageBackgroundImage(CurrentSuccessBackgroundImage))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("StageIndex %d의 SuccessBackgroundImage가 비어 있습니다."),
			CurrentStageIndex
		);
	}
}

void UNGJChatWidget::ShowFailureBackground()
{
	if (!ApplyStageBackgroundImage(CurrentFailureBackgroundImage))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("StageIndex %d의 FailureBackgroundImage가 비어 있습니다."),
			CurrentStageIndex
		);
		return;
	}

	if (FailureBackgroundDisplayDuration <= 0.0f || !GetWorld())
	{
		RestoreDefaultBackground();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		FailureBackgroundTimerHandle,
		this,
		&ThisClass::RestoreDefaultBackground,
		FailureBackgroundDisplayDuration,
		false
	);
}

void UNGJChatWidget::RestoreDefaultBackground()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FailureBackgroundTimerHandle);
	}

	ApplyStageBackgroundImage(CurrentDefaultBackgroundImage, true);
}

void UNGJChatWidget::ScheduleCorrectAnswerCompletion()
{
	SetPromptInputActive(false);

	if (PostAnswerCompletionDelay <= 0.0f || !GetWorld())
	{
		CompleteGameWithCorrectAnswer();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		CorrectAnswerTimerHandle,
		this,
		&ThisClass::CompleteGameWithCorrectAnswer,
		PostAnswerCompletionDelay,
		false
	);
}

void UNGJChatWidget::QueueMessage(const FNGJChatMessage& Message)
{
	if (Message.Text.IsEmpty())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PromptActivationTimerHandle);
	}

	SetPromptInputActive(false);
	ConversationMessages.Add(Message);

	const bool bDelayTimerActive = GetWorld()
		&& GetWorld()->GetTimerManager().IsTimerActive(NextMessageTimerHandle);

	if (!ActiveBubble && !bDelayTimerActive)
	{
		DisplayNextMessage();
	}
}

void UNGJChatWidget::HandleChatCommitted(const FText& Text, const ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		SubmitCurrentPrompt();
	}
}

void UNGJChatWidget::HandleChatTextChanged(const FText& Text)
{
	if (bUpdatingChatInputText || !ChatInputBox)
	{
		return;
	}

	const FString Input = Text.ToString();
	FString FilteredInput;
	FilteredInput.Reserve(Input.Len());
	bool bRemovedEnglish = false;
	bool bRemovedSpecialCharacter = false;
	bool bExceededCharacterLimit = false;

	for (const TCHAR Character : Input)
	{
		if (IsEnglishLetter(Character))
		{
			bRemovedEnglish = true;
			continue;
		}

		if (IsDisallowedSpecialCharacter(Character))
		{
			bRemovedSpecialCharacter = true;
			continue;
		}

		FilteredInput.AppendChar(Character);
	}

	const int32 SafeMaxInputLength = FMath::Max(1, MaxChatInputLength);
	if (FilteredInput.Len() > SafeMaxInputLength)
	{
		FilteredInput.LeftInline(SafeMaxInputLength);
		bExceededCharacterLimit = true;
	}

	if (!bRemovedEnglish && !bRemovedSpecialCharacter && !bExceededCharacterLimit)
	{
		return;
	}

	if (bRemovedEnglish)
	{
		ShowChatInputError(FText::FromString(TEXT("영문은 입력할 수 없습니다.")));
	}
	else if (bRemovedSpecialCharacter)
	{
		ShowChatInputError(
			FText::FromString(TEXT("물음표(?)와 느낌표(!) 외의 특수문자는 입력할 수 없습니다."))
		);
	}
	else
	{
		ShowChatInputError(
			FText::Format(
				FText::FromString(TEXT("최대 {0}자까지만 입력할 수 있습니다.")),
				FText::AsNumber(SafeMaxInputLength)
			)
		);
	}

	TGuardValue<bool> UpdatingGuard(bUpdatingChatInputText, true);
	ChatInputBox->SetText(FText::FromString(FilteredInput));
}

FReply UNGJChatWidget::HandleChatInputKeyChar(
	const FGeometry&,
	const FCharacterEvent& CharacterEvent
)
{
	const TCHAR Character = CharacterEvent.GetCharacter();
	if (IsEnglishLetter(Character))
	{
		ShowChatInputError(FText::FromString(TEXT("영문은 입력할 수 없습니다.")));
		return FReply::Handled();
	}

	if (IsDisallowedSpecialCharacter(Character))
	{
		ShowChatInputError(
			FText::FromString(TEXT("물음표(?)와 느낌표(!) 외의 특수문자는 입력할 수 없습니다."))
		);
		return FReply::Handled();
	}

	const int32 SafeMaxInputLength = FMath::Max(1, MaxChatInputLength);
	const bool bHasSelection = SlateChatInput && SlateChatInput->AnyTextSelected();
	const bool bReachedCharacterLimit = ChatInputBox
		&& ChatInputBox->GetText().ToString().Len() >= SafeMaxInputLength;

	if (FChar::IsPrint(Character) && bReachedCharacterLimit && !bHasSelection)
	{
		ShowChatInputError(
			FText::Format(
				FText::FromString(TEXT("최대 {0}자까지만 입력할 수 있습니다.")),
				FText::AsNumber(SafeMaxInputLength)
			)
		);
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

void UNGJChatWidget::PlayInvalidInputShake()
{
	if (!ChatInputContainer || InvalidInputShakeDuration <= 0.0f || InvalidInputShakeDistance <= 0.0f)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!bInvalidInputShakeActive)
	{
		InputContainerBaseTranslation = ChatInputContainer->GetRenderTransform().Translation;
		bInvalidInputShakeActive = true;
	}

	InvalidInputShakeElapsed = 0.0f;
	ChatInputContainer->SetRenderTranslation(InputContainerBaseTranslation);

	const float SafeInterval = FMath::Max(0.01f, InvalidInputShakeInterval);
	World->GetTimerManager().ClearTimer(InvalidInputShakeTimerHandle);
	World->GetTimerManager().SetTimer(
		InvalidInputShakeTimerHandle,
		this,
		&ThisClass::UpdateInvalidInputShake,
		SafeInterval,
		true
	);
}

void UNGJChatWidget::UpdateInvalidInputShake()
{
	if (!ChatInputContainer)
	{
		StopInvalidInputShake();
		return;
	}

	const float SafeInterval = FMath::Max(0.01f, InvalidInputShakeInterval);
	InvalidInputShakeElapsed += SafeInterval;

	if (InvalidInputShakeElapsed >= InvalidInputShakeDuration)
	{
		StopInvalidInputShake();
		return;
	}

	const float Progress = InvalidInputShakeElapsed / InvalidInputShakeDuration;
	const float Damping = 1.0f - Progress;
	const float HorizontalOffset =
		FMath::Sin(Progress * UE_PI * 8.0f) * InvalidInputShakeDistance * Damping;

	ChatInputContainer->SetRenderTranslation(
		InputContainerBaseTranslation + FVector2D(HorizontalOffset, 0.0f)
	);
}

void UNGJChatWidget::StopInvalidInputShake()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InvalidInputShakeTimerHandle);
	}

	if (bInvalidInputShakeActive && ChatInputContainer)
	{
		ChatInputContainer->SetRenderTranslation(InputContainerBaseTranslation);
	}

	InvalidInputShakeElapsed = 0.0f;
	bInvalidInputShakeActive = false;
}

void UNGJChatWidget::ShowChatInputError(const FText& ErrorMessage)
{
	PlayInvalidInputShake();

	if (!ChatErrorText)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ChatErrorFadeTimerHandle);
	}

	ChatErrorFadeElapsed = 0.0f;
	ChatErrorText->SetText(ErrorMessage);
	ChatErrorText->SetRenderOpacity(1.0f);
	ChatErrorText->SetVisibility(ESlateVisibility::HitTestInvisible);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (ChatErrorFadeDuration <= 0.0f)
	{
		if (ChatErrorDisplayDuration <= 0.0f)
		{
			HideChatInputError();
			return;
		}

		World->GetTimerManager().SetTimer(
			ChatErrorFadeTimerHandle,
			this,
			&ThisClass::HideChatInputError,
			ChatErrorDisplayDuration,
			false
		);
		return;
	}

	const float SafeFadeInterval = FMath::Max(0.01f, ChatErrorFadeInterval);
	World->GetTimerManager().SetTimer(
		ChatErrorFadeTimerHandle,
		this,
		&ThisClass::UpdateChatErrorFade,
		SafeFadeInterval,
		true,
		FMath::Max(0.0f, ChatErrorDisplayDuration)
	);
}

void UNGJChatWidget::UpdateChatErrorFade()
{
	if (!ChatErrorText)
	{
		HideChatInputError();
		return;
	}

	const float SafeFadeInterval = FMath::Max(0.01f, ChatErrorFadeInterval);
	ChatErrorFadeElapsed += SafeFadeInterval;

	const float FadeProgress = FMath::Clamp(
		ChatErrorFadeElapsed / FMath::Max(0.01f, ChatErrorFadeDuration),
		0.0f,
		1.0f
	);
	ChatErrorText->SetRenderOpacity(1.0f - FadeProgress);

	if (FadeProgress >= 1.0f)
	{
		HideChatInputError();
	}
}

void UNGJChatWidget::HideChatInputError()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ChatErrorFadeTimerHandle);
	}

	if (ChatErrorText)
	{
		ChatErrorText->SetRenderOpacity(0.0f);
		ChatErrorText->SetVisibility(ESlateVisibility::Hidden);
		ChatErrorText->SetText(FText::GetEmpty());
	}

	ChatErrorFadeElapsed = 0.0f;
}

void UNGJChatWidget::HandleSendButtonClicked()
{
	SubmitCurrentPrompt();
}

void UNGJChatWidget::HandleResponseReceived(FString ResponseText)
{
	if (bGameFinished)
	{
		return;
	}

	bWaitingForAIResponse = false;
	bPendingAIResponseConsumesHP = false;
	ResponseText = ResponseText.TrimStartAndEnd();

	if (ResponseText.IsEmpty())
	{
		ResolveAIWaitingBubble(AIRequestFailedText);
		return;
	}

	bPendingAIResponseConsumesHP = true;
	bCorrectAnswerPending = IsCorrectAIResponse(ResponseText);
	if (bCorrectAnswerPending)
	{
		SetPromptInputActive(false);
	}

	ResolveAIWaitingBubble(FText::FromString(ResponseText));
}

void UNGJChatWidget::HandleRequestFailed(const int32 StatusCode, FString ErrorMessage)
{
	bWaitingForAIResponse = false;
	bPendingAIResponseConsumesHP = false;
	UE_LOG(
		LogTemp,
		Error,
		TEXT("OpenAI 요청 실패 (%d): %s"),
		StatusCode,
		*ErrorMessage
	);
	ResolveAIWaitingBubble(AIRequestFailedText);
}

void UNGJChatWidget::HandleBubbleTypingUpdated()
{
	if (ConversationScrollBox)
	{
		ConversationScrollBox->ScrollToEnd();
	}
}

void UNGJChatWidget::HandleBubbleTypingFinished()
{
	const bool bFinishedAIWaitingText =
		bTypingAIWaitingText && ActiveBubble && ActiveBubble == WaitingAIBubble;
	const bool bFinishedAIResponse =
		bTypingAIResponse && ActiveBubble && ActiveBubble == WaitingAIBubble;
	const bool bFinishedIncorrectAIResponse =
		bFinishedAIResponse
		&& bPendingAIResponseConsumesHP
		&& !bCorrectAnswerPending;

	if (ActiveBubble)
	{
		ActiveBubble->OnTypingUpdated.RemoveDynamic(this, &ThisClass::HandleBubbleTypingUpdated);
		ActiveBubble->OnTypingFinished.RemoveDynamic(this, &ThisClass::HandleBubbleTypingFinished);
		ActiveBubble = nullptr;
	}

	if (bFinishedAIWaitingText)
	{
		bTypingAIWaitingText = false;
	}

	if (bFinishedAIResponse)
	{
		bTypingAIResponse = false;
		bPendingAIResponseConsumesHP = false;
		WaitingAIBubble = nullptr;
		WaitingAIMessageIndex = INDEX_NONE;
	}

	if (ConversationScrollBox)
	{
		ConversationScrollBox->ScrollToEnd();
	}

	if (bFinishedAIWaitingText)
	{
		StartAIResponseDelay();
		return;
	}

	if (bAIWaitingBubblePending)
	{
		ScheduleAIWaitingBubble();
		return;
	}

	if (bFinishedAIResponse && bCorrectAnswerPending)
	{
		StartCorrectAnswerConversation();
		return;
	}

	if (bFinishedIncorrectAIResponse)
	{
		ShowFailureBackground();
		if (ConsumeHPForIncorrectAIResponse())
		{
			return;
		}
	}

	if (WaitingAIBubble && bWaitingForAIResponse)
	{
		return;
	}

	if (NextMessageIndex < ConversationMessages.Num())
	{
		if (BubbleDisplayDelay <= 0.0f)
		{
			DisplayNextMessage();
			return;
		}

		GetWorld()->GetTimerManager().SetTimer(
			NextMessageTimerHandle,
			this,
			&ThisClass::DisplayNextMessage,
			BubbleDisplayDelay,
			false
		);
		return;
	}

	if (bPlayingCorrectAnswerMessages)
	{
		bPlayingCorrectAnswerMessages = false;
		OnConversationFinished.Broadcast();
		ScheduleCorrectAnswerCompletion();
		return;
	}

	OnConversationFinished.Broadcast();
	SchedulePromptActivation();
}

void UNGJChatWidget::HandleStageChanged(
	const int32 PreviousStageIndex,
	const int32 NewStageIndex
)
{
	UE_LOG(
		LogTemp,
		Log,
		TEXT("스테이지 대화를 변경합니다. %d -> %d"),
		PreviousStageIndex,
		NewStageIndex
	);
	StartStageConversationByIndex(NewStageIndex);
}

void UNGJChatWidget::SubmitCurrentPrompt()
{
	if (!ChatInputBox
		|| bWaitingForAIResponse
		|| bAIWaitingBubblePending
		|| WaitingAIBubble
		|| ActiveBubble
		|| bCorrectAnswerPending
		|| bGameFinished)
	{
		return;
	}

	const FString Prompt = ChatInputBox->GetText().ToString().TrimStartAndEnd();
	if (Prompt.IsEmpty())
	{
		FocusChatInput();
		return;
	}

	if (!ValidatePrompt(Prompt))
	{
		FocusChatInput();
		return;
	}

	ChatInputBox->SetText(FText::GetEmpty());
	bWaitingForAIResponse = true;
	bAIWaitingBubblePending = true;
	bAIResponseDelayElapsed = false;
	PendingAIResponseText = FText::GetEmpty();
	++PlayerAttemptCount;

	FNGJChatMessage Message;
	Message.Speaker = ENGJChatSpeaker::Player;
	Message.Text = FText::FromString(Prompt);
	QueueMessage(Message);

	if (OpenAISubsystem)
	{
		OpenAISubsystem->SendPrompt(Prompt);
	}
	else
	{
		bWaitingForAIResponse = false;
		ResolveAIWaitingBubble(AIRequestFailedText);
	}
}

bool UNGJChatWidget::ValidatePrompt(const FString& Prompt)
{
	if (Prompt.Len() > MaxChatInputLength)
	{
		ShowChatInputError(
			FText::Format(
				FText::FromString(TEXT("최대 {0}자까지만 입력할 수 있습니다.")),
				FText::AsNumber(MaxChatInputLength)
			)
		);
		return false;
	}

	bool bContainsConsonantJamo = false;
	bool bContainsVowelJamo = false;
	bool bContainsOtherJamo = false;

	for (const TCHAR Character : Prompt)
	{
		if (IsEnglishLetter(Character))
		{
			ShowChatInputError(FText::FromString(TEXT("영문은 입력할 수 없습니다.")));
			return false;
		}

		if (IsDisallowedSpecialCharacter(Character))
		{
			ShowChatInputError(
				FText::FromString(TEXT("물음표(?)와 느낌표(!) 외의 특수문자는 입력할 수 없습니다."))
			);
			return false;
		}

		switch (GetHangulJamoType(Character))
		{
		case EHangulJamoType::Consonant:
			bContainsConsonantJamo = true;
			break;

		case EHangulJamoType::Vowel:
			bContainsVowelJamo = true;
			break;

		case EHangulJamoType::Other:
			bContainsOtherJamo = true;
			break;

		default:
			break;
		}
	}

	if (bContainsConsonantJamo && !bContainsVowelJamo && !bContainsOtherJamo)
	{
		ShowChatInputError(
			FText::FromString(TEXT("완성되지 않은 한글 자음이 포함되어 있습니다."))
		);
		return false;
	}

	if (bContainsVowelJamo && !bContainsConsonantJamo && !bContainsOtherJamo)
	{
		ShowChatInputError(
			FText::FromString(TEXT("완성되지 않은 한글 모음이 포함되어 있습니다."))
		);
		return false;
	}

	if (bContainsConsonantJamo || bContainsVowelJamo || bContainsOtherJamo)
	{
		ShowChatInputError(
			FText::FromString(TEXT("완성되지 않은 한글 자음 또는 모음이 포함되어 있습니다."))
		);
		return false;
	}

	return true;
}

void UNGJChatWidget::DisplayNextMessage()
{
	if (ActiveBubble || NextMessageIndex >= ConversationMessages.Num())
	{
		UpdatePromptAvailability();
		return;
	}

	const FNGJChatMessage& Message = ConversationMessages[NextMessageIndex];
	const TSubclassOf<UNGJChatBubbleWidget> BubbleClass = GetBubbleClass(Message.Speaker);
	if (!ensureMsgf(BubbleClass, TEXT("화자에 맞는 Chat Bubble Class가 설정되지 않았습니다.")))
	{
		++NextMessageIndex;
		DisplayNextMessage();
		return;
	}

	UNGJChatBubbleWidget* Bubble = CreateWidget<UNGJChatBubbleWidget>(GetOwningPlayer(), BubbleClass);
	if (!ensure(Bubble))
	{
		++NextMessageIndex;
		DisplayNextMessage();
		return;
	}

	ActiveBubble = Bubble;
	++NextMessageIndex;

	UVerticalBoxSlot* BubbleSlot = ConversationList->AddChildToVerticalBox(Bubble);
	BubbleSlot->SetHorizontalAlignment(Message.Speaker == ENGJChatSpeaker::Player ? HAlign_Left : HAlign_Right);
	BubbleSlot->SetVerticalAlignment(VAlign_Top);
	BubbleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, BubbleSpacing));

	Bubble->ConfigureMessage(Message, TypingInterval);
	Bubble->OnTypingUpdated.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingUpdated);
	Bubble->OnTypingFinished.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingFinished);

	if (bApplySuccessBackgroundOnNextMessage && bPlayingCorrectAnswerMessages)
	{
		bApplySuccessBackgroundOnNextMessage = false;
		ShowSuccessBackground();
	}

	ConversationScrollBox->ScrollToEnd();
	Bubble->StartTyping();
}

TSubclassOf<UNGJChatBubbleWidget> UNGJChatWidget::GetBubbleClass(const ENGJChatSpeaker Speaker) const
{
	return Speaker == ENGJChatSpeaker::Player ? PlayerBubbleClass : AIBubbleClass;
}

void UNGJChatWidget::UpdatePromptAvailability()
{
	const bool bDelayTimerActive = GetWorld() && GetWorld()->GetTimerManager().IsTimerActive(NextMessageTimerHandle);
	const bool bPromptActivationTimerActive = GetWorld()
		&& GetWorld()->GetTimerManager().IsTimerActive(PromptActivationTimerHandle);
	const bool bHasPendingMessage = NextMessageIndex < ConversationMessages.Num();
	const bool bCanInput = !bGameFinished
		&& !bCorrectAnswerPending
		&& !bWaitingForAIResponse
		&& !bAIWaitingBubblePending
		&& !WaitingAIBubble
		&& !ActiveBubble
		&& !bDelayTimerActive
		&& !bPromptActivationTimerActive
		&& !bHasPendingMessage;

	SetPromptInputActive(bCanInput);

	if (bCanInput)
	{
		FocusChatInput();
	}
}

void UNGJChatWidget::SchedulePromptActivation()
{
	if (bGameFinished
		|| bCorrectAnswerPending
		|| bWaitingForAIResponse
		|| bAIWaitingBubblePending
		|| WaitingAIBubble
		|| ActiveBubble
		|| NextMessageIndex < ConversationMessages.Num())
	{
		SetPromptInputActive(false);
		return;
	}

	if (BubbleDisplayDelay <= 0.0f)
	{
		UpdatePromptAvailability();
		return;
	}

	SetPromptInputActive(false);
	GetWorld()->GetTimerManager().SetTimer(
		PromptActivationTimerHandle,
		this,
		&ThisClass::ActivatePromptAfterDelay,
		BubbleDisplayDelay,
		false
	);
}

void UNGJChatWidget::ActivatePromptAfterDelay()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PromptActivationTimerHandle);
	}

	UpdatePromptAvailability();
}

void UNGJChatWidget::SetPromptInputActive(const bool bActive)
{
	if (ChatInputContainer)
	{
		ChatInputContainer->SetVisibility(bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		ChatInputContainer->SetIsEnabled(bActive);
	}

	if (ChatInputBox)
	{
		ChatInputBox->SetIsEnabled(bActive);
	}
}

bool UNGJChatWidget::IsCorrectAIResponse(const FString& ResponseText) const
{
	if (CurrentAnswerWord.IsEmpty())
	{
		return false;
	}

	const FString NormalizedResponse = NormalizeAnswerText(ResponseText);
	const FString NormalizedAnswer = NormalizeAnswerText(CurrentAnswerWord);
	return !NormalizedAnswer.IsEmpty()
		&& NormalizedResponse.Equals(NormalizedAnswer, ESearchCase::IgnoreCase);
}

void UNGJChatWidget::CompleteGameWithCorrectAnswer()
{
	if (bGameFinished || CurrentAnswerWord.IsEmpty())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CorrectAnswerTimerHandle);
	}

	bGameFinished = true;
	bCorrectAnswerPending = false;
	SetPromptInputActive(false);
	OnCorrectAnswerFound.Broadcast(CurrentAnswerWord, PlayerAttemptCount);
}

void UNGJChatWidget::UpdateHPText()
{
	if (!HPCountText)
	{
		return;
	}

	const int32 SafeMaxHP = FMath::Max(1, MaxHP);
	HPCountText->SetText(FText::FromString(FString::Printf(
		TEXT("%d/%d"),
		FMath::Clamp(CurrentHP, 0, SafeMaxHP),
		SafeMaxHP
	)));
}

bool UNGJChatWidget::ConsumeHPForIncorrectAIResponse()
{
	if (bGameFinished)
	{
		return true;
	}

	CurrentHP = FMath::Max(0, CurrentHP - 1);
	UpdateHPText();

	if (CurrentHP > 0)
	{
		return false;
	}

	bGameFinished = true;
	bCorrectAnswerPending = false;
	SetPromptInputActive(false);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PromptActivationTimerHandle);
	}

	ScheduleHPDepletionCompletion();
	return true;
}

void UNGJChatWidget::ScheduleHPDepletionCompletion()
{
	if (HPDepletionResultDelay <= 0.0f || !GetWorld())
	{
		CompleteGameWithHPDepleted();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		HPDepletionTimerHandle,
		this,
		&ThisClass::CompleteGameWithHPDepleted,
		HPDepletionResultDelay,
		false
	);
}

void UNGJChatWidget::CompleteGameWithHPDepleted()
{
	if (CurrentHP > 0)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HPDepletionTimerHandle);
	}

	OnHPDepleted.Broadcast(PlayerAttemptCount);
}
