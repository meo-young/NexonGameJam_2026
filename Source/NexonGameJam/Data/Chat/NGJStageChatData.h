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

	/** 스테이지의 제한시간입니다.. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지", meta = (ClampMin = "0"))
	int32 TimeLimit = 30;

	/** AI가 오답을 말했을 때 제한 시간에서 차감할 초입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지|타이머", meta = (ClampMin = "0"))
	int32 IncorrectAnswerTimePenalty = 5;

	/** 플레이어가 AI에게 말하게 해야 하는 해당 스테이지의 정답 단어입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지")
	FString AnswerWord;

	/** 해당 스테이지 상대 캐릭터의 성격과 말투를 지정하는 OpenAI 추가 지침입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|AI", meta = (MultiLine = true))
	FString AICharacterInstructions;

	/** 해당 스테이지의 채팅 화면 왼쪽에 표시할 기본 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지|배경|기본")
	TSoftObjectPtr<UTexture2D> LeftBackgroundImage;

	/** 해당 스테이지의 채팅 화면 오른쪽에 표시할 기본 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지|배경|기본")
	TSoftObjectPtr<UTexture2D> RightBackgroundImage;

	/** AI가 정답을 말한 뒤 왼쪽에 표시할 성공 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지|배경|성공")
	TSoftObjectPtr<UTexture2D> LeftSuccessBackgroundImage;

	/** AI가 정답을 말한 뒤 오른쪽에 표시할 성공 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지|배경|성공")
	TSoftObjectPtr<UTexture2D> RightSuccessBackgroundImage;

	/** AI가 오답을 말했을 때 왼쪽에 잠시 표시할 실패 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지|배경|실패")
	TSoftObjectPtr<UTexture2D> LeftFailureBackgroundImage;

	/** AI가 오답을 말했을 때 오른쪽에 잠시 표시할 실패 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "스테이지|배경|실패")
	TSoftObjectPtr<UTexture2D> RightFailureBackgroundImage;

	/** 해당 스테이지에서 배열 순서대로 출력할 플레이어와 AI 대화입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화", meta = (TitleProperty = "Text"))
	TArray<FNGJChatMessage> Messages;

	/** AI가 정답을 말한 뒤 배열 순서대로 출력할 후속 대화입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화", meta = (TitleProperty = "Text"))
	TArray<FNGJChatMessage> CorrectAnswerMessages;

	/** OpenAI 응답 요청이 실패했을 때 무작위로 선택할 AI 대사입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화|응답 실패")
	TArray<FText> RequestFailedMessages;
};
