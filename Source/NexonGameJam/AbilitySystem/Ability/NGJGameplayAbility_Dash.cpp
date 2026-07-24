#include "NGJGameplayAbility_Dash.h"
#include "PaperZDCharacter.h"
#include "PaperZDAnimationComponent.h"
#include "NGJGameplayTags.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Actor/NGJAfterImage.h"
#include "AbilitySystem/NGJAbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

UNGJGameplayAbility_Dash::UNGJGameplayAbility_Dash()
{
	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(NGJGameplayTags::Ability_Type_Action_Dash);
	SetAssetTags(AssetTags);

	ActivationOwnedTags.AddTag(NGJGameplayTags::Status_Dashing);

	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UNGJGameplayAbility_Dash::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);

	if (!AfterImageClass || !AfterImagePool.IsEmpty())
	{
		return;
	}

	AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	UWorld* World = AvatarActor ? AvatarActor->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	// 대시 중 반복 재생할 잔상을 스폰 없이 재사용할 수 있도록 미리 준비해둡니다.
	AfterImagePool.Reserve(AfterImagePoolSize);
	for (int32 Index = 0; Index < AfterImagePoolSize; ++Index)
	{
		if (ANGJAfterImage* AfterImage = World->SpawnActor<ANGJAfterImage>(AfterImageClass, AvatarActor->GetActorTransform()))
		{
			AfterImage->SetActorHiddenInGame(true);
			AfterImagePool.Add(AfterImage);
		}
	}
}

void UNGJGameplayAbility_Dash::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		K2_EndAbility();
		return;
	}

	APaperZDCharacter* Character = Cast<APaperZDCharacter>(ActorInfo->AvatarActor.Get());
	UCharacterMovementComponent* CMC = Character ? Character->GetCharacterMovement() : nullptr;
	if (!CMC)
	{
		K2_EndAbility();
		return;
	}

	// 이동 입력 중이면 그 방향으로, 입력이 없으면 캐릭터가 바라보는 방향으로 대시합니다.
	FVector DashDirection = CMC->GetLastInputVector().GetSafeNormal2D();
	if (DashDirection.IsNearlyZero())
	{
		DashDirection = Character->GetActorForwardVector();
	}

	// 대시 중 무적 상태를 부여합니다(EndAbility에서 해제).
	if (UNGJAbilitySystemComponent* ASC = GetPAbilitySystemComponentFromActorInfo())
	{
		ASC->SetLooseGameplayTagCount(NGJGameplayTags::Status_Invincible, 1);
	}

	// 중력 백업 후 무중력 처리.
	CachedGravityScale = CMC->GravityScale;
	CMC->GravityScale = 0.0f;

	// 즉발성 임펄스로 대시 속도 적용.
	const FVector DashVelocity = DashDirection * DashSpeed;
	Character->LaunchCharacter(DashVelocity, true, true);

	// 대시 중 일정 간격으로 풀에서 잔상을 꺼내 재생합니다.
	if (!AfterImagePool.IsEmpty())
	{
		PlayNextAfterImage();
		GetWorld()->GetTimerManager().SetTimer(AfterImageTimerHandle, this, &ThisClass::PlayNextAfterImage, DashDuration/AfterImagePoolSize, true);
	}

	// DashDuration 후 어빌리티를 종료합니다.
	UAbilityTask_WaitDelay* WaitTask = UAbilityTask_WaitDelay::WaitDelay(this, DashDuration);
	WaitTask->OnFinish.AddDynamic(this, &ThisClass::K2_EndAbility);
	WaitTask->ReadyForActivation();
}

void UNGJGameplayAbility_Dash::PlayNextAfterImage()
{
	if (AfterImagePool.IsEmpty())
	{
		return;
	}

	APaperZDCharacter* Character = Cast<APaperZDCharacter>(GetAvatarActorFromActorInfo());
	if (!Character)
	{
		return;
	}

	AfterImagePoolIndex = (AfterImagePoolIndex + 1) % AfterImagePool.Num();
	if (ANGJAfterImage* AfterImage = AfterImagePool[AfterImagePoolIndex])
	{
		AfterImage->InitializeFromAnimationComponent(Character->GetAnimationComponent());
	}
}

void UNGJGameplayAbility_Dash::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AfterImageTimerHandle);
	}

	// 대시 중 부여했던 무적 상태를 해제합니다.
	if (UNGJAbilitySystemComponent* ASC = GetPAbilitySystemComponentFromActorInfo())
	{
		ASC->SetLooseGameplayTagCount(NGJGameplayTags::Status_Invincible, 0);
	}

	// 중력 복구 및 잔여 속도 감쇠.
	if (APaperZDCharacter* Character = Cast<APaperZDCharacter>(ActorInfo->AvatarActor.Get()))
	{
		if (UCharacterMovementComponent* CMC = Character->GetCharacterMovement())
		{
			CMC->GravityScale = CachedGravityScale;
			FVector Velocity = CMC->Velocity;
			Velocity.Z = 0.0f;
			CMC->Velocity = Velocity;
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
