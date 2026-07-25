#include "NGJRankEntry.h"

#include "Components/TextBlock.h"

void UNGJRankEntry::ConfigureRankEntry(const FNGJRankData& RankData)
{
	if (NameText)
	{
		NameText->SetText(FText::FromString(RankData.PlayerName));
	}

	if (CountText)
	{
		CountText->SetText(
			FText::Format(
				FText::FromString(TEXT("{0}점")),
				FText::AsNumber(RankData.Score)
			)
		);
	}

	if (RankText)
	{
		RankText->SetText(
			FText::Format(
				FText::FromString(TEXT("{0}등")),
				FText::AsNumber(RankData.Rank)
			)
		);
	}
}

void UNGJRankEntry::SetCountAndRankTextColor(
	const FLinearColor& TextColor
)
{
	const FSlateColor SlateColor(TextColor);

	if (CountText)
	{
		CountText->SetColorAndOpacity(SlateColor);
	}

	if (RankText)
	{
		RankText->SetColorAndOpacity(SlateColor);
	}
}
