#include "NGJPlayerController.h"

#include "Camera/NGJPlayerCameraManager.h"
#include "Containers/Ticker.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/PlayerProfileSubsystem.h"
#include "Subsystem/SoundSubsystem.h"
#include "Subsystem/StageSubsystem.h"
#include "UI/Chat/NGJChatWidget.h"
#include "UI/Menu/NGJExitWidget.h"
#include "UI/Rank/NGJRankStatusWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SViewport.h"

ANGJPlayerController::ANGJPlayerController()
{
	PlayerCameraManagerClass = ANGJPlayerCameraManager::StaticClass();

	static ConstructorHelpers::FClassFinder<UNGJExitWidget> ExitWidgetFinder(
		TEXT("/Game/_Nexon/Blueprint/UI/WBP_Exit")
	);
	if (ExitWidgetFinder.Succeeded())
	{
		ExitWidgetClass = ExitWidgetFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UNGJRankStatusWidget> RankStatusWidgetFinder(
		TEXT("/Game/_Nexon/Blueprint/UI/WBP_RankWin")
	);
	if (RankStatusWidgetFinder.Succeeded())
	{
		RankStatusWidgetClass = RankStatusWidgetFinder.Class;
	}
}

void ANGJPlayerController::ShowExitWidget()
{
	if (IsValid(ExitWidgetInstance) || IsValid(RankStatusWidgetInstance))
	{
		return;
	}

	if (!ensureMsgf(
		ExitWidgetClass,
		TEXT("PlayerController의 ExitWidgetClass가 설정되지 않았습니다.")
	))
	{
		return;
	}

	ExitWidgetInstance = CreateWidget<UNGJExitWidget>(this, ExitWidgetClass);
	if (!ensure(ExitWidgetInstance))
	{
		return;
	}

	ExitWidgetInstance->OnExitCancelled.AddUniqueDynamic(
		this,
		&ThisClass::HandleExitCancelled
	);
	ExitWidgetInstance->AddToViewport(200);
	UGameplayStatics::SetGamePaused(this, true);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ExitWidgetInstance->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}

void ANGJPlayerController::HandleExitCancelled()
{
	if (ExitWidgetInstance)
	{
		ExitWidgetInstance->OnExitCancelled.RemoveDynamic(
			this,
			&ThisClass::HandleExitCancelled
		);
		ExitWidgetInstance = nullptr;
	}

	UGameplayStatics::SetGamePaused(this, false);
	ApplyChatInputMode();
	ScheduleChatFocusRestore();
}

void ANGJPlayerController::BeginPlay()
{
	Super::BeginPlay();

	const UStageSubsystem& StageSubsystem = UStageSubsystem::Get(this);
	const bool bIsEndlessMode =
		StageSubsystem.GetCurrentPlayMode() == ENGJPlayMode::Endless;
	const int32 StageNumber =
		StageSubsystem.GetCurrentStageIndex() + 1;
	const FName StageBGMName = bIsEndlessMode
		? FName(TEXT("Endless"))
		: FName(*FString::Printf(TEXT("S%dBGM"), StageNumber));
	USoundSubsystem::Get(this).PlayBGMByName(StageBGMName);

	ChatWidgetInstance = CreateWidgetInstance<UNGJChatWidget>(ChatWidgetClass);
	if (!ChatWidgetInstance)
	{
		return;
	}

	if (bIsEndlessMode)
	{
		ChatWidgetInstance->OnEndlessModeFinished.AddUniqueDynamic(
			this,
			&ThisClass::HandleEndlessModeFinished
		);
	}
	else
	{
		ChatWidgetInstance->OnCorrectAnswerFound.AddUniqueDynamic(
			this,
			&ThisClass::HandleCorrectAnswerFound
		);
		ChatWidgetInstance->OnStageTimedOut.AddUniqueDynamic(
			this,
			&ThisClass::HandleChatStageTimedOut
		);
	}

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

void ANGJPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		FInputKeyBinding& EscapeBinding = InputComponent->BindKey(
			EKeys::Escape,
			IE_Pressed,
			this,
			&ThisClass::HandleEscapePressed
		);
		EscapeBinding.bExecuteWhenPaused = true;
	}
}

