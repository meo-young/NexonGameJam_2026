#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "NGJNameWidget.generated.h"

class UButton;
class UEditableText;

/** 플레이어 이름 입력이 완료되었을 때 확정된 이름을 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FNGJPlayerNameConfirmed,
	FString, PlayerName
);

/** 플레이어 이름을 입력받아 게임 전역 플레이어 정보에 저장하는 위젯입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJNameWidget : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 이름 입력 필드와 확인 버튼의 이벤트를 등록합니다. */
	virtual void NativeOnInitialized() override;

	/** 기존 이름을 표시하고 이름 입력 필드에 키보드 포커스를 설정합니다. */
	virtual void NativeConstruct() override;

	/** 이름 입력 필드와 확인 버튼의 이벤트를 정리합니다. */
	virtual void NativeDestruct() override;


// ─────────────────────────────────────────────────────────────
// Name Event
// ─────────────────────────────────────────────────────────────
public:
	/** 플레이어 이름이 정상적으로 저장된 후 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "Name")
	FNGJPlayerNameConfirmed OnPlayerNameConfirmed;


// ─────────────────────────────────────────────────────────────
// Name Function
// ─────────────────────────────────────────────────────────────
public:
	/** 닉네임 입력 필드에 사용자·키보드 포커스를 설정합니다. */
	UFUNCTION(BlueprintCallable, Category = "Name")
	void FocusNameInput();

	/** 현재 NameField의 이름을 플레이어 이름으로 확정합니다. */
	UFUNCTION(BlueprintCallable, Category = "Name")
	void ConfirmPlayerName();

protected:
	/** 확인 버튼을 누르면 현재 입력된 이름을 확정합니다. */
	UFUNCTION()
	void HandleConfirmButtonClicked();

	/** NameField에서 Enter를 누르면 현재 입력된 이름을 확정합니다. */
	UFUNCTION()
	void HandleNameTextCommitted(
		const FText& Text,
		ETextCommit::Type CommitMethod
	);

	/** 빈 이름을 확정하려고 했을 때 Blueprint에서 오류 연출을 처리합니다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Name")
	void OnInvalidPlayerName();


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 플레이어 이름을 입력하는 EditableText입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableText> NameField;

	/** 입력한 플레이어 이름을 확정하는 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ConfirmButton;
};
