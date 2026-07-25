#include "NGJRankWidget.h"

UNGJRankWidget::UNGJRankWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CurrentStageIndex = INDEX_NONE;
	SetShouldSubmitCurrentPlayerRank(false);
	SetRankStatus(ENGJRankStatus::Rank);
}
