#pragma once

#include "CoreMinimal.h"
#include "Types/SlateEnums.h"
#include "UI/NGJUserWidget.h"
#include "NGJChatWidget.generated.h"

class UEditableText;
class UTextBlock;
class UOpenAISubsystem;

UCLASS()
class NEXONGAMEJAM_API UNGJChatWidget : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// Chat Function
// ─────────────────────────────────────────────────────────────
public:
	/** 채팅 입력창에 사용자 및 키보드 포커스를 설정하는 함수입니다. */
	void FocusChatInput();


// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/**
	 * 위젯 초기화 시 채팅 입력 이벤트를 등록하는 함수입니다.
	 */
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;


// ─────────────────────────────────────────────────────────────
// Chat Event
// ─────────────────────────────────────────────────────────────
protected:
	/** 채팅 입력이 확정되었을 때 Enter 입력만 OpenAI에 전송합니다. */
	UFUNCTION()
	void HandleChatCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	/** OpenAI 응답을 채팅 출력창에 표시합니다. */
	UFUNCTION()
	void HandleResponseReceived(FString ResponseText);


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 플레이어가 채팅을 입력하는 텍스트 위젯입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableText> ChatInputBox;

	/** OpenAI 응답을 표시하는 읽기 전용 텍스트 위젯입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ChatOutputBox;

	/** 채팅 요청과 응답 이벤트를 처리하는 OpenAI 서브시스템입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UOpenAISubsystem> OpenAISubsystem;
};
