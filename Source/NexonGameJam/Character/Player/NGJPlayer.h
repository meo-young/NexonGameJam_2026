#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "NexonGameJam/Character/NGJCharacter.h"
#include "NGJPlayer.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UInputAction;
class UInputMappingContext;
class UGameplayAbility;
class UNGJAbilitySystemComponent;
struct FInputActionValue;

UCLASS()
class NEXONGAMEJAM_API ANGJPlayer : public ANGJCharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ANGJPlayer();
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void BeginPlay() override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
protected:
	void DoMove(const FInputActionValue& InputActionValue);
	void DoDash();
	void DoAttack();
	void DoSkill1();

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> SpringArmComponent;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ability System")
	TObjectPtr<UNGJAbilitySystemComponent> AbilitySystemComponent;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "변수|입력")
	TObjectPtr<UInputMappingContext> DefaultIMC;
	
	UPROPERTY(EditDefaultsOnly, Category = "변수|입력")
	TObjectPtr<UInputAction> MoveAction;
	
	UPROPERTY(EditDefaultsOnly, Category = "변수|입력")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "변수|입력")
	TObjectPtr<UInputAction> DashAction;

	UPROPERTY(EditDefaultsOnly, Category = "변수|입력")
	TObjectPtr<UInputAction> Skill1Action;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "변수|어빌리티")
	TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;
};
