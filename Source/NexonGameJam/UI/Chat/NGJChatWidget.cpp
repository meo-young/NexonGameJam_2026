#include "NGJChatWidget.h"

#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableText.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/RetainerBox.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Data/Chat/NGJStageChatData.h"
#include "Engine/DataTable.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Subsystem/EndlessModeSubsystem.h"
#include "Subsystem/OpenAISubsystem.h"
#include "Subsystem/PlayerProfileSubsystem.h"
#include "Subsystem/ScoreSubsystem.h"
#include "Subsystem/SoundSubsystem.h"
#include "Subsystem/StageSubsystem.h"
#include "TimerManager.h"
#include "UI/Chat/NGJChatBubbleWidget.h"
#include "UI/Popup/NGJPopupWidget.h"
#include "Character/Player/NGJPlayerController.h"
#include "UObject/ConstructorHelpers.h"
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

	FString NormalizeAnswerText(const FString& Text)
	{
		FString NormalizedText;
		NormalizedText.Reserve(Text.Len());

		for (const TCHAR Character : Text)
		{
			if (FChar::IsAlnum(Character)
				|| IsInputHangulJamo(Character)
				|| IsHangulSyllable(Character))
			{
				NormalizedText.AppendChar(FChar::ToLower(Character));
			}
		}

		return NormalizedText;
	}

}

UNGJChatWidget::UNGJChatWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UNGJPopupWidget> PopupFinder(
		TEXT("/Game/_Nexon/Blueprint/UI/WBP_PopUp")
	);

	if (PopupFinder.Succeeded())
	{
		PopupWidgetClass = PopupFinder.Class;
	}
}

void UNGJChatWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(
		StageBackground_Left
		&& StageBackground_Right
		&& ChatInputBox
		&& ChatErrorText
		&& TimerBar
		&& ScoreText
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
	ChatInputBox->SetMinimumDesiredWidth(0.0f);
	ChatInputBox->SetClipping(EWidgetClipping::ClipToBounds);
	ChatInputContainer->SetClipping(EWidgetClipping::ClipToBounds);

	if (USizeBox* InputSizeBox = Cast<USizeBox>(ChatInputContainer))
	{
		InputSizeBox->ClearMaxDesiredWidth();

		if (!InputSizeBox->IsWidthOverride())
		{
			if (const UCanvasPanelSlot* ContainerSlot =
				Cast<UCanvasPanelSlot>(ChatInputContainer->Slot))
			{
				const float DesignerWidth = ContainerSlot->GetSize().X;
				if (DesignerWidth > 0.0f)
				{
					InputSizeBox->SetWidthOverride(DesignerWidth);
				}
			}
		}
	}

	if (UHorizontalBoxSlot* InputSlot =
		Cast<UHorizontalBoxSlot>(ChatInputBox->Slot))
	{
		InputSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	ChatInputBox->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandleChatCommitted);
	ChatInputBox->OnTextChanged.AddUniqueDynamic(this, &ThisClass::HandleChatTextChanged);

	if (SendButton)
	{
		SendButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSendButtonClicked);
	}

	ChatErrorText->SetText(FText::GetEmpty());
	ChatErrorText->SetRenderOpacity(0.0f);
	ChatErrorText->SetVisibility(ESlateVisibility::Hidden);
	UpdateTimerBar();
	UpdateScoreText();

	SetPromptInputActive(false);
}

void UNGJChatWidget::NativeConstruct()
{
	Super::NativeConstruct();
	InitializeSpeakerVisualEffects();

	OpenAISubsystem = &UOpenAISubsystem::Get(this);
	OpenAISubsystem->OnResponseReceived.AddUniqueDynamic(this, &ThisClass::HandleResponseReceived);
	OpenAISubsystem->OnRequestFailed.AddUniqueDynamic(this, &ThisClass::HandleRequestFailed);

	StageSubsystem = &UStageSubsystem::Get(this);
	StageSubsystem->OnStageChanged.AddUniqueDynamic(this, &ThisClass::HandleStageChanged);
	bEndlessMode =
		StageSubsystem->GetCurrentPlayMode() == ENGJPlayMode::Endless;
	UScoreSubsystem::Get(this).ResetScore();
	UpdateScoreText();

	if (HPCountText)
	{
		HPCountText->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (bEndlessMode)
	{
		EndlessModeSubsystem = &UEndlessModeSubsystem::Get(this);
		EndlessModeSubsystem->ResetRun();

		if (!StartNextEndlessRound())
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("Failed to start Endless Mode. Check DT_EndlessStageData.")
			);
			SetPromptInputActive(false);
		}
		return;
	}

	bool bPopupStarted = false;
	const int32 StageIndex = StageSubsystem->GetCurrentStageIndex();
	const FNGJStageChatData* StageData = FindStageDataByIndex(StageIndex);

	if (StageData && PopupWidgetClass)
	{
		ApplyStageBackgroundImages(
			StageData->LeftBackgroundImage,
			StageData->RightBackgroundImage,
			true
		);

		PopupWidgetInstance = CreateWidget<UNGJPopupWidget>(
			GetOwningPlayer(),
			PopupWidgetClass
		);

		if (PopupWidgetInstance)
		{
			PopupWidgetInstance->OnPopupFinished.AddUniqueDynamic(
				this,
				&ThisClass::HandleStagePopupFinished
			);
			PopupWidgetInstance->AddToViewport(100);
			PopupWidgetInstance->PlayPopup(StageData->AnswerWord);
			bPopupStarted = true;
		}
	}

	if (!bPopupStarted && !StartCurrentStageConversation())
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

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NextMessageTimerHandle);
		World->GetTimerManager().ClearTimer(PromptActivationTimerHandle);
		World->GetTimerManager().ClearTimer(ChatInputFocusRestoreTimerHandle);
		World->GetTimerManager().ClearTimer(CorrectAnswerTimerHandle);
		World->GetTimerManager().ClearTimer(AIResponseDelayTimerHandle);
		World->GetTimerManager().ClearTimer(AIWaitingBubbleTimerHandle);
		World->GetTimerManager().ClearTimer(StageTimeoutResultTimerHandle);
		World->GetTimerManager().ClearTimer(EndlessTransitionTimerHandle);
		World->GetTimerManager().ClearTimer(FailureBackgroundTimerHandle);
		World->GetTimerManager().ClearTimer(SpeakerColorTransitionTimerHandle);
		World->GetTimerManager().ClearTimer(StageCountdownTimerHandle);
	}

	ApplySpeakerColorAmounts(
		InactiveSpeakerColorAmount,
		InactiveSpeakerColorAmount
	);
	LeftSpeakerEffectMaterial = nullptr;
	RightSpeakerEffectMaterial = nullptr;

	if (ActiveBubble)
	{
		ActiveBubble->StopTyping();
		ActiveBubble = nullptr;
	}

	WaitingAIBubble = nullptr;
	WaitingAIMessageIndex = INDEX_NONE;
	PendingAIResponseText = FText::GetEmpty();

	if (PopupWidgetInstance)
	{
		PopupWidgetInstance->OnPopupFinished.RemoveDynamic(
			this,
			&ThisClass::HandleStagePopupFinished
		);
		PopupWidgetInstance->RemoveFromParent();
		PopupWidgetInstance = nullptr;
	}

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

	EndlessModeSubsystem = nullptr;

	Super::NativeDestruct();
}

