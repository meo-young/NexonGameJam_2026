#include "Character/Component/SeePlayerComponent.h"

#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "PaperFlipbookComponent.h"

USeePlayerComponent::USeePlayerComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void USeePlayerComponent::BeginPlay()
{
    Super::BeginPlay();

    if (!TargetActor && bAutoFindPlayer)
    {
        TargetActor = UGameplayStatics::GetPlayerCharacter(this, PlayerIndex);
    }

    FindSpriteComponent();

    if (SpriteComponent && bKeepSpriteFacingCamera)
    {
        // The Flipbook follows the enemy's position, but no longer inherits its rotation.
        SpriteComponent->SetUsingAbsoluteRotation(true);
    }
}

void USeePlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!TargetActor && bAutoFindPlayer)
    {
        TargetActor = UGameplayStatics::GetPlayerCharacter(this, PlayerIndex);
    }

    if (bRotateOwnerToTarget)
    {
        UpdateOwnerFacing();
    }

    if (bKeepSpriteFacingCamera)
    {
        UpdateSpriteFacingCamera();
    }
}

void USeePlayerComponent::SetTargetActor(AActor* NewTarget)
{
    TargetActor = NewTarget;
}

AActor* USeePlayerComponent::GetTargetActor() const
{
    return TargetActor;
}

void USeePlayerComponent::SetSeePlayerEnabled(bool bEnabled)
{
    SetComponentTickEnabled(bEnabled);
}

void USeePlayerComponent::FindSpriteComponent()
{
    if (AActor* Owner = GetOwner())
    {
        SpriteComponent = Owner->FindComponentByClass<UPaperFlipbookComponent>();
    }
}

void USeePlayerComponent::UpdateOwnerFacing()
{
    AActor* Owner = GetOwner();
    if (!Owner || !TargetActor)
    {
        return;
    }

    FVector Direction = TargetActor->GetActorLocation() - Owner->GetActorLocation();
    Direction.Z = 0.f;

    if (!Direction.Normalize())
    {
        return;
    }

    Owner->SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));
}

void USeePlayerComponent::UpdateSpriteFacingCamera()
{
    if (!SpriteComponent)
    {
        FindSpriteComponent();
    }

    if (!SpriteComponent)
    {
        return;
    }

    if (APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, PlayerIndex))
    {
        SpriteComponent->SetUsingAbsoluteRotation(true);
        SpriteComponent->SetWorldRotation(CameraManager->GetCameraRotation() + SpriteRotationOffset);
    }
}
