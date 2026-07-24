#include "NGJStageEntryWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UNGJStageEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(StageSelectButton
		&& StageNameText
		&& StageDescriptionText
		&& StageRankText
		&& StageThumbnailImage))
	{
		return;
	}

	StageSelectButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleStageButtonClicked);
}

void UNGJStageEntryWidget::NativeDestruct()
{
	if (StageSelectButton)
	{
		StageSelectButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleStageButtonClicked);
	}

	Super::NativeDestruct();
}

void UNGJStageEntryWidget::ConfigureEntry(const FNGJStageSelectData& StageData)
{
	StageIndex = StageData.StageIndex;
	bStageUnlocked = StageData.bUnlocked;

	if (StageNameText)
	{
		StageNameText->SetText(StageData.StageName);
	}

	if (StageDescriptionText)
	{
		StageDescriptionText->SetText(StageData.Description);
	}

	if (StageRankText)
	{
		StageRankText->SetText(StageData.RankText);
	}

	if (StageThumbnailImage)
	{
		StageThumbnailImage->SetBrushFromSoftTexture(StageData.Thumbnail, false);
	}

	if (StageSelectButton)
	{
		StageSelectButton->SetIsEnabled(bStageUnlocked);
	}

	OnEntryConfigured(bStageUnlocked);
}

void UNGJStageEntryWidget::HandleStageButtonClicked()
{
	if (!bStageUnlocked || StageIndex == INDEX_NONE)
	{
		return;
	}

	OnStageEntrySelected.Broadcast(StageIndex);
}
