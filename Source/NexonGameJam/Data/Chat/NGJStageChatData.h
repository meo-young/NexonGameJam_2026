#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "UI/Chat/NGJChatTypes.h"
#include "NGJStageChatData.generated.h"

/**
 * 한 스테이지에서 순서대로 출력할 대화 배열을 저장하는 DataTable 행 구조입니다.
 * 실제 연결에는 StageIndex를 사용하며 Row Name은 Stage_01처럼 알아보기 쉬운 이름으로 작성합니다.
 */
USTRUCT(BlueprintType)
struct NEXONGAMEJAM_API FNGJStageChatData : public FTableRowBase
{
	GENERATED_BODY()

	/** StageSubsystem의 0 기반 스테이지 인덱스와 연결되는 값입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지", meta = (ClampMin = "0"))
	int32 StageIndex = 0;

	/** 해당 스테이지에서 배열 순서대로 출력할 플레이어와 AI 대화입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화", meta = (TitleProperty = "Text"))
	TArray<FNGJChatMessage> Messages;
};
