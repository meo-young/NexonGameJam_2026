#include "NGJChatBubbleWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/AudioComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/RichTextBlock.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/TextWidgetTypes.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Subsystem/SoundSubsystem.h"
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

	bool IsAnswerComparableCharacter(const TCHAR Character)
	{
		const uint32 CodePoint = static_cast<uint32>(Character);
		const bool bIsHangul =
			(CodePoint >= 0x1100 && CodePoint <= 0x11FF)
			|| (CodePoint >= 0x3130 && CodePoint <= 0x318F)
			|| (CodePoint >= 0xAC00 && CodePoint <= 0xD7A3)
			|| (CodePoint >= 0xA960 && CodePoint <= 0xA97F)
			|| (CodePoint >= 0xD7B0 && CodePoint <= 0xD7FF);

		return FChar::IsAlnum(Character) || bIsHangul;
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

	float MeasureChatLine(
		const FString& Line,
		const FSlateFontMeasure& FontMeasure,
		const FSlateFontInfo& Font
	)
	{
		return FMath::Max(
			FontMeasure.Measure(Line, Font).X,
			EstimateJamoLineWidth(Line, Font.Size)
		);
	}

	FString PreWrapSingleLine(
		const FString& SourceLine,
		const FSlateFontMeasure& FontMeasure,
		const FSlateFontInfo& Font,
		const float MaxLineWidth,
		bool& bOutWrapped
	)
	{
		FString Result;
		FString CurrentLine;

		auto CommitCurrentLine = [&Result, &CurrentLine]()
		{
			if (!Result.IsEmpty())
			{
				Result.AppendChar(TEXT('\n'));
			}
			Result += CurrentLine;
			CurrentLine.Empty();
		};

		int32 CharacterIndex = 0;
		while (CharacterIndex < SourceLine.Len())
		{
			const int32 SeparatorStart = CharacterIndex;
			while (CharacterIndex < SourceLine.Len()
				&& FChar::IsWhitespace(SourceLine[CharacterIndex]))
			{
				++CharacterIndex;
			}

			const FString Separator = SourceLine.Mid(
				SeparatorStart,
				CharacterIndex - SeparatorStart
			);
			const int32 WordStart = CharacterIndex;
			while (CharacterIndex < SourceLine.Len()
				&& !FChar::IsWhitespace(SourceLine[CharacterIndex]))
			{
				++CharacterIndex;
			}

			const FString Word = SourceLine.Mid(WordStart, CharacterIndex - WordStart);
			if (Word.IsEmpty())
			{
				break;
			}

			const FString Candidate = CurrentLine.IsEmpty()
				? Word
				: CurrentLine + Separator + Word;
			if (MeasureChatLine(Candidate, FontMeasure, Font) <= MaxLineWidth)
			{
				CurrentLine = Candidate;
				continue;
			}

			if (!CurrentLine.IsEmpty())
			{
				CommitCurrentLine();
				bOutWrapped = true;
			}

			// 공백 없이 한 단어가 최대 폭을 넘는 경우에만 글자 단위로 나눕니다.
			for (const TCHAR Character : Word)
			{
				const FString CharacterCandidate = CurrentLine + Character;
				if (!CurrentLine.IsEmpty()
					&& MeasureChatLine(CharacterCandidate, FontMeasure, Font) > MaxLineWidth)
				{
					CommitCurrentLine();
					bOutWrapped = true;
				}
				CurrentLine.AppendChar(Character);
			}
		}

		if (!CurrentLine.IsEmpty())
		{
			CommitCurrentLine();
		}

		return Result;
	}

	FString PreWrapMessage(
		const FString& Message,
		const FSlateFontMeasure& FontMeasure,
		const FSlateFontInfo& Font,
		const float MaxLineWidth,
		bool& bOutWrapped
	)
	{
		FString WrappedMessage;
		int32 LineStart = 0;
		bool bFirstLine = true;

		for (int32 CharacterIndex = 0; CharacterIndex <= Message.Len(); ++CharacterIndex)
		{
			if (CharacterIndex < Message.Len() && Message[CharacterIndex] != TEXT('\n'))
			{
				continue;
			}

			FString SourceLine = Message.Mid(LineStart, CharacterIndex - LineStart);
			SourceLine.RemoveFromEnd(TEXT("\r"));

			if (!bFirstLine)
			{
				WrappedMessage.AppendChar(TEXT('\n'));
			}
			bFirstLine = false;
			WrappedMessage += PreWrapSingleLine(
				SourceLine,
				FontMeasure,
				Font,
				MaxLineWidth,
				bOutWrapped
			);
			LineStart = CharacterIndex + 1;
		}

		return WrappedMessage;
	}
}

