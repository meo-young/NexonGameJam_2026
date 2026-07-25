#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "UI/Chat/NGJChatTypes.h"
#include "NGJStageChatData.generated.h"

class UTexture2D;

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

	/** 플레이어가 AI에게 말하게 해야 하는 해당 스테이지의 정답 단어입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지")
	FString AnswerWord;

	/** 해당 스테이지의 채팅 화면에 표시할 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지")
	TSoftObjectPtr<UTexture2D> BackgroundImage;

	/** AI가 정답을 말한 뒤 후속 대화와 함께 표시할 성공 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지|결과")
	TSoftObjectPtr<UTexture2D> SuccessBackgroundImage;

	/** AI가 오답을 말했을 때 잠시 표시할 실패 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지|결과")
	TSoftObjectPtr<UTexture2D> FailureBackgroundImage;

	/** 해당 스테이지에서 배열 순서대로 출력할 플레이어와 AI 대화입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화", meta = (TitleProperty = "Text"))
	TArray<FNGJChatMessage> Messages;

	/** AI가 정답을 말한 뒤 배열 순서대로 출력할 후속 대화입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화", meta = (TitleProperty = "Text"))
	TArray<FNGJChatMessage> CorrectAnswerMessages;
};
