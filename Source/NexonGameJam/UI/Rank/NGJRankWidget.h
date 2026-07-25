#pragma once

#include "CoreMinimal.h"
#include "UI/Rank/NGJRankStatusWidget.h"
#include "NGJRankWidget.generated.h"

/**
 * 기존 WBP_Rank 자산과 참조를 유지하기 위한 호환 클래스입니다.
 * 모든 랭킹 기능은 NGJRankStatusWidget에서 처리합니다.
 */
UCLASS()
class NEXONGAMEJAM_API UNGJRankWidget : public UNGJRankStatusWidget
{
	GENERATED_BODY()

public:
	UNGJRankWidget(const FObjectInitializer& ObjectInitializer);
};
