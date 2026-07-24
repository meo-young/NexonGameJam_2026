#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "NGJGameplayAbility.generated.h"

class ANGJCharacter;
class UNGJAbilitySystemComponent;
class ANGJPlayerController;

UCLASS()
class NEXONGAMEJAM_API UNGJGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	ANGJPlayerController* GetPPlayerControllerFromActorInfo() const;
	UNGJAbilitySystemComponent* GetPAbilitySystemComponentFromActorInfo() const;
	ANGJCharacter* GetPCharacterFromActorInfo() const;
	
};
