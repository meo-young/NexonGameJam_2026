#include "NGJChatBubbleWidget.h"

#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "TimerManager.h"

namespace
{
	bool IsChatBubbleHangulJamo(const TCHAR Character)
	{
		const uint32 CodePoint = static_cast<uint32>(Character);
		return (CodePoint >= 0x1100 && CodePoint <= 0x11FF)
			|| (CodePoint >= 0x3130 && CodePoint <= 0x318F)
			|| (CodePoint >= 0xA960 && CodePoint <= 0xA97F)
			|| (CodePoint >= 0xD7B0 && CodePoint <= 0xD7FF);
	}

	float EstimateJamoLineWidth(const FString& Line, const float FontSize)
	{
		bool bContainsJamo = false;
		float EstimatedWidth = 0.0f;

		for (const TCHAR Character : Line)
		{
			bContainsJamo |= IsChatBubbleHangulJamo(Character);

			if (FChar::IsWhitespace(Character))
			{
				EstimatedWidth += FontSize * 0.35f;
			}
			else if (Character <= 0x7F)
			{
				EstimatedWidth += FontSize * 0.55f;
			}
			else
			{
				EstimatedWidth += FontSize;
			}
		}

		return bContainsJamo ? EstimatedWidth : 0.0f;
	}
}

void UNGJChatBubbleWidget::NativeDestruct()
{
	StopTyping();
	Super::NativeDestruct();
}

void UNGJChatBubbleWidget::ConfigureMessage(const FNGJChatMessage& InMessage, const float InTypingInterval)
{
	FullMessage = InMessage.Text.ToString();
	CurrentCharacterIndex = 0;
	TypingInterval = FMath::Max(0.0f, InTypingInterval);

	OnMessageConfigured(InMessage.Speaker);

	if (MessageText)
	{
		MessageText->SetText(FText::GetEmpty());
		MessageText->SetAutoWrapText(true);
	}

	UpdateBubbleWidth();
}

void UNGJChatBubbleWidget::UpdateBubbleWidth()
{
	if (!MessageText)
	{
		return;
	}

	const float SafeMaxBubbleWidth = FMath::Max(MinBubbleWidth, MaxBubbleWidth);
	const float MaxTextWidth = FMath::Max(1.0f, SafeMaxBubbleWidth - BubbleHorizontalPadding);
	float MeasuredTextWidth = 0.0f;
	float JamoEstimatedWidth = 0.0f;

	// 타자 효과를 시작하기 전에 전체 문장을 한 번 배치하여 실제 Slate Desired Size를 얻습니다.
	MessageText->SetAutoWrapText(false);
	MessageText->SetWrapTextAt(0.0f);
	MessageText->SetText(FText::FromString(FullMessage));
	ForceLayoutPrepass();
	MeasuredTextWidth = MessageText->GetDesiredSize().X;

	if (FSlateApplication::IsInitialized())
	{
		const TSharedRef<FSlateFontMeasure> FontMeasure =
			FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

		TArray<FString> MessageLines;
		FullMessage.ParseIntoArrayLines(MessageLines, false);

		MeasuredTextWidth = 0.0f;
		for (const FString& MessageLine : MessageLines)
		{
			MeasuredTextWidth = FMath::Max(
				MeasuredTextWidth,
				FontMeasure->Measure(MessageLine, MessageText->GetFont()).X
			);
			JamoEstimatedWidth = FMath::Max(
				JamoEstimatedWidth,
				EstimateJamoLineWidth(MessageLine, MessageText->GetFont().Size)
			);
		}
	}

	MeasuredTextWidth = FMath::Max(MeasuredTextWidth, JamoEstimatedWidth);

	// 사용 중인 폰트가 한글 글리프 폭을 반환하지 못하는 경우 글자 수와 폰트 크기로 보정합니다.
	if (MeasuredTextWidth <= 1.0f && !FullMessage.IsEmpty())
	{
		int32 LongestLineLength = 0;
		TArray<FString> MessageLines;
		FullMessage.ParseIntoArrayLines(MessageLines, false);

		for (const FString& MessageLine : MessageLines)
		{
			LongestLineLength = FMath::Max(LongestLineLength, MessageLine.Len());
		}

		MeasuredTextWidth = LongestLineLength * MessageText->GetFont().Size;
	}

	const bool bShouldWrap = MeasuredTextWidth > MaxTextWidth;
	const float DesiredTextWidth = bShouldWrap
		? MaxTextWidth
		: FMath::Min(MaxTextWidth, FMath::Max(1.0f, MeasuredTextWidth + 4.0f));
	const float DesiredBubbleWidth = FMath::Clamp(
		DesiredTextWidth + BubbleHorizontalPadding,
		MinBubbleWidth,
		SafeMaxBubbleWidth
	);

	MessageText->SetText(FText::GetEmpty());
	MessageText->SetAutoWrapText(bShouldWrap);
	MessageText->SetMinDesiredWidth(DesiredTextWidth);
	MessageText->SetWrapTextAt(bShouldWrap ? DesiredTextWidth : 0.0f);

	if (BubbleSizeBox)
	{
		BubbleSizeBox->SetMinDesiredWidth(DesiredBubbleWidth);
		BubbleSizeBox->SetMaxDesiredWidth(DesiredBubbleWidth);
		BubbleSizeBox->SetWidthOverride(DesiredBubbleWidth);
	}

	UE_LOG(
		LogTemp,
		Verbose,
		TEXT("ChatBubble Width - TextLength: %d, Measured: %.1f, Bubble: %.1f, Wrap: %s"),
		FullMessage.Len(),
		MeasuredTextWidth,
		DesiredBubbleWidth,
		bShouldWrap ? TEXT("true") : TEXT("false")
	);
}

void UNGJChatBubbleWidget::StartTyping()
{
	StopTyping();

	if (!MessageText || FullMessage.IsEmpty() || TypingInterval <= 0.0f)
	{
		FinishTyping();
		return;
	}

	TypeNextCharacter();

	if (CurrentCharacterIndex < FullMessage.Len())
	{
		GetWorld()->GetTimerManager().SetTimer(
			TypingTimerHandle,
			this,
			&ThisClass::TypeNextCharacter,
			TypingInterval,
			true
		);
	}
}

void UNGJChatBubbleWidget::StopTyping()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TypingTimerHandle);
	}
}

void UNGJChatBubbleWidget::TypeNextCharacter()
{
	if (!MessageText)
	{
		FinishTyping();
		return;
	}

	CurrentCharacterIndex = FMath::Min(CurrentCharacterIndex + 1, FullMessage.Len());
	MessageText->SetText(FText::FromString(FullMessage.Left(CurrentCharacterIndex)));
	OnTypingUpdated.Broadcast();

	if (CurrentCharacterIndex >= FullMessage.Len())
	{
		FinishTyping();
	}
}

void UNGJChatBubbleWidget::FinishTyping()
{
	StopTyping();
	CurrentCharacterIndex = FullMessage.Len();

	if (MessageText)
	{
		MessageText->SetText(FText::FromString(FullMessage));
	}

	OnTypingUpdated.Broadcast();
	OnTypingFinished.Broadcast();
}