FReply UNGJChatWidget::NativeOnPreviewKeyDown(
	const FGeometry& InGeometry,
	const FKeyEvent& InKeyEvent
)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (ANGJPlayerController* PlayerController =
			Cast<ANGJPlayerController>(GetOwningPlayer()))
		{
			PlayerController->ShowExitWidget();
			return FReply::Handled();
		}
	}

	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UNGJChatWidget::HandleStagePopupFinished()
{
	if (PopupWidgetInstance)
	{
		PopupWidgetInstance->OnPopupFinished.RemoveDynamic(
			this,
			&ThisClass::HandleStagePopupFinished
		);
		PopupWidgetInstance = nullptr;
	}

	if (IsEndlessMode())
	{
		UpdatePromptAvailability();
		return;
	}

	if (!StartCurrentStageConversation())
	{
		StartConversation(InitialMessages);
	}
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
		World->GetTimerManager().ClearTimer(ChatInputFocusRestoreTimerHandle);
		World->GetTimerManager().ClearTimer(CorrectAnswerTimerHandle);
		World->GetTimerManager().ClearTimer(AIResponseDelayTimerHandle);
		World->GetTimerManager().ClearTimer(AIWaitingBubbleTimerHandle);
		World->GetTimerManager().ClearTimer(StageTimeoutResultTimerHandle);
		World->GetTimerManager().ClearTimer(EndlessTransitionTimerHandle);
		World->GetTimerManager().ClearTimer(FailureBackgroundTimerHandle);
		World->GetTimerManager().ClearTimer(SpeakerColorTransitionTimerHandle);
		World->GetTimerManager().ClearTimer(StageCountdownTimerHandle);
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
	if (ChatInputBox)
	{
		ChatInputBox->SetHintText(FText::GetEmpty());
	}
	PlayerAttemptCount = 0;
	CurrentTimeLimit = 0;
	RemainingTime = 0.0f;
	CurrentIncorrectAnswerTimePenalty = 5;
	bStageTimerStarted = false;
	UpdateTimerBar();
	CurrentCorrectAnswerMessages.Reset();
	CurrentRequestFailedMessages.Reset();
	CurrentAICharacterInstructions.Reset();
	CurrentLeftDefaultBackgroundImage.Reset();
	CurrentRightDefaultBackgroundImage.Reset();
	CurrentLeftSuccessBackgroundImage.Reset();
	CurrentRightSuccessBackgroundImage.Reset();
	CurrentLeftFailureBackgroundImage.Reset();
	CurrentRightFailureBackgroundImage.Reset();
	WaitingAIBubble = nullptr;
	WaitingAIMessageIndex = INDEX_NONE;
	PendingAIResponseText = FText::GetEmpty();
	bAIWaitingBubblePending = false;
	bTypingAIWaitingText = false;
	bTypingAIResponse = false;
	bAIResponseDelayElapsed = false;
	bPendingAIResponseAppliesPenalty = false;
	bPlayingCorrectAnswerMessages = false;
	bApplySuccessBackgroundOnNextMessage = false;
	if (OpenAISubsystem)
	{
		OpenAISubsystem->ResetConversation();
	}
	SetPromptInputActive(false);
	ClearActiveSpeakerVisual();
	DisplayNextMessage();
}

