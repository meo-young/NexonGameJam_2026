#include "NGJTitleWidget.h"

#include "Components/Button.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Input/Reply.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Subsystem/NGJLevelTransitionSubsystem.h"
#include "UI/Description/NGJDescriptionWidget.h"
#include "UI/Menu/NGJMainMenuWidget.h"
#include "UI/Name/NGJNameWidget.h"
#include "UObject/ConstructorHelpers.h"

UNGJTitleWidget::UNGJTitleWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	StageSelectLevel = TSoftObjectPtr<UWorld>(
		FSoftObjectPath(TEXT("/Game/_Nexon/Map/LV_StageSelector.LV_StageSelector"))
	);

	static ConstructorHelpers::FClassFinder<UNGJNameWidget> NameWidgetFinder(
		TEXT("/Game/_Nexon/Blueprint/UI/WBP_Name")
	);
	if (NameWidgetFinder.Succeeded())
	{
		NameWidgetClass = NameWidgetFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UNGJDescriptionWidget> DescriptionWidgetFinder(
		TEXT("/Game/_Nexon/Blueprint/UI/WBP_Description")
	);
	if (DescriptionWidgetFinder.Succeeded())
	{
		DescriptionWidgetClass = DescriptionWidgetFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UNGJMainMenuWidget> MainMenuWidgetFinder(
		TEXT("/Game/_Nexon/Blueprint/UI/WBP_MainMenu")
	);
	if (MainMenuWidgetFinder.Succeeded())
	{
		MainMenuWidgetClass = MainMenuWidgetFinder.Class;
	}
}

void UNGJTitleWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(StartButton && DescriptionButton && ExitButton && SettingButton))
	{
		return;
	}

	StartButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleStartButtonClicked
	);
	StartButton->OnHovered.AddUniqueDynamic(
		this,
		&ThisClass::HandleStartButtonHovered
	);
	StartButton->OnUnhovered.AddUniqueDynamic(
		this,
		&ThisClass::HandleStartButtonUnhovered
	);
	DescriptionButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleDescriptionButtonClicked
	);
	DescriptionButton->OnHovered.AddUniqueDynamic(
		this,
		&ThisClass::HandleDescriptionButtonHovered
	);
	DescriptionButton->OnUnhovered.AddUniqueDynamic(
		this,
		&ThisClass::HandleDescriptionButtonUnhovered
	);
	ExitButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleExitButtonClicked
	);
	ExitButton->OnHovered.AddUniqueDynamic(
		this,
		&ThisClass::HandleExitButtonHovered
	);
	ExitButton->OnUnhovered.AddUniqueDynamic(
		this,
		&ThisClass::HandleExitButtonUnhovered
	);
	SettingButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleSettingButtonClicked
	);
}

void UNGJTitleWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	ApplyTitleInputMode();
	ResetButtonVisualStates();
}

void UNGJTitleWidget::NativeDestruct()
{
	if (StartButton)
	{
		StartButton->OnClicked.RemoveDynamic(
			this,
			&ThisClass::HandleStartButtonClicked
		);
		StartButton->OnHovered.RemoveDynamic(
			this,
			&ThisClass::HandleStartButtonHovered
		);
		StartButton->OnUnhovered.RemoveDynamic(
			this,
			&ThisClass::HandleStartButtonUnhovered
		);
	}
	if (DescriptionButton)
	{
		DescriptionButton->OnClicked.RemoveDynamic(
			this,
			&ThisClass::HandleDescriptionButtonClicked
		);
		DescriptionButton->OnHovered.RemoveDynamic(
			this,
			&ThisClass::HandleDescriptionButtonHovered
		);
		DescriptionButton->OnUnhovered.RemoveDynamic(
			this,
			&ThisClass::HandleDescriptionButtonUnhovered
		);
	}
	if (ExitButton)
	{
		ExitButton->OnClicked.RemoveDynamic(
			this,
			&ThisClass::HandleExitButtonClicked
		);
		ExitButton->OnHovered.RemoveDynamic(
			this,
			&ThisClass::HandleExitButtonHovered
		);
		ExitButton->OnUnhovered.RemoveDynamic(
			this,
			&ThisClass::HandleExitButtonUnhovered
		);
	}
	if (SettingButton)
	{
		SettingButton->OnClicked.RemoveDynamic(
			this,
			&ThisClass::HandleSettingButtonClicked
		);
	}

	if (DescriptionWidgetInstance)
	{
		DescriptionWidgetInstance->RemoveFromParent();
		DescriptionWidgetInstance = nullptr;
	}

	if (MainMenuWidgetInstance)
	{
		MainMenuWidgetInstance->OnSettingsConfirmed.RemoveDynamic(
			this,
			&ThisClass::HandleSettingsConfirmed
		);
		MainMenuWidgetInstance->RemoveFromParent();
		MainMenuWidgetInstance = nullptr;
	}

	if (NameWidgetInstance)
	{
		NameWidgetInstance->OnPlayerNameConfirmed.RemoveDynamic(
			this,
			&ThisClass::HandlePlayerNameConfirmed
		);
		NameWidgetInstance->RemoveFromParent();
		NameWidgetInstance = nullptr;
	}

	Super::NativeDestruct();
}

