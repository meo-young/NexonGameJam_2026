#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SeePlayerComponent.generated.h"

class AActor;
class UPaperFlipbookComponent;

/**
 * Makes an owner face a target while keeping its Paper2D sprite facing the camera.
 * Add this component to any enemy Blueprint derived from ACharacter/PaperZDCharacter.
 */
UCLASS(ClassGroup=(Enemy), meta=(BlueprintSpawnableComponent))
class NEXONGAMEJAM_API USeePlayerComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    USeePlayerComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    /** Sets the actor to watch. If left empty, player 0 is used automatically. */
    UFUNCTION(BlueprintCallable, Category = "See Player")
    void SetTargetActor(AActor* NewTarget);

    UFUNCTION(BlueprintCallable, Category = "See Player")
    AActor* GetTargetActor() const;

    /** Enables/disables all visual facing updates without removing the component. */
    UFUNCTION(BlueprintCallable, Category = "See Player")
    void SetSeePlayerEnabled(bool bEnabled);

protected:
    /** Target to face. BP_Player can be assigned here, or it is found from Player Index. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "See Player")
    TObjectPtr<AActor> TargetActor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "See Player")
    bool bAutoFindPlayer = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "See Player", meta = (ClampMin = "0"))
    int32 PlayerIndex = 0;

    /** Rotate the enemy Actor around Z so attacks and movement use the target-facing direction. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "See Player")
    bool bRotateOwnerToTarget = true;

    /** Makes the Paper2D Flipbook ignore the owner's rotation and face the active camera. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "See Player")
    bool bKeepSpriteFacingCamera = true;

    /** Per-project rotation correction for the Paper2D asset's local axis. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "See Player")
    FRotator SpriteRotationOffset = FRotator::ZeroRotator;

private:
    void FindSpriteComponent();
    void UpdateOwnerFacing();
    void UpdateSpriteFacingCamera();

    UPROPERTY(Transient)
    TObjectPtr<UPaperFlipbookComponent> SpriteComponent;
};
