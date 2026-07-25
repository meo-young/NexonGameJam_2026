#include "NGJStageSelectWidget.h"

#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/NGJLevelTransitionSubsystem.h"
#include "Subsystem/StageSubsystem.h"
#include "UI/StageSelect/NGJStageEntryWidget.h"

void UNGJStageSelectWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(NormalStageButton && SpecialStageButton && BackButton && StageList))
	{
		return;
	}

	NormalStageButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleNormalStageButtonClicked
	);
	SpecialStageButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleSpecialStageButtonClicked
	);
	BackButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleBackButtonClicked);
}

void UNGJStageSelectWidget::NativeConstruct()
{
	Super::NativeConstruct();

	APlayerController* PlayerController = GetOwningPlayer();
	if (!PlayerController && GetWorld())
	{
		PlayerController = GetWorld()->GetFirstPlayerController();
	}

	if (PlayerController)
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerController->SetInputMode(InputMode);
		PlayerController->SetShowMouseCursor(true);
		PlayerController->DefaultMouseCursor = EMouseCursor::Default;
		PlayerController->CurrentMouseCursor = EMouseCursor::Default;
	}

	SelectCategory(DefaultCategory);
}

void UNGJStageSelectWidget::NativeDestruct()
{
	if (NormalStageButton)
	{
		NormalStageButton->OnClicked.RemoveDynamic(
			this,
			&ThisClass::HandleNormalStageButtonClicked
		);
	}

	if (SpecialStageButton)
	{
		SpecialStageButton->OnClicked.RemoveDynamic(
			this,
			&ThisClass::HandleSpecialStageButtonClicked
		);
	}

	if (BackButton)
	{
		BackButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleBackButtonClicked);
	}

	if (StageList)
	{
		StageList->ClearChildren();
	}

	Super::NativeDestruct();
}

void UNGJStageSelectWidget::RefreshStageList()
{
	if (!StageList)
	{
		return;
	}

	StageList->ClearChildren();

	if (!StageInfoDataTable)
	{
		UE_LOG(LogTemp, Error, TEXT("StageInfoDataTable이 설정되지 않았습니다."));
		return;
	}

	if (!StageEntryWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("StageEntryWidgetClass가 설정되지 않았습니다."));
		return;
	}

	TArray<FNGJStageSelectData*> StageRows;
	StageInfoDataTable->GetAllRows<FNGJStageSelectData>(
		TEXT("NGJStageSelectWidget::RefreshStageList"),
		StageRows
	);

	StageRows.RemoveAll(
		[this](const FNGJStageSelectData* StageData)
		{
			return !StageData || StageData->Category != CurrentCategory;
		}
	);
	StageRows.Sort(
		[](const FNGJStageSelectData& Left, const FNGJStageSelectData& Right)
		{
			return Left.StageIndex < Right.StageIndex;
		}
	);

	for (const FNGJStageSelectData* StageData : StageRows)
	{
		UNGJStageEntryWidget* StageEntry = CreateWidget<UNGJStageEntryWidget>(
			GetOwningPlayer(),
			StageEntryWidgetClass
		);
		if (!ensure(StageEntry))
		{
			continue;
		}

		StageEntry->ConfigureEntry(*StageData);
		StageEntry->OnStageEntrySelected.AddUniqueDynamic(
			this,
			&ThisClass::HandleStageEntrySelected
		);

		UVerticalBoxSlot* EntrySlot = StageList->AddChildToVerticalBox(StageEntry);
		EntrySlot->SetHorizontalAlignment(HAlign_Fill);
		EntrySlot->SetVerticalAlignment(VAlign_Top);
		EntrySlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, StageEntrySpacing));
	}
}

void UNGJStageSelectWidget::SelectCategory(const ENGJStageCategory NewCategory)
{
	CurrentCategory = NewCategory;
	OnCategoryChanged(CurrentCategory);
	RefreshStageList();
}

void UNGJStageSelectWidget::HandleNormalStageButtonClicked()
{
	SelectCategory(ENGJStageCategory::Normal);
}

void UNGJStageSelectWidget::HandleSpecialStageButtonClicked()
{
	SelectCategory(ENGJStageCategory::Special);
}

void UNGJStageSelectWidget::HandleBackButtonClicked()
{
	if (BackLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("뒤로가기 레벨이 설정되지 않았습니다."));
		return;
	}

	UGameplayStatics::OpenLevelBySoftObjectPtr(this, BackLevel);
}

void UNGJStageSelectWidget::HandleStageEntrySelected(const int32 StageIndex)
{
	const FNGJStageSelectData* StageData = FindStageDataByIndex(StageIndex);
	if (!StageData || !StageData->bUnlocked)
	{
		return;
	}

	if (StageData->StageLevel.IsNull())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("StageIndex %d의 이동 레벨이 설정되지 않았습니다."),
			StageIndex
		);
		return;
	}

	UNGJLevelTransitionSubsystem& TransitionSubsystem =
		UNGJLevelTransitionSubsystem::Get(this);
	if (!TransitionSubsystem.TransitionToLevel(
		StageData->StageLevel,
		StageFadeOutDuration,
		StageFadeInDuration
	))
	{
		return;
	}

	UStageSubsystem::Get(this).SetCurrentStageIndex(StageIndex);
}

const FNGJStageSelectData* UNGJStageSelectWidget::FindStageDataByIndex(const int32 StageIndex) const
{
	if (!StageInfoDataTable)
	{
		return nullptr;
	}

	TArray<FNGJStageSelectData*> StageRows;
	StageInfoDataTable->GetAllRows<FNGJStageSelectData>(
		TEXT("NGJStageSelectWidget::FindStageDataByIndex"),
		StageRows
	);

	for (const FNGJStageSelectData* StageData : StageRows)
	{
		if (StageData && StageData->StageIndex == StageIndex)
		{
			return StageData;
		}
	}

	return nullptr;
}