void ANGJPlayerController::HandleEscapePressed()
{
	if (!IsValid(ExitWidgetInstance))
	{
		ShowExitWidget();
		return;
	}

	UNGJExitWidget* WidgetToClose = ExitWidgetInstance;
	HandleExitCancelled();
	WidgetToClose->RemoveFromParent();
}

void ANGJPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ExitWidgetInstance)
	{
		ExitWidgetInstance->OnExitCancelled.RemoveDynamic(
			this,
			&ThisClass::HandleExitCancelled
		);
		ExitWidgetInstance = nullptr;
	}

	if (ChatWidgetInstance)
	{
		ChatWidgetInstance->OnCorrectAnswerFound.RemoveDynamic(
			this,
			&ThisClass::HandleCorrectAnswerFound
		);
		ChatWidgetInstance->OnStageTimedOut.RemoveDynamic(
			this,
			&ThisClass::HandleChatStageTimedOut
		);
		ChatWidgetInstance->OnEndlessModeFinished.RemoveDynamic(
			this,
			&ThisClass::HandleEndlessModeFinished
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
	const int32 Score
)
{
	UE_LOG(
		LogTemp,
		Log,
		TEXT("정답 단어 '%s'를 AI가 말했습니다. 점수: %d"),
		*AnswerWord,
		Score
	);
	PendingScore = FMath::Max(0, Score);

	if (ChatWidgetInstance)
	{
		ChatWidgetInstance->OnCorrectAnswerFound.RemoveDynamic(
			this,
			&ThisClass::HandleCorrectAnswerFound
		);
		ChatWidgetInstance->OnStageTimedOut.RemoveDynamic(
			this,
			&ThisClass::HandleChatStageTimedOut
		);
		ChatWidgetInstance->OnEndlessModeFinished.RemoveDynamic(
			this,
			&ThisClass::HandleEndlessModeFinished
		);
	}

	ApplyChatInputMode();

	const UPlayerProfileSubsystem& PlayerProfileSubsystem =
		UPlayerProfileSubsystem::Get(this);
	ShowRankStatusWidget(
		PlayerProfileSubsystem.HasPlayerName()
			? PlayerProfileSubsystem.GetPlayerName()
			: TEXT("플레이어"),
		ENGJRankStatus::Win
	);
}

void ANGJPlayerController::HandleChatStageTimedOut(const int32 Score)
{
	PendingScore = FMath::Max(0, Score);

	if (ChatWidgetInstance)
	{
		ChatWidgetInstance->OnCorrectAnswerFound.RemoveDynamic(
			this,
			&ThisClass::HandleCorrectAnswerFound
		);
		ChatWidgetInstance->OnStageTimedOut.RemoveDynamic(
			this,
			&ThisClass::HandleChatStageTimedOut
		);
		ChatWidgetInstance->OnEndlessModeFinished.RemoveDynamic(
			this,
			&ThisClass::HandleEndlessModeFinished
		);
	}

	ApplyChatInputMode();
	const UPlayerProfileSubsystem& PlayerProfileSubsystem =
		UPlayerProfileSubsystem::Get(this);
	ShowRankStatusWidget(
		PlayerProfileSubsystem.HasPlayerName()
			? PlayerProfileSubsystem.GetPlayerName()
			: TEXT("플레이어"),
		ENGJRankStatus::Lose,
		false
	);
}

void ANGJPlayerController::HandleEndlessModeFinished(
	const int32 TotalScore
)
{
	PendingScore = FMath::Max(0, TotalScore);

	if (ChatWidgetInstance)
	{
		ChatWidgetInstance->OnCorrectAnswerFound.RemoveDynamic(
			this,
			&ThisClass::HandleCorrectAnswerFound
		);
		ChatWidgetInstance->OnStageTimedOut.RemoveDynamic(
			this,
			&ThisClass::HandleChatStageTimedOut
		);
		ChatWidgetInstance->OnEndlessModeFinished.RemoveDynamic(
			this,
			&ThisClass::HandleEndlessModeFinished
		);
	}

	ApplyChatInputMode();
	const UPlayerProfileSubsystem& PlayerProfileSubsystem =
		UPlayerProfileSubsystem::Get(this);
	ShowRankStatusWidget(
		PlayerProfileSubsystem.HasPlayerName()
			? PlayerProfileSubsystem.GetPlayerName()
			: TEXT("Player"),
		ENGJRankStatus::Win,
		true
	);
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
		PendingScore,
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