FReply UNGJTitleWidget::NativeOnMouseButtonDown(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent
)
{
	ApplyTitleInputMode();
	return FReply::Handled();
}

void UNGJTitleWidget::HandleStartButtonClicked()
{
	if (NameWidgetInstance && NameWidgetInstance->IsInViewport())
	{
		return;
	}

	if (StageSelectLevel.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("스테이지 선택 레벨이 설정되지 않았습니다."));
		return;
	}

	if (!ensureMsgf(
		NameWidgetClass,
		TEXT("TitleWidget NameWidgetClass is not configured.")
	))
	{
		return;
	}

	NameWidgetInstance = CreateWidget<UNGJNameWidget>(
		GetOwningPlayer(),
		NameWidgetClass
	);
	if (!ensure(NameWidgetInstance))
	{
		return;
	}

	NameWidgetInstance->OnPlayerNameConfirmed.AddUniqueDynamic(
		this,
		&ThisClass::HandlePlayerNameConfirmed
	);
	NameWidgetInstance->AddToViewport(100);
	SetMenuButtonsEnabled(false);
	ResetButtonVisualStates();

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(NameWidgetInstance->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerController->SetInputMode(InputMode);
		PlayerController->SetShowMouseCursor(true);
	}

	NameWidgetInstance->FocusNameInput();
}

void UNGJTitleWidget::HandlePlayerNameConfirmed(FString PlayerName)
{
	if (NameWidgetInstance)
	{
		NameWidgetInstance->OnPlayerNameConfirmed.RemoveDynamic(
			this,
			&ThisClass::HandlePlayerNameConfirmed
		);
		NameWidgetInstance = nullptr;
	}

	if (StageSelectLevel.IsNull())
	{
		SetMenuButtonsEnabled(true);
		ApplyTitleInputMode();
		return;
	}

	if (!UNGJLevelTransitionSubsystem::Get(this).TransitionToLevel(
		StageSelectLevel,
		TransitionFadeOutDuration,
		TransitionFadeInDuration
	))
	{
		SetMenuButtonsEnabled(true);
		ApplyTitleInputMode();
	}
}

void UNGJTitleWidget::HandleDescriptionButtonClicked()
{
	if (DescriptionWidgetInstance && DescriptionWidgetInstance->IsInViewport())
	{
		return;
	}

	if (!ensureMsgf(
		DescriptionWidgetClass,
		TEXT("TitleWidget의 DescriptionWidgetClass가 설정되지 않았습니다.")
	))
	{
		return;
	}

	DescriptionWidgetInstance = CreateWidget<UNGJDescriptionWidget>(
		GetOwningPlayer(),
		DescriptionWidgetClass
	);
	if (!ensure(DescriptionWidgetInstance))
	{
		return;
	}

	ResetButtonVisualStates();
	DescriptionWidgetInstance->AddToViewport(100);
}