bool UNGJChatWidget::StartCurrentStageConversation()
{
	if (!StageSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("StageSubsystem을 찾지 못했습니다."));
		return false;
	}

	if (IsEndlessMode())
	{
		return StartNextEndlessRound();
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

	const UPlayerProfileSubsystem& PlayerProfileSubsystem =
		UPlayerProfileSubsystem::Get(this);
	const FString PlayerName = PlayerProfileSubsystem.HasPlayerName()
		? PlayerProfileSubsystem.GetPlayerName()
		: TEXT("플레이어");

	TArray<FNGJChatMessage> StageMessages = StageData->Messages;
	for (FNGJChatMessage& Message : StageMessages)
	{
		FString MessageText = Message.Text.ToString();
		if (MessageText.ReplaceInline(TEXT("#"), *PlayerName) > 0)
		{
			Message.Text = FText::FromString(MoveTemp(MessageText));
		}
	}

	StartConversation(StageMessages);
	CurrentStageIndex = StageIndex;
	CurrentTimeLimit = FMath::Max(0, StageData->TimeLimit);
	RemainingTime = CurrentTimeLimit;
	CurrentIncorrectAnswerTimePenalty =
		FMath::Max(0, StageData->IncorrectAnswerTimePenalty);
	UpdateTimerBar();
	CurrentAnswerWord = StageData->AnswerWord.TrimStartAndEnd();
	if (ChatInputBox)
	{
		ChatInputBox->SetHintText(FText::FromString(CurrentAnswerWord));
	}
	CurrentCorrectAnswerMessages = StageData->CorrectAnswerMessages;
	CurrentRequestFailedMessages = StageData->RequestFailedMessages;
	CurrentAICharacterInstructions = StageData->AICharacterInstructions;
	CurrentLeftDefaultBackgroundImage = StageData->LeftBackgroundImage;
	CurrentRightDefaultBackgroundImage = StageData->RightBackgroundImage;
	CurrentLeftSuccessBackgroundImage = StageData->LeftSuccessBackgroundImage;
	CurrentRightSuccessBackgroundImage = StageData->RightSuccessBackgroundImage;
	CurrentLeftFailureBackgroundImage = StageData->LeftFailureBackgroundImage;
	CurrentRightFailureBackgroundImage = StageData->RightFailureBackgroundImage;

	if (!ApplyStageBackgroundImages(
		CurrentLeftDefaultBackgroundImage,
		CurrentRightDefaultBackgroundImage,
		true
	))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("StageIndex %d의 Left/Right BackgroundImage 중 설정되지 않은 이미지가 있습니다."),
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

	if (StageMessages.IsEmpty())
	{
		UpdatePromptAvailability();
	}

	return true;
}

bool UNGJChatWidget::StartNextEndlessRound()
{
	if (!IsEndlessMode() || !StageSubsystem || !EndlessModeSubsystem)
	{
		return false;
	}

	// Each Endless round starts with a clean conversation, but keeps the
	// subsystem's used-word history and cleared-round count.
	StartConversation(TArray<FNGJChatMessage>());
	SetPromptInputActive(false);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StageCountdownTimerHandle);
		World->GetTimerManager().ClearTimer(EndlessTransitionTimerHandle);
	}
	bStageTimerStarted = false;

	if (!EndlessModeSubsystem->StartNextRound())
	{
		return false;
	}
	UpdateEndlessBGMPitch();

	const FNGJEndlessModeData& Configuration =
		EndlessModeSubsystem->GetConfiguration();
	CurrentStageIndex = StageSubsystem->GetCurrentStageIndex();
	CurrentAnswerWord =
		EndlessModeSubsystem->GetCurrentAnswerWord().TrimStartAndEnd();
	CurrentTimeLimit =
		FMath::Max(1, EndlessModeSubsystem->GetCurrentTimeLimit());
	RemainingTime = CurrentTimeLimit;
	CurrentIncorrectAnswerTimePenalty =
		FMath::Max(0, Configuration.IncorrectAnswerTimePenalty);
	CurrentCorrectAnswerMessages.Reset();
	CurrentRequestFailedMessages.Reset();
	CurrentAICharacterInstructions = Configuration.AICharacterInstructions;
	CurrentLeftDefaultBackgroundImage = Configuration.LeftBackgroundImage;
	CurrentRightDefaultBackgroundImage = Configuration.RightBackgroundImage;
	CurrentLeftSuccessBackgroundImage =
		Configuration.LeftSuccessBackgroundImage;
	CurrentRightSuccessBackgroundImage =
		Configuration.RightSuccessBackgroundImage;
	CurrentLeftFailureBackgroundImage =
		Configuration.LeftFailBackgroundImage;
	CurrentRightFailureBackgroundImage =
		Configuration.RightFailBackgroundImage;

	if (ChatInputBox)
	{
		ChatInputBox->SetHintText(FText::FromString(CurrentAnswerWord));
	}
	UpdateTimerBar();
	if (HPCountText)
	{
		HPCountText->SetVisibility(ESlateVisibility::Collapsed);
	}

	ApplyStageBackgroundImages(
		CurrentLeftDefaultBackgroundImage,
		CurrentRightDefaultBackgroundImage,
		true
	);

	if (!PopupWidgetClass || CurrentAnswerWord.IsEmpty())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Endless Mode popup cannot start: popup class or answer is missing.")
		);
		EndlessModeSubsystem->EndCurrentRound();
		return false;
	}

	PopupWidgetInstance = CreateWidget<UNGJPopupWidget>(
		GetOwningPlayer(),
		PopupWidgetClass
	);
	if (!PopupWidgetInstance)
	{
		EndlessModeSubsystem->EndCurrentRound();
		return false;
	}

	PopupWidgetInstance->OnPopupFinished.AddUniqueDynamic(
		this,
		&ThisClass::HandleStagePopupFinished
	);
	PopupWidgetInstance->AddToViewport(100);
	PopupWidgetInstance->PlayPopup(CurrentAnswerWord);

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Endless round %d started: answer='%s', time=%d"),
		EndlessModeSubsystem->GetCurrentRound(),
		*CurrentAnswerWord,
		CurrentTimeLimit
	);
	return true;
}

void UNGJChatWidget::UpdateEndlessBGMPitch()
{
	if (!IsEndlessMode() || !EndlessModeSubsystem)
	{
		return;
	}

	const int32 Round = FMath::Max(1, EndlessModeSubsystem->GetCurrentRound());
	const float BasePitch = FMath::Clamp(EndlessBGMBasePitch, 0.01f, 4.0f);
	const float MaxPitch = FMath::Clamp(
		FMath::Max(BasePitch, EndlessBGMMaxPitch),
		BasePitch,
		4.0f
	);
	const float RoundPitch = FMath::Clamp(
		BasePitch
			+ static_cast<float>(Round - 1)
				* FMath::Max(0.0f, EndlessBGMPitchIncreasePerRound),
		BasePitch,
		MaxPitch
	);

	USoundSubsystem::Get(this).SetBGMPitchMultiplier(RoundPitch);
	UE_LOG(
		LogTemp,
		Log,
		TEXT("Endless round %d BGM pitch: %.2f"),
		Round,
		RoundPitch
	);
}

