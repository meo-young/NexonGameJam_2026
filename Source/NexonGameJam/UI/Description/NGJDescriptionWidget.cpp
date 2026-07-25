#include "NGJDescriptionWidget.h"
#include "Components/Button.h"

void UNGJDescriptionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(BackButton))
	{
		return;
	}

	BackButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleBackButtonClicked);
}

void UNGJDescriptionWidget::NativeDestruct()
{
	if (BackButton)
	{
		BackButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleBackButtonClicked);
	}

	Super::NativeDestruct();
}

void UNGJDescriptionWidget::HandleBackButtonClicked()
{
	RemoveFromParent();
}