void UNGJTitleWidget::HandleSettingButtonClicked()
{
	if (MainMenuWidgetInstance && MainMenuWidgetInstance->IsInViewport())
	{
		return;
	}

	if (!ensureMsgf(
		MainMenuWidgetClass,
		TEXT("TitleWidget의 MainMenuWidgetClass가 설정되지 않았습니다.")
	))
	{
		return;
	}

	MainMenuWidgetInstance = CreateWidget<UNGJMainMenuWidget>(
		GetOwningPlayer(),
		MainMenuWidgetClass
	);
	if (!ensure(MainMenuWidgetInstance))
	{
		return;
	}

	MainMenuWidgetInstance->OnSettingsConfirmed.AddUniqueDynamic(
		this,
		&ThisClass::HandleSettingsConfirmed
	);
	MainMenuWidgetInstance->AddToViewport(100);

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(MainMenuWidgetInstance->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerController->SetInputMode(InputMode);
		PlayerController->SetShowMouseCursor(true);
	}
}

void UNGJTitleWidget::HandleSettingsConfirmed()
{
	if (MainMenuWidgetInstance)
	{
		MainMenuWidgetInstance->OnSettingsConfirmed.RemoveDynamic(
			this,
			&ThisClass::HandleSettingsConfirmed
		);
		MainMenuWidgetInstance = nullptr;
	}

	ApplyTitleInputMode();
}

void UNGJTitleWidget::HandleExitButtonClicked()
{
	SetMenuButtonsEnabled(false);

	UKismetSystemLibrary::QuitGame(
		this,
		GetOwningPlayer(),
		EQuitPreference::Quit,
		false
	);
}

void UNGJTitleWidget::HandleStartButtonHovered()
{
	ApplyButtonVisualState(StartButton, true);
}

void UNGJTitleWidget::HandleStartButtonUnhovered()
{
	ApplyButtonVisualState(StartButton, false);
}

void UNGJTitleWidget::HandleDescriptionButtonHovered()
{
	ApplyButtonVisualState(DescriptionButton, true);
}

void UNGJTitleWidget::HandleDescriptionButtonUnhovered()
{
	ApplyButtonVisualState(DescriptionButton, false);
}

void UNGJTitleWidget::HandleExitButtonHovered()
{
	ApplyButtonVisualState(ExitButton, true);
}

void UNGJTitleWidget::HandleExitButtonUnhovered()
{
	ApplyButtonVisualState(ExitButton, false);
}

void UNGJTitleWidget::SetMenuButtonsEnabled(const bool bEnabled)
{
	if (StartButton)
	{
		StartButton->SetIsEnabled(bEnabled);
	}
	if (DescriptionButton)
	{
		DescriptionButton->SetIsEnabled(bEnabled);
	}
	if (ExitButton)
	{
		ExitButton->SetIsEnabled(bEnabled);
	}
	if (SettingButton)
	{
		SettingButton->SetIsEnabled(bEnabled);
	}
}

void UNGJTitleWidget::ApplyButtonVisualState(
	UButton* Button,
	const bool bHovered
)
{
	if (!Button)
	{
		return;
	}

	const float Opacity = bHovered
		? HoveredButtonOpacity
		: NormalButtonOpacity;
	const float Scale = bHovered
		? HoveredButtonScale
		: NormalButtonScale;

	Button->SetRenderOpacity(FMath::Clamp(Opacity, 0.0f, 1.0f));
	Button->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Button->SetRenderScale(FVector2D(FMath::Max(Scale, 0.0f)));
}

void UNGJTitleWidget::ResetButtonVisualStates()
{
	ApplyButtonVisualState(StartButton, false);
	ApplyButtonVisualState(DescriptionButton, false);
	ApplyButtonVisualState(ExitButton, false);
}

void UNGJTitleWidget::ApplyTitleInputMode()
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!PlayerController && GetWorld())
	{
		PlayerController = GetWorld()->GetFirstPlayerController();
	}
	if (!PlayerController)
	{
		return;
	}

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PlayerController->SetInputMode(InputMode);
	PlayerController->SetShowMouseCursor(true);
	PlayerController->DefaultMouseCursor = EMouseCursor::Default;
	PlayerController->CurrentMouseCursor = EMouseCursor::Default;

	if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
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