UNGJChatBubbleWidget::UNGJChatBubbleWidget(
	const FObjectInitializer& ObjectInitializer
)
	: Super(ObjectInitializer)
{
	BubbleLeftTexture = TSoftObjectPtr<UTexture2D>(
		FSoftObjectPath(TEXT("/Game/_Nexon/Texture/UI/T_Bubble_Left.T_Bubble_Left"))
	);
	BubbleMiddleTexture = TSoftObjectPtr<UTexture2D>(
		FSoftObjectPath(TEXT("/Game/_Nexon/Texture/UI/T_Bubble_Middle.T_Bubble_Middle"))
	);
	BubbleRightTexture = TSoftObjectPtr<UTexture2D>(
		FSoftObjectPath(TEXT("/Game/_Nexon/Texture/UI/T_Bubble_Right.T_Bubble_Right"))
	);
}

void UNGJChatBubbleWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	BuildBubbleBackground();
}

void UNGJChatBubbleWidget::NativeDestruct()
{
	StopTyping();
	Super::NativeDestruct();
}

void UNGJChatBubbleWidget::ConfigureMessage(
	const FNGJChatMessage& InMessage,
	const float InTypingInterval,
	const FString& InAnswerWord
)
{
	CurrentSpeaker = InMessage.Speaker;
	FullMessage = InMessage.Text.ToString();
	HighlightAnswerWord = CurrentSpeaker == ENGJChatSpeaker::AI
		? InAnswerWord.TrimStartAndEnd()
		: FString();
	AnswerHighlightStartIndex = INDEX_NONE;
	AnswerHighlightLength = 0;
	CurrentCharacterIndex = 0;
	TypingInterval = FMath::Max(0.0f, InTypingInterval);

	OnMessageConfigured(InMessage.Speaker);
	ApplySpeakerStyle();

	if (MessageText)
	{
		SetMessageText(FString(), false);
		MessageText->SetAutoWrapText(false);
		MessageText->SetWrapTextAt(0.0f);
	}

	UpdateBubbleWidth();
}

