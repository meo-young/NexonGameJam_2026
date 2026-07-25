#pragma once

#include "CoreMinimal.h"
#include "NGJRankData.generated.h"

/** MongoDB 랭킹 문서와 랭킹 UI에서 공통으로 사용하는 데이터입니다. */
USTRUCT(BlueprintType)
struct NEXONGAMEJAM_API FNGJRankData
{
	GENERATED_BODY()

	/** 점수를 기준으로 계산된 1 기반 등수입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "랭킹")
	int32 Rank = 0;

	/** 랭킹에 표시할 플레이어 이름입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "랭킹")
	FString PlayerName;

	/** 플레이어가 게임에서 획득한 점수입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "랭킹")
	int32 Score = 0;

	/** 이 기록이 속한 스테이지의 0 기반 인덱스입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "랭킹")
	int32 StageIndex = 0;
};
