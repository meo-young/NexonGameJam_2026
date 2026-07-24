#include "NGJGameplayAbility.h"
#include "AbilitySystem/NGJAbilitySystemComponent.h"
#include "Character/NGJCharacter.h"
#include "Character/Player/NGJPlayerController.h"

ANGJPlayerController* UNGJGameplayAbility::GetPPlayerControllerFromActorInfo() const
{
	return (CurrentActorInfo ? Cast<ANGJPlayerController>(CurrentActorInfo->PlayerController.Get()) : nullptr);
}

UNGJAbilitySystemComponent* UNGJGameplayAbility::GetPAbilitySystemComponentFromActorInfo() const
{
	return (CurrentActorInfo ? Cast<UNGJAbilitySystemComponent>(CurrentActorInfo->AbilitySystemComponent.Get()) : nullptr);
}

ANGJCharacter* UNGJGameplayAbility::GetPCharacterFromActorInfo() const
{
	return (CurrentActorInfo ? Cast<ANGJCharacter>(CurrentActorInfo->AvatarActor.Get()) : nullptr);
}