void UNGJChatBubbleWidget::BuildBubbleBackground()
{
	if (!WidgetTree || !BubbleSizeBox || !MessageText || BubbleBackground)
	{
		return;
	}

	UTexture2D* LeftTexture = BubbleLeftTexture.LoadSynchronous();
	UTexture2D* MiddleTexture = BubbleMiddleTexture.LoadSynchronous();
	UTexture2D* RightTexture = BubbleRightTexture.LoadSynchronous();
	if (!LeftTexture || !MiddleTexture || !RightTexture)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("3분할 말풍선 텍스처를 불러오지 못했습니다.")
		);
		return;
	}

	MessageText->RemoveFromParent();

	UOverlay* BubbleOverlay = WidgetTree->ConstructWidget<UOverlay>(
		UOverlay::StaticClass(),
		TEXT("GeneratedBubbleOverlay")
	);
	BubbleBackground = WidgetTree->ConstructWidget<UHorizontalBox>(
		UHorizontalBox::StaticClass(),
		TEXT("GeneratedBubbleBackground")
	);
	BubbleLeftImage = WidgetTree->ConstructWidget<UImage>(
		UImage::StaticClass(),
		TEXT("GeneratedBubbleLeft")
	);
	BubbleMiddleImage = WidgetTree->ConstructWidget<UImage>(
		UImage::StaticClass(),
		TEXT("GeneratedBubbleMiddle")
	);
	BubbleRightImage = WidgetTree->ConstructWidget<UImage>(
		UImage::StaticClass(),
		TEXT("GeneratedBubbleRight")
	);

	BubbleLeftImage->SetBrushFromTexture(LeftTexture, true);
	BubbleMiddleImage->SetBrushFromTexture(MiddleTexture, true);
	BubbleRightImage->SetBrushFromTexture(RightTexture, true);

	if (UHorizontalBoxSlot* LeftSlot =
		BubbleBackground->AddChildToHorizontalBox(BubbleLeftImage))
	{
		LeftSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		LeftSlot->SetVerticalAlignment(VAlign_Fill);
	}
	if (UHorizontalBoxSlot* MiddleSlot =
		BubbleBackground->AddChildToHorizontalBox(BubbleMiddleImage))
	{
		MiddleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		MiddleSlot->SetVerticalAlignment(VAlign_Fill);
	}
	if (UHorizontalBoxSlot* RightSlot =
		BubbleBackground->AddChildToHorizontalBox(BubbleRightImage))
	{
		RightSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		RightSlot->SetVerticalAlignment(VAlign_Fill);
	}

	if (UOverlaySlot* BackgroundSlot =
		BubbleOverlay->AddChildToOverlay(BubbleBackground))
	{
		BackgroundSlot->SetHorizontalAlignment(HAlign_Fill);
		BackgroundSlot->SetVerticalAlignment(VAlign_Fill);
	}
	if (UOverlaySlot* TextSlot = BubbleOverlay->AddChildToOverlay(MessageText))
	{
		TextSlot->SetPadding(BubbleTextPadding);
		TextSlot->SetHorizontalAlignment(HAlign_Fill);
		TextSlot->SetVerticalAlignment(VAlign_Top);
	}
	MessageText->SetClipping(EWidgetClipping::ClipToBounds);

	BubbleSizeBox->SetContent(BubbleOverlay);
	ApplySpeakerStyle();
}

void UNGJChatBubbleWidget::ApplySpeakerStyle()
{
	if (BubbleBackground)
	{
		BubbleBackground->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		BubbleBackground->SetRenderScale(FVector2D(
			CurrentSpeaker == ENGJChatSpeaker::Player ? -1.0f : 1.0f,
			1.0f
		));
	}

	if (MessageText)
	{
		MessageText->SetJustification(
			CurrentSpeaker == ENGJChatSpeaker::AI
				? ETextJustify::Right
				: ETextJustify::Left
		);
	}
}

FSlateFontInfo UNGJChatBubbleWidget::GetMessageFont() const
{
	if (const UTextBlock* TextBlock = Cast<UTextBlock>(MessageText))
	{
		return TextBlock->GetFont();
	}

	if (const URichTextBlock* RichTextBlock = Cast<URichTextBlock>(MessageText))
	{
		return RichTextBlock->GetCurrentDefaultTextStyle().Font;
	}

	return FSlateFontInfo();
}

void UNGJChatBubbleWidget::SetMessageText(
	const FString& PlainText,
	const bool bApplyAnswerStyle
)
{
	if (UTextBlock* TextBlock = Cast<UTextBlock>(MessageText))
	{
		TextBlock->SetText(FText::FromString(PlainText));
		return;
	}

	if (URichTextBlock* RichTextBlock = Cast<URichTextBlock>(MessageText))
	{
		const FString DisplayText = bApplyAnswerStyle
			? BuildHighlightedRichText(PlainText)
			: EscapeRichText(PlainText);
		RichTextBlock->SetText(FText::FromString(DisplayText));
	}
}

