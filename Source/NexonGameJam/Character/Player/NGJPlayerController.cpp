#include "NGJPlayerController.h"

#include "Containers/Ticker.h"
#include "Framework/Application/SlateApplication.h"
#include "Subsystem/SoundSubsystem.h"
#include "Subsystem/StageSubsystem.h"
#include "UI/Chat/NGJChatWidget.h"
#include "UI/Name/NGJNameWidget.h"
#include "UI/Rank/NGJRankStatusWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SViewport.h"

ANGJPlayerController::ANGJPlayerController()
{
	static ConstructorHelpers::FClassFinder<UNGJNameWidget> NameWidgetFinder(
		TEXT("/Game/_Nexon/Blueprint/UI/WBP_Name")
	);
	if (NameWidgetFinder.Succeeded())
	{
		NameWidgetClass = NameWidgetFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UNGJRankStatusWidget> RankStatusWidgetFinder(
		TEXT("/Game/_Nexon/Blueprint/UI/WBP_RankWin")
	);
	if (RankStatusWidgetFinder.Succeeded())
	{
		RankStatusWidgetClass = RankStatusWidgetFinder.Class;
	}
}

void ANGJPlayerController::BeginPlay()
{
	Super::BeginPlay();

	const int32 StageNumber =
		UStageSubsystem::Get(this).GetCurrentStageIndex() + 1;
	const FName StageBGMName(*FString::Printf(TEXT("S%dBGM"), StageNumber));
	USoundSubsystem::Get(this).PlayBGMByName(StageBGMName);

	ChatWidgetInstance = CreateWidgetInstance<UNGJChatWidget>(ChatWidgetClass);
	if (!ChatWidgetInstance)
	{
		return;
	}

	ChatWidgetInstance->OnCorrectAnswerFound.AddUniqueDynamic(
		this,
		&ThisClass::HandleCorrectAnswerFound
	);
	ChatWidgetInstance->OnHPDepleted.AddUniqueDynamic(
		this,
		&ThisClass::HandleChatHPDepleted
	);

	ApplyChatInputMode();
	ChatWidgetInstance->FocusChatInput();

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication& SlateApplication = FSlateApplication::Get();
		ApplicationActivationHandle =
			SlateApplication.OnApplicationActivationStateChanged().AddUObject(
				this,
				&ThisClass::HandleApplicationActivationChanged
			);
		SlateFocusChangingHandle = SlateApplication.OnFocusChanging().AddUObject(
			this,
			&ThisClass::HandleSlateFocusChanging
		);
	}
}

void ANGJPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ChatWidgetInstance)
	{
		ChatWidgetInstance->OnCorrectAnswerFound.RemoveDynamic(
			this,
			&ThisClass::HandleCorrectAnswerFound
		);
		ChatWidgetInstance->OnHPDepleted.RemoveDynamic(
			this,
			&ThisClass::HandleChatHPDepleted
		);
	}

	if (NameWidgetInstance)
	{
		NameWidgetInstance->OnPlayerNameConfirmed.RemoveDynamic(
			this,
			&ThisClass::HandlePlayerNameConfirmed
		);
	}

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication& SlateApplication = FSlateApplication::Get();

		if (ApplicationActivationHandle.IsValid())
		{
			SlateApplication.OnApplicationActivationStateChanged().Remove(
				ApplicationActivationHandle
			);
			ApplicationActivationHandle.Reset();
		}

		if (SlateFocusChangingHandle.IsValid())
		{
			SlateApplication.OnFocusChanging().Remove(SlateFocusChangingHandle);
			SlateFocusChangingHandle.Reset();
		}
	}

	if (FocusRestoreTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(FocusRestoreTickerHandle);
		FocusRestoreTickerHandle.Reset();
	}

	Super::EndPlay(EndPlayReason);
}

void ANGJPlayerController::HandleCorrectAnswerFound(
	const FString AnswerWord,
	const int32 AttemptCount
)
{
	UE_LOG(
		LogTemp,
		Log,
		TEXT("정답 단어 '%s'를 AI가 말했습니다. 시도 횟수: %d"),
		*AnswerWord,
		AttemptCount
	);
	PendingAttemptCount = FMath::Max(AttemptCount, 1);

	if (ChatWidgetInstance)
	{
		ChatWidgetInstance->OnCorrectAnswerFound.RemoveDynamic(
			this,
			&ThisClass::HandleCorrectAnswerFound
		);
		ChatWidgetInstance->OnHPDepleted.RemoveDynamic(
			this,
			&ThisClass::HandleChatHPDepleted
		);
	}

	ApplyChatInputMode();

	if (!ensureMsgf(
		NameWidgetClass,
		TEXT("PlayerController의 NameWidgetClass가 설정되지 않았습니다.")
	))
	{
		return;
	}

	NameWidgetInstance = CreateWidgetInstance<UNGJNameWidget>(
		NameWidgetClass,
		100
	);
	if (!NameWidgetInstance)
	{
		return;
	}

	NameWidgetInstance->OnPlayerNameConfirmed.AddUniqueDynamic(
		this,
		&ThisClass::HandlePlayerNameConfirmed
	);
}

