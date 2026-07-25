#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "NGJNameWidget.generated.h"

class UButton;
class UEditableText;
class UMongoAPISubsystem;
class UTextBlock;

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

	/** NameField가 최대 글자 수를 넘지 않도록 입력과 붙여넣기를 제한합니다. */
	UFUNCTION()
	void HandleNameTextChanged(const FText& Text);

	/** 닉네임 중복 확인이 끝났을 때 이름을 확정하거나 오류를 표시합니다. */
	UFUNCTION()
	void HandlePlayerNameChecked(bool bAvailable);

	/** 닉네임 중복 확인 요청이 실패했을 때 오류를 표시합니다. */
	UFUNCTION()
	void HandleNameCheckFailed(int32 StatusCode, FString ErrorMessage);

	/** 닉네임의 길이와 완성형 한글 사용 여부를 검사합니다. */
	bool ValidatePlayerName(const FString& PlayerName, FText& OutErrorMessage) const;

	/** 중복 확인까지 통과한 닉네임을 플레이어 정보에 저장합니다. */
	void CompletePlayerNameConfirmation(const FString& PlayerName);

	/** 규칙에 어긋난 닉네임을 초기화하고 오류 연출을 재생합니다. */
	void RejectPlayerName(const FText& ErrorMessage);

	/** 닉네임 입력 필드의 감쇠형 좌우 흔들림을 시작합니다. */
	void PlayNameInputShake();

	/** 진행 시간에 맞춰 닉네임 입력 필드의 좌우 위치를 갱신합니다. */
	void UpdateNameInputShake();

	/** 흔들림을 중단하고 닉네임 입력 필드를 원래 위치로 복원합니다. */
	void StopNameInputShake();

	/** NameErrorText에 오류를 표시하고 페이드 타이머를 시작합니다. */
	void ShowNameError(const FText& ErrorMessage);

	/** NameErrorText의 페이드 투명도를 갱신합니다. */
	void UpdateNameErrorFade();

	/** NameErrorText를 숨기고 페이드 상태를 초기화합니다. */
	void HideNameError();

	/** 닉네임 확인 중 입력 필드와 확인 버튼의 활성 상태를 갱신합니다. */
	void SetNameInputEnabled(bool bEnabled);

	/** 잘못된 이름을 확정하려고 했을 때 Blueprint에서 추가 오류 연출을 처리합니다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Name")
	void OnInvalidPlayerName();


// ─────────────────────────────────────────────────────────────
// Name Option
// ─────────────────────────────────────────────────────────────
protected:
	/** 닉네임으로 입력할 수 있는 최소 글자 수입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name|Validation", meta = (ClampMin = "1"))
	int32 MinPlayerNameLength = 2;

	/** 닉네임으로 입력할 수 있는 최대 글자 수입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name|Validation", meta = (ClampMin = "1"))
	int32 MaxPlayerNameLength = 9;

	/** 잘못된 닉네임이 감지되었을 때 입력 필드가 흔들리는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name|Error", meta = (ClampMin = "0.0"))
	float NameInputShakeDuration = 0.25f;

	/** 잘못된 닉네임이 감지되었을 때 입력 필드가 좌우로 이동하는 최대 거리입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name|Error", meta = (ClampMin = "0.0"))
	float NameInputShakeDistance = 10.0f;

	/** 입력 필드의 흔들림 위치를 갱신하는 시간 간격입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name|Error", meta = (ClampMin = "0.01"))
	float NameInputShakeInterval = 0.025f;

	/** 오류 문구가 완전한 불투명도로 유지되는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name|Error", meta = (ClampMin = "0.0"))
	float NameErrorDisplayDuration = 0.75f;

	/** 오류 문구가 점차 투명해지는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name|Error", meta = (ClampMin = "0.0"))
	float NameErrorFadeDuration = 0.5f;

	/** 오류 문구의 투명도를 갱신하는 시간 간격입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name|Error", meta = (ClampMin = "0.01"))
	float NameErrorFadeInterval = 0.025f;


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

	/** 닉네임 검증 오류를 표시하는 텍스트입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameErrorText;

	/** 닉네임 중복 여부를 조회하는 MongoDB 서브시스템입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UMongoAPISubsystem> MongoAPISubsystem;


// ─────────────────────────────────────────────────────────────
// Name State
// ─────────────────────────────────────────────────────────────
private:
	/** 중복 확인 결과를 기다리는 닉네임입니다. */
	FString PendingPlayerName;

	/** MongoDB 닉네임 중복 확인 요청을 기다리는 중인지 나타냅니다. */
	bool bCheckingPlayerName = false;

	/** 최대 글자 수 적용 중 OnTextChanged가 재진입하는 것을 방지합니다. */
	bool bUpdatingNameFieldText = false;

	/** 오류 텍스트 페이드가 시작된 뒤 경과한 시간입니다. */
	float NameErrorFadeElapsed = 0.0f;

	/** 흔들림을 시작하기 전 NameField의 Render Translation입니다. */
	FVector2D NameFieldBaseTranslation = FVector2D::ZeroVector;

	/** 현재 NameField 흔들림의 누적 진행 시간입니다. */
	float NameInputShakeElapsed = 0.0f;

	/** 현재 NameField 흔들림이 진행 중인지 나타냅니다. */
	bool bNameInputShakeActive = false;

	/** NameField의 흔들림 위치를 반복 갱신하는 타이머입니다. */
	FTimerHandle NameInputShakeTimerHandle;

	/** 오류 텍스트의 투명도를 반복 갱신하는 타이머입니다. */
	FTimerHandle NameErrorFadeTimerHandle;
};
