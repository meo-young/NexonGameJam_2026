#pragma once

#include "CoreMinimal.h"
#include "NGJChatTypes.generated.h"

/** 대화를 말한 주체를 구분합니다. 배열의 순서를 유지한 채 말풍선 종류를 선택할 때 사용합니다. */
UENUM(BlueprintType)
enum class ENGJChatSpeaker : uint8
{
	Player	UMETA(DisplayName = "플레이어"),
	AI		UMETA(DisplayName = "AI")
};

/** 화면에 순서대로 출력할 하나의 대화 데이터입니다. */
USTRUCT(BlueprintType)
struct NEXONGAMEJAM_API FNGJChatMessage
{
	GENERATED_BODY()

	/** 이 대화를 말한 주체입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화")
	ENGJChatSpeaker Speaker = ENGJChatSpeaker::Player;

	/** 말풍선에 출력할 대화 내용입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "대화", meta = (MultiLine = true))
	FText Text;
};