bool UNGJChatWidget::IsEndlessMode() const
{
	return bEndlessMode;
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
	BubbleSlot->SetPadding(FMargin(
		BubbleSidePadding,
		0.0f,
		BubbleSidePadding,
		BubbleSpacing
	));

	Bubble->ConfigureMessage(
		WaitingMessage,
		TypingInterval,
		FString()
	);
	Bubble->OnTypingUpdated.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingUpdated);
	Bubble->OnTypingFinished.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingFinished);
	ClearActiveSpeakerVisual();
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

void UNGJChatWidget::ResolveFailedAIResponse()
{
	bCorrectAnswerPending = false;
	// 네트워크/API 실패는 플레이어의 오답 유도가 아니므로 시간을 차감하지 않습니다.
	bPendingAIResponseAppliesPenalty = false;
	ResolveAIWaitingBubble(GetRandomRequestFailedText());
}

FText UNGJChatWidget::GetRandomRequestFailedText() const
{
	TArray<const FText*> ValidMessages;
	ValidMessages.Reserve(CurrentRequestFailedMessages.Num());

	for (const FText& Message : CurrentRequestFailedMessages)
	{
		if (!Message.IsEmptyOrWhitespace())
		{
			ValidMessages.Add(&Message);
		}
	}

	if (ValidMessages.IsEmpty())
	{
		return AIRequestFailedText;
	}

	const int32 RandomIndex = FMath::RandRange(0, ValidMessages.Num() - 1);
	return *ValidMessages[RandomIndex];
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
	ActiveBubble->ConfigureMessage(
		ResponseMessage,
		TypingInterval,
		bCorrectAnswerPending ? CurrentAnswerWord : FString()
	);
	ActiveBubble->OnTypingUpdated.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingUpdated);
	ActiveBubble->OnTypingFinished.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingFinished);
	SetActiveSpeakerVisual(ENGJChatSpeaker::AI);

	if (ConversationScrollBox)
	{
		ConversationScrollBox->ScrollToEnd();
	}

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

bool UNGJChatWidget::ApplyStageBackgroundImages(
	const TSoftObjectPtr<UTexture2D>& LeftBackgroundImage,
	const TSoftObjectPtr<UTexture2D>& RightBackgroundImage,
	const bool bClearWhenNull
)
{
	if (!StageBackground_Left || !StageBackground_Right)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("StageBackground_Left 또는 StageBackground_Right 위젯이 바인딩되지 않았습니다.")
		);
		return false;
	}

	const auto ApplyImage = [bClearWhenNull](
		UImage* TargetImage,
		const TSoftObjectPtr<UTexture2D>& BackgroundImage
	)
	{
		if (BackgroundImage.IsNull())
		{
			if (bClearWhenNull)
			{
				TargetImage->SetBrushFromTexture(nullptr, false);
			}
			return false;
		}

		UTexture2D* LoadedTexture = BackgroundImage.LoadSynchronous();
		if (!LoadedTexture)
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("Failed to load stage texture: %s"),
				*BackgroundImage.ToSoftObjectPath().ToString()
			);
			if (bClearWhenNull)
			{
				TargetImage->SetBrushFromTexture(nullptr, false);
			}
			return false;
		}

		// 스테이지마다 좌우 이미지의 원본 폭이 다르므로, 이전 브러시의 크기를
		// 유지하면 Stage 1 크기로 Stage 3가 배치되어 두 이미지가 겹칩니다.
		TargetImage->SetBrushFromTexture(LoadedTexture, true);
		return true;
	};

	const bool bAppliedLeft = ApplyImage(StageBackground_Left, LeftBackgroundImage);
	const bool bAppliedRight = ApplyImage(StageBackground_Right, RightBackgroundImage);
	return bAppliedLeft && bAppliedRight;
}

void UNGJChatWidget::InitializeSpeakerVisualEffects()
{
	if (!bSpeakerBaseTranslationsCaptured)
	{
		if (StageBackground_Left)
		{
			LeftSpeakerBaseTranslation =
				StageBackground_Left->GetRenderTransform().Translation;
		}
		if (StageBackground_Right)
		{
			RightSpeakerBaseTranslation =
				StageBackground_Right->GetRenderTransform().Translation;
		}
		bSpeakerBaseTranslationsCaptured = true;
	}

	const auto InitializeEffectMaterial = [this](
		URetainerBox* RetainerBox
	) -> UMaterialInstanceDynamic*
	{
		if (!RetainerBox)
		{
			return nullptr;
		}

		RetainerBox->SetTextureParameter(SpeakerTextureParameterName);
		return RetainerBox->GetEffectMaterial();
	};

	LeftSpeakerEffectMaterial =
		InitializeEffectMaterial(StageBackground_Left_Retainer);
	RightSpeakerEffectMaterial =
		InitializeEffectMaterial(StageBackground_Right_Retainer);

	CurrentLeftSpeakerColorAmount =
		FMath::Clamp(InactiveSpeakerColorAmount, 0.0f, 1.0f);
	CurrentRightSpeakerColorAmount = CurrentLeftSpeakerColorAmount;
	ApplySpeakerColorAmounts(
		CurrentLeftSpeakerColorAmount,
		CurrentRightSpeakerColorAmount
	);
}

