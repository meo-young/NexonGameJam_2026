#include "NGJPlayerController.h"

#include "Containers/Ticker.h"
#include "Framework/Application/SlateApplication.h"
#include "UI/Chat/NGJChatWidget.h"
#include "Widgets/SViewport.h"

void ANGJPlayerController::BeginPlay()
{
	Super::BeginPlay();

	ChatWidgetInstance = CreateWidgetInstance<UNGJChatWidget>(ChatWidgetClass);
	if (!ChatWidgetInstance)
	{
		return;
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

void ANGJPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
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

void ANGJPlayerController::ApplyChatInputMode()
{
	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	SetShowMouseCursor(false);
	DefaultMouseCursor = EMouseCursor::None;
	CurrentMouseCursor = EMouseCursor::None;

	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UGameViewportClient* ViewportClient = LocalPlayer->ViewportClient)
		{
			ViewportClient->SetHideCursorDuringCapture(true);
			ViewportClient->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently);

			if (TSharedPtr<SViewport> ViewportWidget = ViewportClient->GetGameViewportWidget())
			{
				LocalPlayer->GetSlateOperations().CaptureMouse(ViewportWidget.ToSharedRef());
			}
		}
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
