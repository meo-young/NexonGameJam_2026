#include "NGJVignetteWidget.h"

#include "Components/Image.h"

void UNGJVignetteWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::Collapsed);

	if (!ensure(VignetteImage))
	{
		return;
	}

	FinishVignette();
}

void UNGJVignetteWidget::NativeTick(
	const FGeometry& MyGeometry,
	const float InDeltaTime
)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!VignetteImage || FadePhase == EVignetteFadePhase::Idle)
	{
		return;
	}

	FadeElapsed += FMath::Max(0.0f, InDeltaTime);

	if (FadePhase == EVignetteFadePhase::FadingIn)
	{
		const float Progress = FadeInDuration <= KINDA_SMALL_NUMBER
			? 1.0f
			: FMath::Clamp(FadeElapsed / FadeInDuration, 0.0f, 1.0f);

		SetVignetteOpacity(FMath::Lerp(FadeStartOpacity, 1.0f, Progress));

		if (Progress >= 1.0f)
		{
			BeginFadeOut();
		}
		return;
	}

	const float Progress = FadeOutDuration <= KINDA_SMALL_NUMBER
		? 1.0f
		: FMath::Clamp(FadeElapsed / FadeOutDuration, 0.0f, 1.0f);

	SetVignetteOpacity(1.0f - Progress);

	if (Progress >= 1.0f)
	{
		FinishVignette();
	}
}

void UNGJVignetteWidget::NativeDestruct()
{
	FinishVignette();
	Super::NativeDestruct();
}

void UNGJVignetteWidget::PlayVignette()
{
	if (!VignetteImage)
	{
		return;
	}

	SetVisibility(ESlateVisibility::HitTestInvisible);
	FadeStartOpacity = VignetteImage->GetRenderOpacity();
	FadeElapsed = 0.0f;
	FadePhase = EVignetteFadePhase::FadingIn;

	if (FadeInDuration <= KINDA_SMALL_NUMBER)
	{
		SetVignetteOpacity(1.0f);
		BeginFadeOut();
	}
}

void UNGJVignetteWidget::SetVignetteOpacity(const float Opacity)
{
	if (VignetteImage)
	{
		VignetteImage->SetRenderOpacity(FMath::Clamp(Opacity, 0.0f, 1.0f));
	}
}

void UNGJVignetteWidget::BeginFadeOut()
{
	SetVignetteOpacity(1.0f);
	FadeElapsed = 0.0f;
	FadePhase = EVignetteFadePhase::FadingOut;

	if (FadeOutDuration <= KINDA_SMALL_NUMBER)
	{
		FinishVignette();
	}
}

void UNGJVignetteWidget::FinishVignette()
{
	FadePhase = EVignetteFadePhase::Idle;
	FadeElapsed = 0.0f;
	FadeStartOpacity = 0.0f;
	SetVignetteOpacity(0.0f);
	SetVisibility(ESlateVisibility::Collapsed);
}
