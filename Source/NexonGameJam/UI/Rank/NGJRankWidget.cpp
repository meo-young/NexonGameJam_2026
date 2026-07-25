#include "NGJRankWidget.h"

#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Subsystem/MongoAPISubsystem.h"
#include "Subsystem/PlayerProfileSubsystem.h"
#include "Subsystem/StageSubsystem.h"
#include "UI/Rank/NGJRankEntry.h"

void UNGJRankWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(RankScrollBox && PlayerRankContainer && BackButton))
	{
		return;
	}

	BackButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleBackButtonClicked);
}

void UNGJRankWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (CurrentStageIndex < 0)
	{
		CurrentStageIndex =
			UStageSubsystem::Get(this).GetCurrentStageIndex();
	}

	const UPlayerProfileSubsystem& PlayerProfileSubsystem =
		UPlayerProfileSubsystem::Get(this);
	if ((CurrentPlayerName.IsEmpty() || CurrentPlayerName == TEXT("플레이어"))
		&& PlayerProfileSubsystem.HasPlayerName())
	{
		CurrentPlayerName = PlayerProfileSubsystem.GetPlayerName();
	}

	MongoAPISubsystem = &UMongoAPISubsystem::Get(this);
	MongoAPISubsystem->OnRankDataLoaded.AddUniqueDynamic(
		this,
		&ThisClass::HandleRankDataLoaded
	);
	MongoAPISubsystem->OnRequestFailed.AddUniqueDynamic(
		this,
		&ThisClass::HandleRankRequestFailed
	);

	LoadRankings();
}

void UNGJRankWidget::NativeDestruct()
{
	if (MongoAPISubsystem)
	{
		MongoAPISubsystem->OnRankDataLoaded.RemoveDynamic(
			this,
			&ThisClass::HandleRankDataLoaded
		);
		MongoAPISubsystem->OnRequestFailed.RemoveDynamic(
			this,
			&ThisClass::HandleRankRequestFailed
		);
		MongoAPISubsystem = nullptr;
	}

	if (BackButton)
	{
		BackButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleBackButtonClicked);
	}

	if (RankScrollBox)
	{
		RankScrollBox->ClearChildren();
	}

	if (PlayerRankContainer)
	{
		PlayerRankContainer->ClearChildren();
	}

	Super::NativeDestruct();
}

void UNGJRankWidget::LoadRankings()
{
	if (!MongoAPISubsystem)
	{
		return;
	}

	if (RankScrollBox)
	{
		RankScrollBox->ClearChildren();
	}

	if (PlayerRankContainer)
	{
		PlayerRankContainer->ClearChildren();
	}

	MongoAPISubsystem->LoadRankData(
		CurrentPlayerName,
		CurrentPlayerScore,
		MaxRankCount,
		CurrentStageIndex
	);
}

void UNGJRankWidget::SetCurrentPlayerData(
	const FString& PlayerName,
	const int32 PlayerScore
)
{
	CurrentPlayerName = PlayerName.TrimStartAndEnd().IsEmpty()
		? TEXT("플레이어")
		: PlayerName.TrimStartAndEnd();
	CurrentPlayerScore = PlayerScore;

	if (MongoAPISubsystem)
	{
		LoadRankings();
	}
}

void UNGJRankWidget::SetCurrentStageIndex(const int32 StageIndex)
{
	CurrentStageIndex = FMath::Max(0, StageIndex);

	if (MongoAPISubsystem)
	{
		LoadRankings();
	}
}

void UNGJRankWidget::HandleRankDataLoaded(
	const TArray<FNGJRankData>& Rankings,
	const FNGJRankData PlayerRank
)
{
	if (!RankScrollBox || !PlayerRankContainer)
	{
		return;
	}

	RankScrollBox->ClearChildren();
	PlayerRankContainer->ClearChildren();

	const int32 DisplayCount = FMath::Min(
		Rankings.Num(),
		FMath::Clamp(MaxRankCount, 1, 100)
	);

	for (int32 Index = 0; Index < DisplayCount; ++Index)
	{
		UNGJRankEntry* RankEntry = CreateRankEntry(
			RankEntryWidgetClass,
			Rankings[Index]
		);
		if (!RankEntry)
		{
			continue;
		}

		UScrollBoxSlot* RankSlot = Cast<UScrollBoxSlot>(
			RankScrollBox->AddChild(RankEntry)
		);
		if (RankSlot)
		{
			RankSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, RankEntrySpacing));
			RankSlot->SetHorizontalAlignment(HAlign_Fill);
		}
	}

	if (UNGJRankEntry* PlayerEntry = CreateRankEntry(
		PlayerRankEntryWidgetClass,
		PlayerRank
	))
	{
		PlayerRankContainer->AddChild(PlayerEntry);
	}
}

void UNGJRankWidget::HandleRankRequestFailed(
	const int32 StatusCode,
	const FString ErrorMessage
)
{
	OnRankLoadFailed(
		StatusCode == 0
			? ErrorMessage
			: FString::Printf(TEXT("[%d] %s"), StatusCode, *ErrorMessage)
	);
}

void UNGJRankWidget::HandleBackButtonClicked()
{
	RemoveFromParent();
}

UNGJRankEntry* UNGJRankWidget::CreateRankEntry(
	const TSubclassOf<UNGJRankEntry> EntryClass,
	const FNGJRankData& RankData
)
{
	if (!ensureMsgf(EntryClass, TEXT("생성할 RankEntryWidgetClass가 설정되지 않았습니다.")))
	{
		return nullptr;
	}

	UNGJRankEntry* RankEntry = CreateWidget<UNGJRankEntry>(
		GetOwningPlayer(),
		EntryClass
	);
	if (!ensure(RankEntry))
	{
		return nullptr;
	}

	RankEntry->ConfigureRankEntry(RankData);
	return RankEntry;
}
