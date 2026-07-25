#pragma once

#include "CoreMinimal.h"
#include "UI/NGJUserWidget.h"
#include "NGJVignetteWidget.generated.h"

class UImage;

UCLASS()
class NEXONGAMEJAM_API UNGJVignetteWidget : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 처음에는 비네트를 투명하고 보이지 않는 상태로 준비합니다. */
	virtual void NativeOnInitialized() override;

	/** 진행 중인 비네트 페이드의 투명도를 매 프레임 갱신합니다. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 위젯이 제거될 때 페이드 상태를 초기화합니다. */
	virtual void NativeDestruct() override;


// ─────────────────────────────────────────────────────────────
// Vignette Function
// ─────────────────────────────────────────────────────────────
public:
	/**
	 * 현재 투명도에서 1까지 나타난 뒤 다시 0까지 사라지는 효과를 재생합니다.
	 * 재생 도중 다시 호출하면 현재 투명도부터 Fade In을 다시 시작합니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "비네트")
	void PlayVignette();

private:
	/** 비네트 이미지의 투명도를 안전한 범위로 적용합니다. */
	void SetVignetteOpacity(float Opacity);

	/** 완전히 나타난 비네트를 Fade Out 상태로 전환합니다. */
	void BeginFadeOut();

	/** 애니메이션을 끝내고 비네트 위젯을 숨깁니다. */
	void FinishVignette();


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 화면 전체를 덮는 비네트 이미지입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> VignetteImage;


// ─────────────────────────────────────────────────────────────
// Vignette Option
// ─────────────────────────────────────────────────────────────
protected:
	/** 비네트가 현재 투명도에서 완전히 나타날 때까지 걸리는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "비네트|애니메이션", meta = (ClampMin = "0.0"))
	float FadeInDuration = 0.25f;

	/** 완전히 나타난 비네트가 다시 사라질 때까지 걸리는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "비네트|애니메이션", meta = (ClampMin = "0.0"))
	float FadeOutDuration = 0.5f;


// ─────────────────────────────────────────────────────────────
// Vignette State
// ─────────────────────────────────────────────────────────────
private:
	enum class EVignetteFadePhase : uint8
	{
		Idle,
		FadingIn,
		FadingOut
	};

	/** 현재 실행 중인 페이드 단계입니다. */
	EVignetteFadePhase FadePhase = EVignetteFadePhase::Idle;

	/** 현재 페이드 단계의 누적 진행 시간입니다. */
	float FadeElapsed = 0.0f;

	/** 현재 Fade In이 시작된 시점의 투명도입니다. */
	float FadeStartOpacity = 0.0f;
};
