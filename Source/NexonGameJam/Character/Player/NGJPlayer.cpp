#include "NGJPlayer.h"
#include "InputActionValue.h"
#include "InputAction.h"
#include "Camera/CameraComponent.h"
#include "Character/NGJCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

ANGJPlayer::ANGJPlayer()
{
	{
		GetCharacterMovement()->bUseFlatBaseForFloorChecks = true;
	}
	
	{
		SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComponent"));
		SpringArmComponent->SetupAttachment(GetCapsuleComponent());
	}

	{
		CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
		CameraComponent->SetupAttachment(SpringArmComponent);
	}
}

void ANGJPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	const APlayerController* PC = GetController<APlayerController>();
	check(PC);
	
	const ULocalPlayer* LP = PC->GetLocalPlayer();
	check(LP);
	
	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	check(Subsystem);

	Subsystem->AddMappingContext(DefaultIMC, 0);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::DoMove);
		EIC->BindAction(DashAction, ETriggerEvent::Started, this, &ThisClass::DoDash);
		EIC->BindAction(AttackAction, ETriggerEvent::Started, this, &ThisClass::DoAttack);
		EIC->BindAction(Skill1Action, ETriggerEvent::Started, this, &ThisClass::DoSkill1);
	}
}

void ANGJPlayer::BeginPlay()
{
	Super::BeginPlay();
}

void ANGJPlayer::DoMove(const FInputActionValue& InputActionValue)
{
	if (!Controller)
	{
		return;
	}

	const FVector2D Value = InputActionValue.Get<FVector2D>();

	if (Value.X != 0.0f)
	{
		AddMovementInput(FVector::RightVector, Value.X);
	}

	if (Value.Y != 0.0f)
	{
		AddMovementInput(FVector::ForwardVector, Value.Y);
	}
}

void ANGJPlayer::DoDash()
{
	UE_LOG(LogTemp, Warning, TEXT("Dash"));
}

void ANGJPlayer::DoAttack()
{
	UE_LOG(LogTemp, Warning, TEXT("Attack"));
}

void ANGJPlayer::DoSkill1()
{
	UE_LOG(LogTemp, Warning, TEXT("Skill1"));
}