void UNGJChatWidget::SetActiveSpeakerVisual(const ENGJChatSpeaker Speaker)
{
	const float ActiveAmount =
		FMath::Clamp(ActiveSpeakerColorAmount, 0.0f, 1.0f);
	const float InactiveAmount =
		FMath::Clamp(InactiveSpeakerColorAmount, 0.0f, 1.0f);
	const float ActiveScale = FMath::Max(0.0f, ActiveSpeakerImageScale);
	const float InactiveScale = FMath::Max(0.0f, InactiveSpeakerImageScale);
	const float CenterOffset = FMath::Max(0.0f, ActiveSpeakerCenterOffset);

	if (StageBackground_Left)
	{
		const float LeftScale = Speaker == ENGJChatSpeaker::Player
			? ActiveScale
			: InactiveScale;
		StageBackground_Left->SetRenderScale(FVector2D(LeftScale, LeftScale));
		StageBackground_Left->SetRenderTranslation(
			LeftSpeakerBaseTranslation
			+ FVector2D(
				Speaker == ENGJChatSpeaker::Player ? CenterOffset : 0.0f,
				0.0f
			)
		);
	}

	if (StageBackground_Right)
	{
		const float RightScale = Speaker == ENGJChatSpeaker::AI
			? ActiveScale
			: InactiveScale;
		StageBackground_Right->SetRenderScale(FVector2D(RightScale, RightScale));
		StageBackground_Right->SetRenderTranslation(
			RightSpeakerBaseTranslation
			+ FVector2D(
				Speaker == ENGJChatSpeaker::AI ? -CenterOffset : 0.0f,
				0.0f
			)
		);
	}

	StartSpeakerColorTransition(
		Speaker == ENGJChatSpeaker::Player ? ActiveAmount : InactiveAmount,
		Speaker == ENGJChatSpeaker::AI ? ActiveAmount : InactiveAmount
	);
}

void UNGJChatWidget::ClearActiveSpeakerVisual()
{
	const float InactiveAmount =
		FMath::Clamp(InactiveSpeakerColorAmount, 0.0f, 1.0f);
	const float InactiveScale = FMath::Max(0.0f, InactiveSpeakerImageScale);

	if (StageBackground_Left)
	{
		StageBackground_Left->SetRenderScale(
			FVector2D(InactiveScale, InactiveScale)
		);
		StageBackground_Left->SetRenderTranslation(
			LeftSpeakerBaseTranslation
		);
	}
	if (StageBackground_Right)
	{
		StageBackground_Right->SetRenderScale(
			FVector2D(InactiveScale, InactiveScale)
		);
		StageBackground_Right->SetRenderTranslation(
			RightSpeakerBaseTranslation
		);
	}

	StartSpeakerColorTransition(InactiveAmount, InactiveAmount);
}

void UNGJChatWidget::StartSpeakerColorTransition(
	const float LeftTarget,
	const float RightTarget
)
{
	if (!LeftSpeakerEffectMaterial && !RightSpeakerEffectMaterial)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(SpeakerColorTransitionTimerHandle);
	}

	SpeakerTransitionStartLeft = CurrentLeftSpeakerColorAmount;
	SpeakerTransitionStartRight = CurrentRightSpeakerColorAmount;
	SpeakerTransitionTargetLeft = FMath::Clamp(LeftTarget, 0.0f, 1.0f);
	SpeakerTransitionTargetRight = FMath::Clamp(RightTarget, 0.0f, 1.0f);
	SpeakerColorTransitionElapsed = 0.0f;

	if (!World || SpeakerColorTransitionDuration <= KINDA_SMALL_NUMBER)
	{
		ApplySpeakerColorAmounts(
			SpeakerTransitionTargetLeft,
			SpeakerTransitionTargetRight
		);
		return;
	}

	World->GetTimerManager().SetTimer(
		SpeakerColorTransitionTimerHandle,
		this,
		&ThisClass::UpdateSpeakerColorTransition,
		FMath::Max(0.01f, SpeakerColorTransitionInterval),
		true
	);
}

void UNGJChatWidget::UpdateSpeakerColorTransition()
{
	SpeakerColorTransitionElapsed +=
		FMath::Max(0.01f, SpeakerColorTransitionInterval);

	const float Progress = FMath::Clamp(
		SpeakerColorTransitionElapsed
			/ FMath::Max(KINDA_SMALL_NUMBER, SpeakerColorTransitionDuration),
		0.0f,
		1.0f
	);
	const float SmoothProgress = FMath::SmoothStep(0.0f, 1.0f, Progress);

	ApplySpeakerColorAmounts(
		FMath::Lerp(
			SpeakerTransitionStartLeft,
			SpeakerTransitionTargetLeft,
			SmoothProgress
		),
		FMath::Lerp(
			SpeakerTransitionStartRight,
			SpeakerTransitionTargetRight,
			SmoothProgress
		)
	);

	if (Progress >= 1.0f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(
				SpeakerColorTransitionTimerHandle
			);
		}
	}
}

void UNGJChatWidget::ApplySpeakerColorAmounts(
	const float LeftAmount,
	const float RightAmount
)
{
	CurrentLeftSpeakerColorAmount = FMath::Clamp(LeftAmount, 0.0f, 1.0f);
	CurrentRightSpeakerColorAmount = FMath::Clamp(RightAmount, 0.0f, 1.0f);

	if (LeftSpeakerEffectMaterial)
	{
		LeftSpeakerEffectMaterial->SetScalarParameterValue(
			SpeakerColorParameterName,
			CurrentLeftSpeakerColorAmount
		);
	}

	if (RightSpeakerEffectMaterial)
	{
		RightSpeakerEffectMaterial->SetScalarParameterValue(
			SpeakerColorParameterName,
			CurrentRightSpeakerColorAmount
		);
	}
}

