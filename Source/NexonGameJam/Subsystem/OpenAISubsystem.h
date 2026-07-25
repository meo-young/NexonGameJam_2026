#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OpenAISubsystem.generated.h"

/** OpenAI 요청이 성공했을 때 응답 텍스트를 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FNGJOpenAIResponse,
	FString, ResponseText
);

/** OpenAI 요청이 실패했을 때 상태 코드와 오류 메시지를 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FNGJOpenAIError,
	int32, StatusCode,
	FString, ErrorMessage
);

UCLASS()
class NEXONGAMEJAM_API UOpenAISubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────	
// Singleton	
// ─────────────────────────────────────────────────────────────
public:
	/** WorldContextObject으로 OpenAISubsystem 반환합니다. */
	static UOpenAISubsystem& Get(const UObject* WorldContextObject);

	

// ─────────────────────────────────────────────────────────────
// OpenAI Option
// ─────────────────────────────────────────────────────────────
public:
	/** OpenAI가 한 번의 요청에서 생성할 수 있는 최대 출력 토큰 수입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="OpenAI", meta=(ClampMin="1"))
	int32 MaxOutputTokens = 300;

	/** 이전 응답을 기억하여 대화를 이어갈지 설정합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="OpenAI")
	bool bKeepConversation = true;


	
// ─────────────────────────────────────────────────────────────
// OpenAI Event
// ─────────────────────────────────────────────────────────────
public:
	/** OpenAI 요청이 성공했을 때 호출되는 이벤트입니다. */
	UPROPERTY(BlueprintAssignable, Category="OpenAI")
	FNGJOpenAIResponse OnResponseReceived;

	/** OpenAI 요청이 실패했을 때 호출되는 이벤트입니다. */
	UPROPERTY(BlueprintAssignable, Category="OpenAI")
	FNGJOpenAIError OnRequestFailed;


	
// ─────────────────────────────────────────────────────────────
// OpenAI Function
// ─────────────────────────────────────────────────────────────
public:
	/**
	 * 입력한 프롬프트를 OpenAI에 전송하는 함수입니다.
	 * 응답 결과는 OnResponseReceived 또는 OnRequestFailed 이벤트로 전달됩니다.
	 */
	UFUNCTION(BlueprintCallable, Category="OpenAI")
	void SendPrompt(const FString& Prompt);

	/**
	 * 공통 Instructions에 현재 캐릭터 지침을 추가하여 프롬프트를 전송합니다.
	 * 캐릭터 지침은 현재 요청에만 적용되며 정답 단어를 포함하지 않아야 합니다.
	 */
	UFUNCTION(BlueprintCallable, Category="OpenAI")
	void SendPromptWithInstructions(
		const FString& Prompt,
		const FString& AdditionalInstructions
	);

	/** 저장된 이전 응답 ID를 제거하여 새로운 대화를 시작하는 함수입니다. */
	UFUNCTION(BlueprintCallable, Category="OpenAI")
	void ResetConversation();


	
// ─────────────────────────────────────────────────────────────
// OpenAI State
// ─────────────────────────────────────────────────────────────
private:
	/** 공통 요청 생성 로직으로 프롬프트와 추가 지침을 OpenAI에 전송합니다. */
	void SendPromptInternal(
		const FString& Prompt,
		const FString& AdditionalInstructions
	);

	/** 대화를 이어가기 위해 저장하는 이전 OpenAI 응답 ID입니다. */
	FString PreviousResponseId;
};
