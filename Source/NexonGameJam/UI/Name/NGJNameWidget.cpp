#include "NGJNameWidget.h"

#include "Components/Button.h"
#include "Components/EditableText.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Subsystem/PlayerProfileSubsystem.h"
#include "TimerManager.h"

void UNGJNameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(NameField && ConfirmButton))
	{
		return;
	}

	ConfirmButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleConfirmButtonClicked
	);
	NameField->OnTextCommitted.AddUniqueDynamic(
		this,
		&ThisClass::HandleNameTextCommitted
	);
}

void UNGJNameWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!NameField)
	{
		return;
	}

	NameField->SetText(FText::GetEmpty());

	FocusNameInput();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(this, &ThisClass::FocusNameInput)
		);
	}
}

void UNGJNameWidget::NativeDestruct()
{
	if (ConfirmButton)
	{
		ConfirmButton->OnClicked.RemoveDynamic(
			this,
			&ThisClass::HandleConfirmButtonClicked
		);
	}

	if (NameField)
	{
		NameField->OnTextCommitted.RemoveDynamic(
			this,
			&ThisClass::HandleNameTextCommitted
		);
	}

	Super::NativeDestruct();
}

void UNGJNameWidget::FocusNameInput()
{
	if (!NameField)
	{
		return;
	}

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		NameField->SetUserFocus(PlayerController);
	}
	NameField->SetKeyboardFocus();
}

void UNGJNameWidget::ConfirmPlayerName()
{
	if (!NameField)
	{
		return;
	}

	const FString PlayerName = NameField->GetText().ToString().TrimStartAndEnd();
	UPlayerProfileSubsystem& PlayerProfileSubsystem =
		UPlayerProfileSubsystem::Get(this);

	if (!PlayerProfileSubsystem.SetPlayerName(PlayerName))
	{
		OnInvalidPlayerName();

		if (APlayerController* PlayerController = GetOwningPlayer())
		{
			NameField->SetUserFocus(PlayerController);
		}
		NameField->SetKeyboardFocus();
		return;
	}

	NameField->SetText(FText::FromString(
		PlayerProfileSubsystem.GetPlayerName()
	));

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		if (APlayerState* PlayerState =
			PlayerController->GetPlayerState<APlayerState>())
		{
			PlayerState->SetPlayerName(PlayerProfileSubsystem.GetPlayerName());
		}
	}

	OnPlayerNameConfirmed.Broadcast(PlayerProfileSubsystem.GetPlayerName());
	RemoveFromParent();
}

void UNGJNameWidget::HandleConfirmButtonClicked()
{
	ConfirmPlayerName();
}

void UNGJNameWidget::HandleNameTextCommitted(
	const FText& Text,
	const ETextCommit::Type CommitMethod
)
{
	if (CommitMethod != ETextCommit::OnEnter)
	{
		return;
	}

	ConfirmPlayerName();
}