void UNGJChatBubbleWidget::SetMessageMinDesiredWidth(
	const float MinDesiredWidth
)
{
	if (UTextBlock* TextBlock = Cast<UTextBlock>(MessageText))
	{
		TextBlock->SetMinDesiredWidth(MinDesiredWidth);
	}
	else if (URichTextBlock* RichTextBlock = Cast<URichTextBlock>(MessageText))
	{
		RichTextBlock->SetMinDesiredWidth(MinDesiredWidth);
	}
}

FString UNGJChatBubbleWidget::EscapeRichText(const FString& Text) const
{
	FString EscapedText = Text;
	EscapedText.ReplaceInline(TEXT("&"), TEXT("&amp;"));
	EscapedText.ReplaceInline(TEXT("<"), TEXT("&lt;"));
	EscapedText.ReplaceInline(TEXT(">"), TEXT("&gt;"));
	return EscapedText;
}

bool UNGJChatBubbleWidget::FindAnswerRange(
	const FString& SourceText,
	const FString& AnswerWord,
	int32& OutStartIndex,
	int32& OutLength
) const
{
	FString NormalizedSource;
	FString NormalizedAnswer;
	TArray<int32> SourceCharacterIndices;
	NormalizedSource.Reserve(SourceText.Len());
	NormalizedAnswer.Reserve(AnswerWord.Len());
	SourceCharacterIndices.Reserve(SourceText.Len());

	for (int32 Index = 0; Index < SourceText.Len(); ++Index)
	{
		const TCHAR Character = SourceText[Index];
		if (IsAnswerComparableCharacter(Character))
		{
			NormalizedSource.AppendChar(FChar::ToLower(Character));
			SourceCharacterIndices.Add(Index);
		}
	}

	for (const TCHAR Character : AnswerWord)
	{
		if (IsAnswerComparableCharacter(Character))
		{
			NormalizedAnswer.AppendChar(FChar::ToLower(Character));
		}
	}

	if (NormalizedAnswer.IsEmpty()
		|| NormalizedSource.Len() < NormalizedAnswer.Len())
	{
		return false;
	}

	const int32 NormalizedMatchIndex = NormalizedSource.Find(
		NormalizedAnswer,
		ESearchCase::CaseSensitive
	);
	if (NormalizedMatchIndex == INDEX_NONE)
	{
		return false;
	}

	const int32 NormalizedEndIndex =
		NormalizedMatchIndex + NormalizedAnswer.Len() - 1;
	if (!SourceCharacterIndices.IsValidIndex(NormalizedMatchIndex)
		|| !SourceCharacterIndices.IsValidIndex(NormalizedEndIndex))
	{
		return false;
	}

	OutStartIndex = SourceCharacterIndices[NormalizedMatchIndex];
	const int32 OriginalEndIndex =
		SourceCharacterIndices[NormalizedEndIndex];
	OutLength = OriginalEndIndex - OutStartIndex + 1;
	return OutLength > 0;
}

FString UNGJChatBubbleWidget::BuildHighlightedRichText(
	const FString& SourceText
) const
{
	if (AnswerHighlightStartIndex == INDEX_NONE
		|| AnswerHighlightLength <= 0
		|| SourceText.Len()
			< AnswerHighlightStartIndex + AnswerHighlightLength)
	{
		return EscapeRichText(SourceText);
	}

	const FString BeforeAnswer =
		SourceText.Left(AnswerHighlightStartIndex);
	const FString AnswerText = SourceText.Mid(
		AnswerHighlightStartIndex,
		AnswerHighlightLength
	);
	const FString AfterAnswer = SourceText.Mid(
		AnswerHighlightStartIndex + AnswerHighlightLength
	);

	return EscapeRichText(BeforeAnswer)
		+ TEXT("<Answer>")
		+ EscapeRichText(AnswerText)
		+ TEXT("</>")
		+ EscapeRichText(AfterAnswer);
}