void UNGJChatWidget::ShowSuccessBackground()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FailureBackgroundTimerHandle);
	}

	if (ApplyStageBackgroundImages(
		CurrentLeftSuccessBackgroundImage,
		CurrentRightSuccessBackgroundImage
	))
	{
		USoundSubsystem::Get(this).PlaySFXByName(TEXT("Win"));
	}
	else
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("StageIndex %d의 Left/Right SuccessBackgroundImage 중 설정되지 않은 이미지가 있습니다."),
			CurrentStageIndex
		);
	}
}

void UNGJChatWidget::ShowFailureBackground()
{
	if (!ApplyStageBackgroundImages(
		CurrentLeftFailureBackgroundImage,
		CurrentRightFailureBackgroundImage
	))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("StageIndex %d의 Left/Right FailureBackgroundImage 중 설정되지 않은 이미지가 있습니다."),
			CurrentStageIndex
		);
	}

	const float DisplayDuration =
		IsEndlessMode() && EndlessModeSubsystem
			? FMath::Max(
				0.0f,
				EndlessModeSubsystem->GetConfiguration()
					.FailImageDisplayDuration
			)
			: FailureBackgroundDisplayDuration;

	if (DisplayDuration <= 0.0f || !GetWorld())
	{
		RestoreDefaultBackground();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		FailureBackgroundTimerHandle,
		this,
		&ThisClass::RestoreDefaultBackground,
		DisplayDuration,
		false
	);
}

void UNGJChatWidget::RestoreDefaultBackground()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FailureBackgroundTimerHandle);
	}

	ApplyStageBackgroundImages(
		CurrentLeftDefaultBackgroundImage,
		CurrentRightDefaultBackgroundImage,
		true
	);
}

void UNGJChatWidget::ScheduleCorrectAnswerCompletion()
{
	SetPromptInputActive(false);

	const float CompletionDelay =
		IsEndlessMode() && EndlessModeSubsystem
			? FMath::Max(
				0.0f,
				EndlessModeSubsystem->GetConfiguration()
					.SuccessImageDisplayDuration
			)
			: PostAnswerCompletionDelay;

	if (CompletionDelay <= 0.0f || !GetWorld())
	{
		CompleteGameWithCorrectAnswer();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		CorrectAnswerTimerHandle,
		this,
		&ThisClass::CompleteGameWithCorrectAnswer,
		CompletionDelay,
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

	for (const TCHAR Character : Input)
	{
		if (IsEnglishLetter(Character))
		{
			bRemovedEnglish = true;
			continue;
		}

		FilteredInput.AppendChar(Character);
	}

	if (!bRemovedEnglish)
	{
		return;
	}

	ShowChatInputError(FText::FromString(TEXT("영문은 입력할 수 없습니다.")));

	TGuardValue<bool> UpdatingGuard(bUpdatingChatInputText, true);
	ChatInputBox->SetText(FText::FromString(FilteredInput));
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
	USoundSubsystem::Get(this).PlaySFXByName(TEXT("WrongRequest"));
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
	bPendingAIResponseAppliesPenalty = false;
	ResponseText = ResponseText.TrimStartAndEnd();

	if (ResponseText.IsEmpty())
	{
		ResolveFailedAIResponse();
		return;
	}

	bPendingAIResponseAppliesPenalty = true;
	bCorrectAnswerPending = IsCorrectAIResponse(ResponseText);
	if (bCorrectAnswerPending)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(StageCountdownTimerHandle);
		}
		bStageTimerStarted = false;
		SetPromptInputActive(false);
	}

	ResolveAIWaitingBubble(FText::FromString(ResponseText));
}

void UNGJChatWidget::HandleRequestFailed(const int32 StatusCode, FString ErrorMessage)
{
	if (bGameFinished)
	{
		return;
	}

	bWaitingForAIResponse = false;
	UE_LOG(
		LogTemp,
		Error,
		TEXT("OpenAI 요청 실패 (%d): %s"),
		StatusCode,
		*ErrorMessage
	);
	ResolveFailedAIResponse();
}

void UNGJChatWidget::HandleBubbleTypingUpdated()
{
	// 말풍선은 최종 문장 크기를 미리 확보하므로 글자마다 스크롤을
	// 다시 계산하지 않습니다. 매 프레임 ScrollToEnd를 호출하면
	// Slate 레이아웃 갱신과 충돌해 말풍선이 위아래로 진동할 수 있습니다.
}

void UNGJChatWidget::HandleBubbleTypingFinished()
{
	const bool bFinishedAIWaitingText =
		bTypingAIWaitingText && ActiveBubble && ActiveBubble == WaitingAIBubble;
	const bool bFinishedAIResponse =
		bTypingAIResponse && ActiveBubble && ActiveBubble == WaitingAIBubble;
	const bool bFinishedIncorrectAIResponse =
		bFinishedAIResponse
		&& bPendingAIResponseAppliesPenalty
		&& !bCorrectAnswerPending;

	if (ActiveBubble)
	{
		ActiveBubble->OnTypingUpdated.RemoveDynamic(this, &ThisClass::HandleBubbleTypingUpdated);
		ActiveBubble->OnTypingFinished.RemoveDynamic(this, &ThisClass::HandleBubbleTypingFinished);
		ActiveBubble = nullptr;
	}
	ClearActiveSpeakerVisual();

	if (bFinishedAIWaitingText)
	{
		bTypingAIWaitingText = false;
	}

	if (bFinishedAIResponse)
	{
		bTypingAIResponse = false;
		bPendingAIResponseAppliesPenalty = false;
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
		if (ApplyIncorrectAnswerTimePenalty())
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

	if (IsEndlessMode())
	{
		return;
	}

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

	if (RejectPromptContainingAnswer(Prompt))
	{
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
		USoundSubsystem::Get(this).PlaySFXByName(TEXT("ChatRequestedSFX"));
		OpenAISubsystem->SendPromptWithInstructions(
			Prompt,
			CurrentAICharacterInstructions
		);
	}
	else
	{
		bWaitingForAIResponse = false;
		ResolveFailedAIResponse();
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

bool UNGJChatWidget::DoesPromptContainAnswer(const FString& Prompt) const
{
	const FString Answer = CurrentAnswerWord.TrimStartAndEnd();
	return !Answer.IsEmpty() && Prompt.Contains(Answer, ESearchCase::IgnoreCase);
}

bool UNGJChatWidget::RejectPromptContainingAnswer(const FString& Prompt)
{
	if (!DoesPromptContainAnswer(Prompt) || !ChatInputBox)
	{
		return false;
	}

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().ClearKeyboardFocus(EFocusCause::Cleared);
	}
	ChatInputBox->SetText(FText::GetEmpty());

	ShowChatInputError(
		FText::FromString(TEXT("정답이 포함된 문장은 입력할 수 없습니다"))
	);

	const bool bStageEnded = ApplyIncorrectAnswerTimePenalty();
	if (!bStageEnded)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(ChatInputFocusRestoreTimerHandle);
			ChatInputFocusRestoreTimerHandle = World->GetTimerManager().SetTimerForNextTick(
				this,
				&ThisClass::RestoreChatInputAfterRejection
			);
		}
		else
		{
			RestoreChatInputAfterRejection();
		}
	}

	return true;
}

