#pragma once

#include "CoreMinimal.h"
#include "Data/Rank/NGJRankData.h"
#include "UI/NGJUserWidget.h"
#include "NGJRankEntry.generated.h"

class UTextBlock;

/** 랭킹 한 줄의 등수, 플레이어 이름, 점수를 표시하는 위젯입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJRankEntry : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// Rank Entry Function
// ─────────────────────────────────────────────────────────────
public:
	/** 전달받은 랭킹 데이터를 각 TextBlock에 표시합니다. */
	UFUNCTION(BlueprintCallable, Category = "랭킹")
	void ConfigureRankEntry(const FNGJRankData& RankData);

	/** CountText와 RankText에 같은 강조 색상을 적용합니다. */
	UFUNCTION(BlueprintCallable, Category = "랭킹|스타일")
	void SetCountAndRankTextColor(const FLinearColor& TextColor);


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 플레이어 이름을 표시합니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** 플레이어의 점수를 표시합니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CountText;

	/** 플레이어의 현재 등수를 표시합니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RankText;
};
