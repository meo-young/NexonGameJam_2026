#include "NGJPlayerController.h"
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

	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	SetShowMouseCursor(false);
	DefaultMouseCursor = EMouseCursor::None;
	CurrentMouseCursor = EMouseCursor::None;

	// UIOnly가 마우스 캡처를 풀어 PIE에서 OS 커서가 드러납니다.
	// 뷰포트에 마우스를 실제로 캡처 요청해 OS 커서를 숨깁니다. (키보드 포커스와는 별개)
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UGameViewportClient* ViewportClient = LP->ViewportClient)
		{
			ViewportClient->SetHideCursorDuringCapture(true);
			ViewportClient->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently);

			if (TSharedPtr<SViewport> ViewportWidget = ViewportClient->GetGameViewportWidget())
			{
				LP->GetSlateOperations().CaptureMouse(ViewportWidget.ToSharedRef());
			}
		}
	}

	ChatWidgetInstance->FocusChatInput();
}
