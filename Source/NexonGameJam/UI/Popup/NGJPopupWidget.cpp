#include "NGJPopupWidget.h"

#include "Components/RichTextBlock.h"
#include "Engine/World.h"
#include "Subsystem/NGJLevelTransitionSubsystem.h"
#include "Subsystem/SoundSubsystem.h"
#include "TimerManager.h"

namespace
{
	constexpr float PopupUpdateInterval = 1.0f / 60.0f;
}

void UNGJPopupWidget::PlayPopup(const FString& AnswerWord)
{
	if (!PopupText)
	{
		OnPopupFinished.Broadcast();
		RemoveFromParent();
		return;
	}

	FString EscapedAnswer = AnswerWord.TrimStartAndEnd();
	EscapedAnswer.ReplaceInline(TEXT("&"), TEXT("&amp;"));
	EscapedAnswer.ReplaceInline(TEXT("<"), TEXT("&lt;"));
	EscapedAnswer.ReplaceInline(TEXT(">"), TEXT("&gt;"));

	PopupText->SetText(FText::FromString(FString::Printf(
		TEXT("상대방이 '<Answer>%s</>'를 말하게 하세요"),
		*EscapedAnswer
	)));

	SetVisibility(ESlateVisibility::Visible);
	SetRenderOpacity(0.0f);
	PopupElapsedTime = -1.0f;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PopupTimerHandle);
		World->GetTimerManager().SetTimer(
			PopupTimerHandle,
			this,
			&ThisClass::UpdatePopup,
			PopupUpdateInterval,
			true
		);
	}
}

void UNGJPopupWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PopupTimerHandle);
	}

	Super::NativeDestruct();
}

void UNGJPopupWidget::UpdatePopup()
{
	// The popup begins only after the level transition's fade-in has ended.
	if (PopupElapsedTime < 0.0f)
	{
		if (UNGJLevelTransitionSubsystem::Get(this).IsTransitioning())
		{
			return;
		}

		PopupElapsedTime = 0.0f;
		USoundSubsystem::Get(this).PlaySFXByName(TEXT("PopupShowed"));
	}
	else
	{
		PopupElapsedTime += PopupUpdateInterval;
	}

	const float SafeFadeDuration = FMath::Max(0.0f, FadeDuration);
	const float SafeHoldDuration = FMath::Max(0.0f, HoldDuration);
	const float SafeGameStartDelay = FMath::Max(0.0f, GameStartDelay);
	const float FadeInEnd = SafeFadeDuration;
	const float HoldEnd = FadeInEnd + SafeHoldDuration;
	const float FadeOutEnd = HoldEnd + SafeFadeDuration;

	if (PopupElapsedTime < FadeInEnd)
	{
		const float Progress = SafeFadeDuration <= KINDA_SMALL_NUMBER
			? 1.0f
			: PopupElapsedTime / SafeFadeDuration;
		SetRenderOpacity(FMath::SmoothStep(0.0f, 1.0f, Progress));
	}
	else if (PopupElapsedTime < HoldEnd)
	{
		SetRenderOpacity(1.0f);
	}
	else if (PopupElapsedTime < FadeOutEnd)
	{
		const float Progress = SafeFadeDuration <= KINDA_SMALL_NUMBER
			? 1.0f
			: (PopupElapsedTime - HoldEnd) / SafeFadeDuration;
		SetRenderOpacity(1.0f - FMath::SmoothStep(0.0f, 1.0f, Progress));
	}
	else
	{
		SetRenderOpacity(0.0f);
		SetVisibility(ESlateVisibility::Collapsed);
	}

	if (PopupElapsedTime < FadeOutEnd + SafeGameStartDelay)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PopupTimerHandle);
	}

	OnPopupFinished.Broadcast();
	RemoveFromParent();
}
