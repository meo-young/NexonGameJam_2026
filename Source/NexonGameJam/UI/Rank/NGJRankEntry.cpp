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
				FText::FromString(TEXT("{0}회")),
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