void UNGJChatWidget::RestoreChatInputAfterRejection()
{
	if (!IsChatInputActive())
	{
		return;
	}

	FocusChatInput();

	const TSharedRef<SEditableText> SlateEditableText =
		StaticCastSharedRef<SEditableText>(ChatInputBox->TakeWidget());
	SlateEditableText->EnableTextInputMethodContext();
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
	BubbleSlot->SetPadding(FMargin(
		BubbleSidePadding,
		0.0f,
		BubbleSidePadding,
		BubbleSpacing
	));

	const FString AnswerWordForBubble =
		Message.Speaker == ENGJChatSpeaker::AI
		&& IsCorrectAIResponse(Message.Text.ToString())
			? CurrentAnswerWord
			: FString();
	Bubble->ConfigureMessage(
		Message,
		TypingInterval,
		AnswerWordForBubble
	);
	Bubble->OnTypingUpdated.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingUpdated);
	Bubble->OnTypingFinished.AddUniqueDynamic(this, &ThisClass::HandleBubbleTypingFinished);

	if (bApplySuccessBackgroundOnNextMessage && bPlayingCorrectAnswerMessages)
	{
		bApplySuccessBackgroundOnNextMessage = false;
		ShowSuccessBackground();
	}

	ConversationScrollBox->ScrollToEnd();
	SetActiveSpeakerVisual(Message.Speaker);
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
		StartStageCountdown();
		if (!bGameFinished)
		{
			FocusChatInput();
		}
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

void UNGJChatWidget::StartStageCountdown()
{
	if (bStageTimerStarted
		|| bGameFinished
		|| CurrentStageIndex == INDEX_NONE)
	{
		return;
	}

	bStageTimerStarted = true;
	if (RemainingTime <= 0 || !GetWorld())
	{
		FinishStageByTimeout();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		StageCountdownTimerHandle,
		this,
		&ThisClass::AdvanceStageCountdown,
		FMath::Max(0.01f, TimerUpdateInterval),
		true
	);
}

void UNGJChatWidget::AdvanceStageCountdown()
{
	if (bGameFinished)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(StageCountdownTimerHandle);
		}
		return;
	}

	RemainingTime = FMath::Max(
		0.0f,
		RemainingTime - FMath::Max(0.01f, TimerUpdateInterval)
	);
	UpdateTimerBar();

	if (RemainingTime <= 0)
	{
		FinishStageByTimeout();
	}
}

void UNGJChatWidget::UpdateTimerBar()
{
	if (!TimerBar)
	{
		return;
	}

	const float TimeRatio = CurrentTimeLimit > 0
		? RemainingTime / static_cast<float>(CurrentTimeLimit)
		: 0.0f;
	const float ClampedTimeRatio = FMath::Clamp(TimeRatio, 0.0f, 1.0f);

	TimerBar->SetPercent(ClampedTimeRatio);
	TimerBar->SetFillColorAndOpacity(
		FLinearColor::LerpUsingHSV(
			TimerEndColor,
			TimerStartColor,
			ClampedTimeRatio
		)
	);
}

void UNGJChatWidget::UpdateScoreText()
{
	if (!ScoreText)
	{
		return;
	}

	const int32 TotalScore = UScoreSubsystem::Get(this).GetTotalScore();
	ScoreText->SetText(
		FText::Format(
			FText::FromString(TEXT("{0}점")),
			FText::AsNumber(TotalScore)
		)
	);
}