void ANGJPlayerController::HandleChatHPDepleted(const int32 AttemptCount)
{
	PendingAttemptCount = FMath::Max(AttemptCount, 1);

	if (ChatWidgetInstance)
	{
		ChatWidgetInstance->OnCorrectAnswerFound.RemoveDynamic(
			this,
			&ThisClass::HandleCorrectAnswerFound
		);
		ChatWidgetInstance->OnHPDepleted.RemoveDynamic(
			this,
			&ThisClass::HandleChatHPDepleted
		);
	}

	ApplyChatInputMode();
	ShowRankStatusWidget(
		TEXT("플레이어"),
		ENGJRankStatus::Lose,
		false
	);
}

void ANGJPlayerController::HandlePlayerNameConfirmed(FString PlayerName)
{
	if (NameWidgetInstance)
	{
		NameWidgetInstance->OnPlayerNameConfirmed.RemoveDynamic(
			this,
			&ThisClass::HandlePlayerNameConfirmed
		);
		NameWidgetInstance = nullptr;
	}

	ShowRankStatusWidget(PlayerName, ENGJRankStatus::Win);
}

void ANGJPlayerController::ShowRankStatusWidget(
	const FString& PlayerName,
	const ENGJRankStatus RankStatus,
	const bool bSubmitCurrentPlayerRank
)
{
	if (!ensureMsgf(
		RankStatusWidgetClass,
		TEXT("PlayerController의 RankStatusWidgetClass가 설정되지 않았습니다.")
	))
	{
		return;
	}

	RankStatusWidgetInstance = CreateWidget<UNGJRankStatusWidget>(
		this,
		RankStatusWidgetClass
	);
	if (!ensure(RankStatusWidgetInstance))
	{
		return;
	}

	RankStatusWidgetInstance->SetRankStatus(RankStatus);
	RankStatusWidgetInstance->SetShouldSubmitCurrentPlayerRank(
		bSubmitCurrentPlayerRank
	);
	RankStatusWidgetInstance->SetCurrentPlayerData(
		PlayerName,
		PendingAttemptCount,
		UStageSubsystem::Get(this).GetCurrentStageIndex()
	);
	RankStatusWidgetInstance->AddToViewport(100);
	ApplyChatInputMode();
}

void ANGJPlayerController::ApplyChatInputMode()
{
	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	SetShowMouseCursor(true);
	DefaultMouseCursor = EMouseCursor::Default;
	CurrentMouseCursor = EMouseCursor::Default;

	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UGameViewportClient* ViewportClient = LocalPlayer->ViewportClient)
		{
			ViewportClient->SetHideCursorDuringCapture(false);
			ViewportClient->SetMouseCaptureMode(EMouseCaptureMode::NoCapture);
		}
	}

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().ReleaseAllPointerCapture();
	}
}

void ANGJPlayerController::HandleApplicationActivationChanged(const bool bIsActive)
{
	if (!bIsActive)
	{
		if (FocusRestoreTickerHandle.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(FocusRestoreTickerHandle);
			FocusRestoreTickerHandle.Reset();
		}
		return;
	}

	ScheduleChatFocusRestore();
}

void ANGJPlayerController::HandleSlateFocusChanging(
	const FFocusEvent& FocusEvent,
	const FWeakWidgetPath& OldFocusedWidgetPath,
	const TSharedPtr<SWidget>& OldFocusedWidget,
	const FWidgetPath& NewFocusedWidgetPath,
	const TSharedPtr<SWidget>& NewFocusedWidget
)
{
	if (FocusEvent.GetCause() != EFocusCause::Mouse || !IsValid(ChatWidgetInstance))
	{
		return;
	}

	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const UGameViewportClient* ViewportClient = LocalPlayer ? LocalPlayer->ViewportClient : nullptr;
	const TSharedPtr<SViewport> ViewportWidget =
		ViewportClient ? ViewportClient->GetGameViewportWidget() : nullptr;

	if (!ViewportWidget || !NewFocusedWidgetPath.ContainsWidget(ViewportWidget.Get()))
	{
		return;
	}

	ScheduleChatFocusRestore();
}

void ANGJPlayerController::ScheduleChatFocusRestore()
{
	if (FocusRestoreTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(FocusRestoreTickerHandle);
	}

	FocusRestoreTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &ThisClass::RestoreChatFocus),
		FocusRestoreDelay
	);
}

bool ANGJPlayerController::RestoreChatFocus(const float DeltaTime)
{
	FocusRestoreTickerHandle.Reset();

	if (!IsValid(ChatWidgetInstance))
	{
		return false;
	}

	ApplyChatInputMode();

	if (ChatWidgetInstance->IsChatInputActive())
	{
		ChatWidgetInstance->FocusChatInput();
	}

	return false;
}
