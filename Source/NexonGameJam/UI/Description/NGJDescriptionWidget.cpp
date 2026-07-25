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
	BackButton->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleBackButtonHovered);
	BackButton->OnUnhovered.AddUniqueDynamic(this, &ThisClass::HandleBackButtonUnhovered);
	ApplyBackButtonScale(false);
}

void UNGJDescriptionWidget::NativeDestruct()
{
	if (BackButton)
	{
		BackButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleBackButtonClicked);
		BackButton->OnHovered.RemoveDynamic(this, &ThisClass::HandleBackButtonHovered);
		BackButton->OnUnhovered.RemoveDynamic(this, &ThisClass::HandleBackButtonUnhovered);
	}

	Super::NativeDestruct();
}

void UNGJDescriptionWidget::HandleBackButtonClicked()
{
	RemoveFromParent();
}

void UNGJDescriptionWidget::HandleBackButtonHovered()
{
	ApplyBackButtonScale(true);
}

void UNGJDescriptionWidget::HandleBackButtonUnhovered()
{
	ApplyBackButtonScale(false);
}

void UNGJDescriptionWidget::ApplyBackButtonScale(const bool bHovered)
{
	if (!BackButton)
	{
		return;
	}

	const float Scale = bHovered
		? HoveredBackButtonScale
		: NormalBackButtonScale;
	BackButton->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	BackButton->SetRenderScale(FVector2D(FMath::Max(Scale, 0.0f)));
}