void UNGJChatWidget::FinishStageByTimeout()
{
	if (bGameFinished)
	{
		return;
	}

	bGameFinished = true;
	bStageTimerStarted = false;
	bCorrectAnswerPending = false;
	bWaitingForAIResponse = false;
	bAIWaitingBubblePending = false;
	bTypingAIWaitingText = false;
	bTypingAIResponse = false;
	bAIResponseDelayElapsed = false;
	bPendingAIResponseAppliesPenalty = false;
	PendingAIResponseText = FText::GetEmpty();
	SetPromptInputActive(false);

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(StageCountdownTimerHandle);
		TimerManager.ClearTimer(NextMessageTimerHandle);
		TimerManager.ClearTimer(PromptActivationTimerHandle);
		TimerManager.ClearTimer(AIResponseDelayTimerHandle);
		TimerManager.ClearTimer(AIWaitingBubbleTimerHandle);
		TimerManager.ClearTimer(CorrectAnswerTimerHandle);
	}

	if (ActiveBubble)
	{
		ActiveBubble->OnTypingUpdated.RemoveDynamic(
			this,
			&ThisClass::HandleBubbleTypingUpdated
		);
		ActiveBubble->OnTypingFinished.RemoveDynamic(
			this,
			&ThisClass::HandleBubbleTypingFinished
		);
		ActiveBubble->StopTyping();
		ActiveBubble = nullptr;
	}

	WaitingAIBubble = nullptr;
	WaitingAIMessageIndex = INDEX_NONE;
	ClearActiveSpeakerVisual();

	if (OpenAISubsystem)
	{
		OpenAISubsystem->ResetConversation();
	}

	if (IsEndlessMode() && EndlessModeSubsystem)
	{
		EndlessModeSubsystem->EndCurrentRound();
		ShowFailureBackground();

		const float ResultDelay = FMath::Max(
			0.0f,
			EndlessModeSubsystem->GetConfiguration().FailImageDisplayDuration
		);
		if (ResultDelay <= 0.0f || !GetWorld())
		{
			CompleteEndlessModeAfterTimeout();
			return;
		}

		GetWorld()->GetTimerManager().SetTimer(
			EndlessTransitionTimerHandle,
			this,
			&ThisClass::CompleteEndlessModeAfterTimeout,
			ResultDelay,
			false
		);
		return;
	}

	ShowFailureBackground();
	ScheduleStageTimeoutCompletion();
}

void UNGJChatWidget::CompleteEndlessModeAfterTimeout()
{
	if (!IsEndlessMode() || !EndlessModeSubsystem)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EndlessTransitionTimerHandle);
	}

	OnEndlessModeFinished.Broadcast(
		UScoreSubsystem::Get(this).GetTotalScore()
	);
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
		&& NormalizedResponse.Contains(
			NormalizedAnswer,
			ESearchCase::IgnoreCase
		);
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
		World->GetTimerManager().ClearTimer(StageCountdownTimerHandle);
	}

	if (IsEndlessMode() && EndlessModeSubsystem)
	{
		bStageTimerStarted = false;
		bCorrectAnswerPending = false;
		bWaitingForAIResponse = false;
		SetPromptInputActive(false);

		if (!EndlessModeSubsystem->CompleteCurrentRound())
		{
			return;
		}

		UScoreSubsystem& ScoreSubsystem = UScoreSubsystem::Get(this);
		const int32 CurrentRound = EndlessModeSubsystem->GetCurrentRound();
		const float ScoreMultiplier =
			EndlessModeSubsystem->GetConfiguration().GetScoreMultiplierForRound(
				CurrentRound
			);
		const int32 EarnedScore = ScoreSubsystem.AddTimeScore(
			CurrentTimeLimit,
			RemainingTime,
			ScoreMultiplier
		);
		UpdateScoreText();
		UE_LOG(
			LogTemp,
			Log,
			TEXT("Endless round %d score: +%d (x%.2f), total=%d, time=%.1f/%d"),
			CurrentRound,
			EarnedScore,
			ScoreMultiplier,
			ScoreSubsystem.GetTotalScore(),
			RemainingTime,
			CurrentTimeLimit
		);

		RestoreDefaultBackground();
		const float NextRoundDelay = FMath::Max(
			0.0f,
			EndlessModeSubsystem->GetConfiguration().NextRoundPopupDelay
		);
		if (NextRoundDelay <= 0.0f || !GetWorld())
		{
			StartNextEndlessRound();
			return;
		}

		GetWorld()->GetTimerManager().SetTimer(
			EndlessTransitionTimerHandle,
			FTimerDelegate::CreateWeakLambda(
				this,
				[this]()
				{
					StartNextEndlessRound();
				}
			),
			NextRoundDelay,
			false
		);
		return;
	}

	bGameFinished = true;
	bStageTimerStarted = false;
	bCorrectAnswerPending = false;
	SetPromptInputActive(false);

	UScoreSubsystem& ScoreSubsystem = UScoreSubsystem::Get(this);
	const int32 EarnedScore = ScoreSubsystem.AddTimeScore(
		CurrentTimeLimit,
		RemainingTime
	);
	UpdateScoreText();
	UE_LOG(
		LogTemp,
		Log,
		TEXT("Stage score: %d, time=%.1f/%d"),
		EarnedScore,
		RemainingTime,
		CurrentTimeLimit
	);
	OnCorrectAnswerFound.Broadcast(CurrentAnswerWord, ScoreSubsystem.GetTotalScore());
}

bool UNGJChatWidget::ApplyIncorrectAnswerTimePenalty()
{
	if (bGameFinished)
	{
		return true;
	}

	const float PreviousRemainingTime = RemainingTime;
	const int32 Penalty = FMath::Max(0, CurrentIncorrectAnswerTimePenalty);
	RemainingTime = FMath::Max(
		0.0f,
		RemainingTime - Penalty
	);
	UE_LOG(
		LogTemp,
		Log,
		TEXT("Incorrect answer timer penalty: %.1f -> %.1f (-%d)"),
		PreviousRemainingTime,
		RemainingTime,
		Penalty
	);
	UpdateTimerBar();

	if (RemainingTime > 0)
	{
		return false;
	}

	FinishStageByTimeout();
	return true;
}

void UNGJChatWidget::ScheduleStageTimeoutCompletion()
{
	if (StageTimeoutResultDelay <= 0.0f || !GetWorld())
	{
		CompleteStageTimeout();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		StageTimeoutResultTimerHandle,
		this,
		&ThisClass::CompleteStageTimeout,
		StageTimeoutResultDelay,
		false
	);
}

void UNGJChatWidget::CompleteStageTimeout()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StageTimeoutResultTimerHandle);
	}

	OnStageTimedOut.Broadcast(UScoreSubsystem::Get(this).GetTotalScore());
}
