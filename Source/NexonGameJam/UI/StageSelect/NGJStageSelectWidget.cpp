#include "NGJStageSelectWidget.h"

#include "Components/Button.h"
#include "Components/ContentWidget.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/NGJLevelTransitionSubsystem.h"
#include "Subsystem/StageSubsystem.h"
#include "UI/StageSelect/NGJStageEntryWidget.h"

namespace
{
	void ApplyTabContentColors(
		UWidget* Widget,
		const FLinearColor& TextColor,
		const FLinearColor& IconColor
	)
	{
		if (!Widget)
		{
			return;
		}

		if (UTextBlock* TextBlock = Cast<UTextBlock>(Widget))
		{
			TextBlock->SetColorAndOpacity(FSlateColor(TextColor));
		}
		else if (UImage* Image = Cast<UImage>(Widget))
		{
			Image->SetColorAndOpacity(IconColor);
		}

		if (UPanelWidget* PanelWidget = Cast<UPanelWidget>(Widget))
		{
			for (int32 ChildIndex = 0;
				ChildIndex < PanelWidget->GetChildrenCount();
				++ChildIndex)
			{
				ApplyTabContentColors(
					PanelWidget->GetChildAt(ChildIndex),
					TextColor,
					IconColor
				);
			}
		}
		else if (UContentWidget* ContentWidget = Cast<UContentWidget>(Widget))
		{
			ApplyTabContentColors(
				ContentWidget->GetContent(),
				TextColor,
				IconColor
			);
		}
	}
}

UNGJStageSelectWidget::UNGJStageSelectWidget(
	const FObjectInitializer& ObjectInitializer
)
	: Super(ObjectInitializer)
{
	ActiveTabButtonImage = TSoftObjectPtr<UTexture2D>(
		FSoftObjectPath(
			TEXT("/Game/_Nexon/Texture/UI/StageSelect/T_StageSelect_Tab_Background.T_StageSelect_Tab_Background")
		)
	);
	InactiveTabButtonImage = TSoftObjectPtr<UTexture2D>(
		FSoftObjectPath(
			TEXT("/Game/_Nexon/Texture/UI/StageSelect/T_StageSelect_Tab_Background2.T_StageSelect_Tab_Background2")
		)
	);
}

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
	UpdateCategoryTabStyles();
	OnCategoryChanged(CurrentCategory);
	RefreshStageList();
}

void UNGJStageSelectWidget::UpdateCategoryTabStyles()
{
	ApplyCategoryTabStyle(
		NormalStageButton,
		CurrentCategory == ENGJStageCategory::Normal
	);
	ApplyCategoryTabStyle(
		SpecialStageButton,
		CurrentCategory == ENGJStageCategory::Special
	);
}

void UNGJStageSelectWidget::ApplyCategoryTabStyle(
	UButton* TabButton,
	const bool bActive
)
{
	if (!TabButton)
	{
		return;
	}

	const TSoftObjectPtr<UTexture2D>& ButtonImage =
		bActive ? ActiveTabButtonImage : InactiveTabButtonImage;
	if (!ButtonImage.IsNull())
	{
		if (UTexture2D* ButtonTexture = ButtonImage.LoadSynchronous())
		{
			FButtonStyle ButtonStyle = TabButton->GetStyle();
			ButtonStyle.Normal.SetResourceObject(ButtonTexture);
			ButtonStyle.Hovered.SetResourceObject(ButtonTexture);
			ButtonStyle.Pressed.SetResourceObject(ButtonTexture);
			TabButton->SetStyle(ButtonStyle);
		}
	}

	ApplyTabContentColors(
		TabButton->GetContent(),
		bActive ? ActiveTabTextColor : InactiveTabTextColor,
		bActive ? ActiveTabIconColor : InactiveTabIconColor
	);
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
	UStageSubsystem& StageSubsystem = UStageSubsystem::Get(this);
	const ENGJPlayMode PreviousPlayMode =
		StageSubsystem.GetCurrentPlayMode();
	const int32 PreviousStageIndex =
		StageSubsystem.GetCurrentStageIndex();

	// Store the selected mode before the transition can open the destination
	// level. The new level's BeginPlay may read this state immediately.
	StageSubsystem.SetCurrentPlayMode(StageData->PlayMode);
	StageSubsystem.SetCurrentStageIndex(StageIndex);

	if (!TransitionSubsystem.TransitionToLevel(
		StageData->StageLevel,
		StageFadeOutDuration,
		StageFadeInDuration
	))
	{
		StageSubsystem.SetCurrentPlayMode(PreviousPlayMode);
		StageSubsystem.SetCurrentStageIndex(PreviousStageIndex);
		return;
	}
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
		if (StageData
			&& StageData->StageIndex == StageIndex
			&& StageData->Category == CurrentCategory)
		{
			return StageData;
		}
	}

	return nullptr;
}
