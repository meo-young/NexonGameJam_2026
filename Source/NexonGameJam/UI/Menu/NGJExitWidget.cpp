#include "NGJExitWidget.h"

#include "Components/Button.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"

void UNGJExitWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	if (!ensure(YesButton && NoButton))
	{
		return;
	}

	YesButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleYesButtonClicked);
	NoButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleNoButtonClicked);
}

void UNGJExitWidget::NativeDestruct()
{
	if (YesButton)
	{
		YesButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleYesButtonClicked);
	}

	if (NoButton)
	{
		NoButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleNoButtonClicked);
	}

	Super::NativeDestruct();
}

FReply UNGJExitWidget::NativeOnPreviewKeyDown(
	const FGeometry& InGeometry,
	const FKeyEvent& InKeyEvent
)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		HandleNoButtonClicked();
		return FReply::Handled();
	}

	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UNGJExitWidget::HandleYesButtonClicked()
{
	YesButton->SetIsEnabled(false);
	NoButton->SetIsEnabled(false);

	UKismetSystemLibrary::QuitGame(
		this,
		GetOwningPlayer(),
		EQuitPreference::Quit,
		false
	);
}

void UNGJExitWidget::HandleNoButtonClicked()
{
	OnExitCancelled.Broadcast();
	RemoveFromParent();
}
