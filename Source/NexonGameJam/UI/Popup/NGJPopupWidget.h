#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "NGJPopupWidget.generated.h"

class URichTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNGJPopupFinished);

UCLASS()
class NEXONGAMEJAM_API UNGJPopupWidget : public UNGJUserWidget
{
	GENERATED_BODY()

public:
	/** Displays the current answer and starts the complete popup sequence. */
	void PlayPopup(const FString& AnswerWord);

	UPROPERTY(BlueprintAssignable, Category = "Popup")
	FNGJPopupFinished OnPopupFinished;

protected:
	virtual void NativeDestruct() override;

	/** Shared duration of the fade-in and fade-out phases. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Popup|Timing", meta = (ClampMin = "0.0"))
	float FadeDuration = 0.5f;

	/** Time for which the popup remains fully visible. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Popup|Timing", meta = (ClampMin = "0.0"))
	float HoldDuration = 2.0f;

	/** Delay between the popup disappearing and gameplay starting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Popup|Timing", meta = (ClampMin = "0.0"))
	float GameStartDelay = 1.0f;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<URichTextBlock> PopupText;

private:
	void UpdatePopup();

	float PopupElapsedTime = -1.0f;
	FTimerHandle PopupTimerHandle;
};
