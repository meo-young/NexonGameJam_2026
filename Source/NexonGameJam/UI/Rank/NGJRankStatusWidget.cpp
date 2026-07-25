#include "NGJRankStatusWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/NGJLevelTransitionSubsystem.h"
#include "Subsystem/MongoAPISubsystem.h"
#include "Subsystem/PlayerProfileSubsystem.h"
#include "UI/Rank/NGJRankEntry.h"

UNGJRankStatusWidget::UNGJRankStatusWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	StageSelectLevel = TSoftObjectPtr<UWorld>(
		FSoftObjectPath(TEXT("/Game/_Nexon/Map/LV_StageSelector.LV_StageSelector"))
	);
}

void UNGJRankStatusWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(
		RankImage
		&& RankScrollBox
		&& PlayerRankContainer
		&& RetryButton
		&& ExitButton
	))
	{
		return;
	}

	RetryButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRetryButtonClicked);
	ExitButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleExitButtonClicked);
}

void UNGJRankStatusWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UpdateRankImage();

	const UPlayerProfileSubsystem& PlayerProfileSubsystem =
		UPlayerProfileSubsystem::Get(this);
	if (bShouldSubmitCurrentPlayerRank
		&& (CurrentPlayerName.IsEmpty() || CurrentPlayerName == TEXT("플레이어"))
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

void UNGJRankStatusWidget::NativeDestruct()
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

	if (RetryButton)
	{
		RetryButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleRetryButtonClicked);
	}

	if (ExitButton)
	{
		ExitButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleExitButtonClicked);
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

void UNGJRankStatusWidget::LoadRankings()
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

	if (bShouldSubmitCurrentPlayerRank)
	{
		MongoAPISubsystem->SubmitRankData(
			CurrentPlayerName,
			CurrentPlayerScore,
			MaxRankCount,
			CurrentStageIndex
		);
	}
	else
	{
		MongoAPISubsystem->LoadRankData(
			CurrentPlayerName,
			CurrentPlayerScore,
			MaxRankCount,
			CurrentStageIndex
		);
	}
}

void UNGJRankStatusWidget::SetCurrentPlayerData(
	const FString& PlayerName,
	const int32 PlayerScore,
	const int32 StageIndex
)
{
	CurrentPlayerName = PlayerName.TrimStartAndEnd().IsEmpty()
		? TEXT("플레이어")
		: PlayerName.TrimStartAndEnd();
	CurrentPlayerScore = PlayerScore;
	CurrentStageIndex = FMath::Max(0, StageIndex);

	if (MongoAPISubsystem)
	{
		LoadRankings();
	}
}

void UNGJRankStatusWidget::HandleRankDataLoaded(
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

void UNGJRankStatusWidget::HandleRankRequestFailed(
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

void UNGJRankStatusWidget::HandleRetryButtonClicked()
{
	const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	if (CurrentLevelName.IsEmpty())
	{
		return;
	}

	if (UNGJLevelTransitionSubsystem::Get(this).TransitionToLevel(
		FName(*CurrentLevelName),
		TransitionFadeOutDuration,
		TransitionFadeInDuration
	))
	{
		RetryButton->SetIsEnabled(false);
		ExitButton->SetIsEnabled(false);
	}
}

void UNGJRankStatusWidget::SetShouldSubmitCurrentPlayerRank(
	const bool bShouldSubmit
)
{
	bShouldSubmitCurrentPlayerRank = bShouldSubmit;
}

void UNGJRankStatusWidget::SetRankStatus(const ENGJRankStatus NewStatus)
{
	CurrentRankStatus = NewStatus;
	UpdateRankImage();
}

void UNGJRankStatusWidget::UpdateRankImage()
{
	if (!RankImage)
	{
		return;
	}

	const TSoftObjectPtr<UTexture2D>& StatusImage =
		CurrentRankStatus == ENGJRankStatus::Win
			? WinImage
			: LoseImage;

	if (StatusImage.IsNull())
	{
		if (CurrentRankStatus == ENGJRankStatus::Lose)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("RankStatusWidget의 LoseImage가 설정되지 않았습니다.")
			);
		}
		return;
	}

	RankImage->SetBrushFromSoftTexture(StatusImage, false);
}

void UNGJRankStatusWidget::HandleExitButtonClicked()
{
	if (StageSelectLevel.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("이동할 스테이지 선택 레벨이 설정되지 않았습니다."));
		return;
	}

	if (UNGJLevelTransitionSubsystem::Get(this).TransitionToLevel(
		StageSelectLevel,
		TransitionFadeOutDuration,
		TransitionFadeInDuration
	))
	{
		RetryButton->SetIsEnabled(false);
		ExitButton->SetIsEnabled(false);
	}
}

UNGJRankEntry* UNGJRankStatusWidget::CreateRankEntry(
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
