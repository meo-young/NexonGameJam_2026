#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NGJAfterImage.generated.h"

class UPaperFlipbookComponent;
class UPaperZDAnimationComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * 캐릭터의 현재 스프라이트 포즈를 그대로 복제해 반투명하게 페이드아웃되는 잔상 이펙트입니다.
 */
UCLASS()
class NEXONGAMEJAM_API ANGJAfterImage : public AActor
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// Actor Interface
// ─────────────────────────────────────────────────────────────
public:
	ANGJAfterImage();
	virtual void Tick(float DeltaSeconds) override;


// ─────────────────────────────────────────────────────────────
// AfterImage Interface
// ─────────────────────────────────────────────────────────────
public:
	/** SourceAnimationComponent가 렌더링 중인 현재 포즈(플립북·프레임·트랜스폼)를 그대로 복제해 잔상을 초기화합니다. */
	void InitializeFromAnimationComponent(UPaperZDAnimationComponent* SourceAnimationComponent);

	/** 풀에서 꺼내 다시 사용할 때 호출합니다. 화면에 보이게 하고 페이드를 처음부터 다시 시작합니다. */
	void Activate();


// ─────────────────────────────────────────────────────────────
// Component
// ─────────────────────────────────────────────────────────────
protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPaperFlipbookComponent> FlipbookComponent;


// ─────────────────────────────────────────────────────────────
// Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 반투명 페이드에 사용할 머티리얼입니다. "Opacity" 스칼라 파라미터를 노출하고 있어야 합니다. */
	UPROPERTY(EditDefaultsOnly, Category = "변수")
	TObjectPtr<UMaterialInterface> AfterImageMaterial;

	/** 완전히 사라지기까지 걸리는 시간(초)입니다. */
	UPROPERTY(EditDefaultsOnly, Category = "변수")
	float FadeDuration = 0.25f;


// ─────────────────────────────────────────────────────────────
// Cache
// ─────────────────────────────────────────────────────────────
private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;

	float ElapsedTime = 0.0f;

};