void UNGJChatBubbleWidget::UpdateBubbleWidth()
{
	if (!MessageText)
	{
		return;
	}

	const float SafeMaxBubbleWidth = FMath::Max(MinBubbleWidth, MaxBubbleWidth);
	const float EffectiveHorizontalPadding = FMath::Max(
		BubbleHorizontalPadding,
		BubbleTextPadding.Left + BubbleTextPadding.Right
	);
	const float MaxTextWidth = FMath::Max(
		1.0f,
		SafeMaxBubbleWidth
			- EffectiveHorizontalPadding
			- TextWidthSafetyMargin
			- TextMeasurementPadding
	);
	bool bPreWrapped = false;
	const bool bUsesRichText = Cast<URichTextBlock>(MessageText) != nullptr;
	FString LayoutMessage = FullMessage;

	MessageText->SetAutoWrapText(false);
	MessageText->SetWrapTextAt(0.0f);

	if (FSlateApplication::IsInitialized())
	{
		const TSharedRef<FSlateFontMeasure> FontMeasure =
			FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

		LayoutMessage = PreWrapMessage(
			FullMessage,
			*FontMeasure,
			GetMessageFont(),
			MaxTextWidth,
			bPreWrapped
		);
	}

	// 일반 TextBlock은 기존처럼 계산된 줄바꿈을 문자열에 반영합니다.
	// RichTextBlock은 Answer 태그까지 포함한 실제 Slate 레이아웃이 직접
	// 줄바꿈하도록 원문을 유지해야 글자가 말풍선 밖으로 밀리지 않습니다.
	if (!bUsesRichText)
	{
		FullMessage = LayoutMessage;
	}

	if (!HighlightAnswerWord.IsEmpty())
	{
		FindAnswerRange(
			FullMessage,
			HighlightAnswerWord,
			AnswerHighlightStartIndex,
			AnswerHighlightLength
		);
	}

	SetMessageText(FullMessage, false);
	MessageText->SetAutoWrapText(bUsesRichText);
	MessageText->SetWrapTextAt(bUsesRichText ? MaxTextWidth : 0.0f);
	ApplySpeakerStyle();

	if (BubbleSizeBox)
	{
		int32 WrappedLineCount = 1;
		for (const TCHAR Character : LayoutMessage)
		{
			if (Character == TEXT('\n'))
			{
				++WrappedLineCount;
			}
		}

		float FontLineHeight = GetMessageFont().Size;
		if (FSlateApplication::IsInitialized())
		{
			const TSharedRef<FSlateFontMeasure> FontMeasure =
				FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			FontLineHeight = FMath::Max(
				FontLineHeight,
				static_cast<float>(
					FontMeasure->GetMaxCharacterHeight(GetMessageFont())
				)
			);
		}

		const float TextHeight =
			WrappedLineCount
			* FontLineHeight
			* BubbleLineHeightScale
			+ BubbleTextPadding.Top
			+ BubbleTextPadding.Bottom;
		const float DesiredBubbleHeight = FMath::Max(
			TextHeight + BubbleVerticalSafetyMargin,
			MinBubbleHeight
		);

		BubbleSizeBox->SetMinDesiredHeight(DesiredBubbleHeight);
		BubbleSizeBox->SetHeightOverride(DesiredBubbleHeight);
	}

	SetMessageText(FString(), false);
	UpdateBubbleWidthForVisibleText(
		bGrowBubbleDuringTyping ? FString() : FullMessage
	);

	UE_LOG(
		LogTemp,
		Verbose,
		TEXT("ChatBubble Layout - TextLength: %d, PreWrap: %s"),
		FullMessage.Len(),
		bPreWrapped ? TEXT("true") : TEXT("false")
	);
}

