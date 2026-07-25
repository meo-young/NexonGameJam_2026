#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "NGJDescriptionWidget.generated.h"

class UButton;

/** 게임 설명을 표시하고 뒤로가기 버튼으로 닫을 수 있는 위젯입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJDescriptionWidget : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 뒤로가기 버튼의 클릭 이벤트를 등록합니다. */
	virtual void NativeOnInitialized() override;

	/** 뒤로가기 버튼의 클릭 이벤트를 정리합니다. */
	virtual void NativeDestruct() override;


// ─────────────────────────────────────────────────────────────
// Description Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 뒤로가기 버튼을 누르면 현재 설명 위젯을 화면에서 제거합니다. */
	UFUNCTION()
	void HandleBackButtonClicked();

	UFUNCTION()
	void HandleBackButtonHovered();

	UFUNCTION()
	void HandleBackButtonUnhovered();

	void ApplyBackButtonScale(bool bHovered);


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "설명|버튼 연출", meta = (ClampMin = "0.0"))
	float NormalBackButtonScale = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "설명|버튼 연출", meta = (ClampMin = "0.0"))
	float HoveredBackButtonScale = 1.0f;

	/** 현재 설명 위젯을 닫는 뒤로가기 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BackButton;
};
