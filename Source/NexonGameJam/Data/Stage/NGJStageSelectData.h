#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "NGJStageSelectData.generated.h"

class UTexture2D;
class UWorld;

/** 스테이지 선택 화면에서 사용하는 카테고리입니다. */
UENUM(BlueprintType)
enum class ENGJStageCategory : uint8
{
	Normal UMETA(DisplayName = "일반 스테이지"),
	Special UMETA(DisplayName = "특수 스테이지")
};

/** 스테이지 선택 화면의 카드 하나를 구성하는 DataTable 행입니다. */
USTRUCT(BlueprintType)
struct NEXONGAMEJAM_API FNGJStageSelectData : public FTableRowBase
{
	GENERATED_BODY()

	/** StageSubsystem에 저장할 0 기반 스테이지 인덱스입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지", meta = (ClampMin = "0"))
	int32 StageIndex = 0;

	/** 일반 또는 특수 스테이지를 구분하는 카테고리입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지")
	ENGJStageCategory Category = ENGJStageCategory::Normal;

	/** 카드 상단에 표시할 스테이지 이름입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지")
	FText StageName;

	/** 스테이지 이름 아래에 표시할 간단한 설명입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지", meta = (MultiLine = "true"))
	FText Description;

	/** 원형 영역에 표시할 등수 또는 기록 문구입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지")
	FText RankText = FText::FromString(TEXT("등수"));

	/** 카드 오른쪽에 표시할 스테이지 미리보기 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지")
	TSoftObjectPtr<UTexture2D> Thumbnail;

	/** 카드를 선택했을 때 이동할 스테이지 레벨입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지")
	TSoftObjectPtr<UWorld> StageLevel;

	/** 잠긴 스테이지는 목록에 표시하지만 선택할 수 없습니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지")
	bool bUnlocked = true;
};
