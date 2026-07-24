#pragma once

#include "CoreMinimal.h"
#include "NGJGameplayAbility.h"
#include "NGJGameplayAbility_Dash.generated.h"

class ANGJAfterImage;

UCLASS()
class NEXONGAMEJAM_API UNGJGameplayAbility_Dash : public UNGJGameplayAbility
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// GameplayAbility Interface
// ─────────────────────────────────────────────────────────────
public:
	UNGJGameplayAbility_Dash();
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;


// ─────────────────────────────────────────────────────────────
// AfterImage Method
// ─────────────────────────────────────────────────────────────
private:
	/** 풀에서 다음 잔상을 꺼내 캐릭터의 현재 포즈로 재생합니다. 대시 중 타이머로 반복 호출됩니다. */
	void PlayNextAfterImage();


// ─────────────────────────────────────────────────────────────
// Dash Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 대시 이동 속도입니다 (uu/s). */
	UPROPERTY(EditDefaultsOnly, Category = "변수|대시")
	float DashSpeed = 2000.0f;

	/** 대시 지속 시간입니다 (초). */
	UPROPERTY(EditDefaultsOnly, Category = "변수|대시")
	float DashDuration = 0.1f;


// ─────────────────────────────────────────────────────────────
// AfterImage Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 대시 중 스폰할 잔상 액터 클래스입니다. 비어있으면 잔상을 스폰하지 않습니다. */
	UPROPERTY(EditDefaultsOnly, Category = "변수|잔상")
	TSubclassOf<ANGJAfterImage> AfterImageClass;

	/** 잔상 재생 간격입니다(초). */
	UPROPERTY(EditDefaultsOnly, Category = "변수|잔상")
	float AfterImageInterval = 0.03f;

	/** 미리 스폰해둘 잔상 풀 크기입니다. */
	UPROPERTY(EditDefaultsOnly, Category = "변수|잔상")
	int32 AfterImagePoolSize = 6;


// ─────────────────────────────────────────────────────────────
// Cache Variable
// ─────────────────────────────────────────────────────────────
private:
	/** 대시 시작 전 GravityScale 백업 값입니다. */
	float CachedGravityScale = 1.0f;

	/** 잔상 스폰 반복 타이머 핸들입니다. */
	FTimerHandle AfterImageTimerHandle;

	/** OnGiveAbility 시점에 미리 스폰해둔 잔상 풀입니다. */
	UPROPERTY()
	TArray<TObjectPtr<ANGJAfterImage>> AfterImagePool;

	/** 다음에 재사용할 풀 인덱스입니다. */
	int32 AfterImagePoolIndex = 0;
};