void UNGJChatBubbleWidget::UpdateBubbleWidthForVisibleText(
	const FString& VisibleText
)
{
	if (!MessageText)
	{
		return;
	}

	const float SafeMaxBubbleWidth = FMath::Max(MinBubbleWidth, MaxBubbleWidth);
	const float EffectiveHorizontalPadding = FMath::Max(
		BubbleHorizontalPadding,
		BubbleTextPadding.Left + BubbleTextPadding.Right
	);
	const float MaxTextWidth = FMath::Max(
		1.0f,
		SafeMaxBubbleWidth
			- EffectiveHorizontalPadding
			- TextWidthSafetyMargin
			- TextMeasurementPadding
	);
	float MeasuredTextWidth = 0.0f;

	if (FSlateApplication::IsInitialized() && !VisibleText.IsEmpty())
	{
		const TSharedRef<FSlateFontMeasure> FontMeasure =
			FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		TArray<FString> MessageLines;
		VisibleText.ParseIntoArrayLines(MessageLines, false);

		for (const FString& MessageLine : MessageLines)
		{
			MeasuredTextWidth = FMath::Max(
				MeasuredTextWidth,
				MeasureChatLine(
					MessageLine,
					*FontMeasure,
					GetMessageFont()
				)
			);
		}
	}

	// 사용 중인 폰트가 글리프 폭을 반환하지 못하는 경우 글자 수와 폰트 크기로 보정합니다.
	if (MeasuredTextWidth <= 1.0f && !VisibleText.IsEmpty())
	{
		int32 LongestLineLength = 0;
		TArray<FString> MessageLines;
		VisibleText.ParseIntoArrayLines(MessageLines, false);

		for (const FString& MessageLine : MessageLines)
		{
			LongestLineLength = FMath::Max(LongestLineLength, MessageLine.Len());
		}

		MeasuredTextWidth = LongestLineLength * GetMessageFont().Size;
	}

	const float DesiredTextWidth = FMath::Min(
		MaxTextWidth,
		FMath::Max(
			1.0f,
			MeasuredTextWidth + TextMeasurementPadding
		)
	);
	const float DesiredBubbleWidth = FMath::Clamp(
		DesiredTextWidth + EffectiveHorizontalPadding,
		MinBubbleWidth,
		SafeMaxBubbleWidth
	);
	const bool bUseNativeRichTextWrap =
		Cast<URichTextBlock>(MessageText) != nullptr
		&& DesiredTextWidth >= MaxTextWidth - KINDA_SMALL_NUMBER;

	MessageText->SetAutoWrapText(bUseNativeRichTextWrap);
	MessageText->SetWrapTextAt(
		bUseNativeRichTextWrap ? MaxTextWidth : 0.0f
	);

	SetMessageMinDesiredWidth(DesiredTextWidth);

	if (BubbleSizeBox)
	{
		BubbleSizeBox->SetMinDesiredWidth(DesiredBubbleWidth);
		BubbleSizeBox->SetMaxDesiredWidth(DesiredBubbleWidth);
		BubbleSizeBox->SetWidthOverride(DesiredBubbleWidth);
	}
}

void UNGJChatBubbleWidget::StartTyping()
{
	StopTyping();

	if (!MessageText || FullMessage.IsEmpty() || TypingInterval <= 0.0f)
	{
		FinishTyping();
		return;
	}

	TypingAudioComponent =
		USoundSubsystem::Get(this).PlaySFXByName(TEXT("Typing"));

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

	if (IsValid(TypingAudioComponent))
	{
		TypingAudioComponent->Stop();
		TypingAudioComponent = nullptr;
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
	const FString VisibleText = FullMessage.Left(CurrentCharacterIndex);
	SetMessageText(VisibleText, true);
	if (bGrowBubbleDuringTyping)
	{
		UpdateBubbleWidthForVisibleText(VisibleText);
	}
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
		SetMessageText(FullMessage, true);
		UpdateBubbleWidthForVisibleText(FullMessage);
	}

	OnTypingUpdated.Broadcast();
	OnTypingFinished.Broadcast();
}
