#include "NGJExitWidget.h"

#include "Components/Button.h"
#include "Kismet/KismetSystemLibrary.h"

void UNGJExitWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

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
	RemoveFromParent();
}
