#include "NGJRankStatusWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/NGJLevelTransitionSubsystem.h"
#include "Subsystem/MongoAPISubsystem.h"
#include "Subsystem/PlayerProfileSubsystem.h"
#include "Subsystem/SoundSubsystem.h"
#include "Subsystem/StageSubsystem.h"
#include "UI/Rank/NGJRankEntry.h"

UNGJRankStatusWidget::UNGJRankStatusWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	StageSelectLevel = TSoftObjectPtr<UWorld>(
		FSoftObjectPath(TEXT("/Game/_Nexon/Map/LV_StageSelector.LV_StageSelector"))
	);
	RankStatusImage = TSoftObjectPtr<UTexture2D>(
		FSoftObjectPath(TEXT("/Game/_Nexon/Texture/UI/Rank/T_Rank.T_Rank"))
	);
}

void UNGJRankStatusWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(
		RankImage
		&& RankScrollBox
		&& PlayerRankContainer
	))
	{
		return;
	}

	// Keep the ScrollBox viewport independent from the total desired height
	// of its entries. Otherwise an Overlay can grow the clipping geometry
	// together with the list, making ClipToBounds ineffective.
	if (USizeBox* ExistingViewport = Cast<USizeBox>(RankScrollBox->GetParent()))
	{
		RankScrollViewport = ExistingViewport;
	}
	else if (WidgetTree)
	{
		UPanelWidget* ScrollParent = RankScrollBox->GetParent();
		const int32 ScrollChildIndex = ScrollParent
			? ScrollParent->GetChildIndex(RankScrollBox)
			: INDEX_NONE;
		UPanelSlot* PreviousSlot = RankScrollBox->Slot;

		if (ScrollParent && ScrollChildIndex != INDEX_NONE)
		{
			RankScrollViewport = WidgetTree->ConstructWidget<USizeBox>(
				USizeBox::StaticClass(),
				TEXT("GeneratedRankScrollViewport")
			);

			ScrollParent->RemoveChildAt(ScrollChildIndex);
			UPanelSlot* ViewportSlot = ScrollParent->InsertChildAt(
				ScrollChildIndex,
				RankScrollViewport,
				PreviousSlot
			);

			if (UOverlaySlot* OverlayViewportSlot =
				Cast<UOverlaySlot>(ViewportSlot))
			{
				OverlayViewportSlot->SetHorizontalAlignment(HAlign_Fill);
				OverlayViewportSlot->SetVerticalAlignment(VAlign_Top);
			}

			RankScrollViewport->SetContent(RankScrollBox);
		}
	}

	if (RankScrollViewport)
	{
		RankScrollViewport->SetHeightOverride(
			FMath::Max(1.0f, RankScrollViewportHeight)
		);
		RankScrollViewport->SetClipping(EWidgetClipping::ClipToBoundsAlways);
	}

	// 랭킹 항목의 전체 높이가 ScrollBox보다 커져도 지정된 표시 영역
	// 밖으로 그려지지 않도록 항상 클리핑합니다.
	RankScrollBox->SetClipping(EWidgetClipping::ClipToBoundsAlways);
	RankScrollBox->SetAllowOverscroll(false);

	if (RetryButton)
	{
		RetryButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRetryButtonClicked);
	}
	if (ExitButton)
	{
		ExitButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleExitButtonClicked);
	}
	if (BackButton)
	{
		BackButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleExitButtonClicked);
	}
}

void UNGJRankStatusWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (CurrentRankStatus == ENGJRankStatus::Lose)
	{
		USoundSubsystem::Get(this).PlaySFXByName(TEXT("Fail"));
	}
	UpdateRankImage();
	UpdateActionButtons();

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

	if (BackButton)
	{
		BackButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleExitButtonClicked);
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
	RankScrollBox->SetScrollOffset(0.0f);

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

		ApplyTopRankTextColor(RankEntry, Rankings[Index].Rank);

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
		if (RetryButton)
		{
			RetryButton->SetIsEnabled(false);
		}
		if (ExitButton)
		{
			ExitButton->SetIsEnabled(false);
		}
	}
}

void UNGJRankStatusWidget::SetShouldSubmitCurrentPlayerRank(
	const bool bShouldSubmit
)
{
	bShouldSubmitCurrentPlayerRank = bShouldSubmit;
}

void UNGJRankStatusWidget::SetCurrentStageIndex(const int32 StageIndex)
{
	CurrentStageIndex = FMath::Max(0, StageIndex);

	if (MongoAPISubsystem)
	{
		LoadRankings();
	}
}

void UNGJRankStatusWidget::SetRankStatus(const ENGJRankStatus NewStatus)
{
	CurrentRankStatus = NewStatus;
	if (CurrentRankStatus == ENGJRankStatus::Rank)
	{
		bShouldSubmitCurrentPlayerRank = false;
	}
	UpdateRankImage();
	UpdateActionButtons();
}

void UNGJRankStatusWidget::UpdateRankImage()
{
	if (!RankImage)
	{
		return;
	}

	const TSoftObjectPtr<UTexture2D>* StatusImage = nullptr;
	switch (CurrentRankStatus)
	{
	case ENGJRankStatus::Win:
		StatusImage = &WinImage;
		break;

	case ENGJRankStatus::Lose:
		StatusImage = &LoseImage;
		break;

	case ENGJRankStatus::Rank:
		StatusImage = &RankStatusImage;
		break;

	default:
		break;
	}

	if (!StatusImage || StatusImage->IsNull())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("RankStatusWidget의 상태 이미지가 설정되지 않았습니다. Status=%d"),
			static_cast<int32>(CurrentRankStatus)
		);
		return;
	}

	RankImage->SetBrushFromSoftTexture(*StatusImage, false);
}

void UNGJRankStatusWidget::UpdateActionButtons()
{
	const bool bRankMode = CurrentRankStatus == ENGJRankStatus::Rank;

	if (RetryButton)
	{
		RetryButton->SetVisibility(
			bRankMode ? ESlateVisibility::Collapsed : ESlateVisibility::Visible
		);
	}
	if (BackButton)
	{
		BackButton->SetVisibility(
			bRankMode ? ESlateVisibility::Visible : ESlateVisibility::Collapsed
		);
	}
	if (ExitButton)
	{
		const bool bShowExitButton = !bRankMode || !BackButton;
		ExitButton->SetVisibility(
			bShowExitButton ? ESlateVisibility::Visible : ESlateVisibility::Collapsed
		);
	}
}

void UNGJRankStatusWidget::HandleExitButtonClicked()
{
	if (CurrentRankStatus == ENGJRankStatus::Rank)
	{
		RemoveFromParent();
		return;
	}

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
		if (RetryButton)
		{
			RetryButton->SetIsEnabled(false);
		}
		if (ExitButton)
		{
			ExitButton->SetIsEnabled(false);
		}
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

void UNGJRankStatusWidget::ApplyTopRankTextColor(
	UNGJRankEntry* RankEntry,
	const int32 Rank
) const
{
	if (!RankEntry)
	{
		return;
	}

	switch (Rank)
	{
	case 1:
		RankEntry->SetCountAndRankTextColor(FirstPlaceTextColor);
		break;

	case 2:
		RankEntry->SetCountAndRankTextColor(SecondPlaceTextColor);
		break;

	case 3:
		RankEntry->SetCountAndRankTextColor(ThirdPlaceTextColor);
		break;

	default:
		break;
	}
}
