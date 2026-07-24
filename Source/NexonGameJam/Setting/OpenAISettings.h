#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "OpenAISettings.generated.h"

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="OpenAI"))
class NEXONGAMEJAM_API UOpenAISettings : public UDeveloperSettings
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// Developer Settings Function
// ─────────────────────────────────────────────────────────────
public:
	/** OpenAI 설정을 Project Settings의 Game 카테고리에 표시합니다. */
	virtual FName GetCategoryName() const override
	{
		return TEXT("Game");
	}


	
// ─────────────────────────────────────────────────────────────
// Authentication Setting
// ─────────────────────────────────────────────────────────────
public:
	/** OpenAI API 요청 인증에 사용하는 프로젝트 API 키입니다. */
	UPROPERTY(Config, EditAnywhere, Category="Authentication", meta=(PasswordField="true"))
	FString ApiKey;


	
// ─────────────────────────────────────────────────────────────
// Model Setting
// ─────────────────────────────────────────────────────────────
public:
	/** OpenAI 요청에 사용할 모델 이름입니다. */
	UPROPERTY(Config, EditAnywhere, Category="Model")
	FString Model = TEXT("gpt-5.6-terra");


	
// ─────────────────────────────────────────────────────────────
// Prompt Setting
// ─────────────────────────────────────────────────────────────
public:
	/** 모든 요청에 공통으로 적용할 시스템 지침입니다. */
	UPROPERTY(Config, EditAnywhere, Category="Prompt")
	FString Instructions = TEXT("당신은 게임 속 NPC입니다. 한국어로 간결하게 대답하세요.");
};
