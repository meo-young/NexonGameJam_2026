#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/EngineTypes.h"
#include "TimerManager.h"
#include "EnemySpawnManager.generated.h"

class AActor;

/**
 * A level-placeable enemy spawner. It creates an actor at a random XY position
 * between configured minimum and maximum diameters around a selected level actor.
 */
UCLASS(Blueprintable)
class NEXONGAMEJAM_API AEnemySpawnManager : public AActor
{
    GENERATED_BODY()

public:
    AEnemySpawnManager();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    /** Starts the repeating spawn timer. Safe to call repeatedly. */
    UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
    void StartSpawning();

    /** Stops future automatic spawns. Already spawned enemies are unaffected. */
    UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
    void StopSpawning();

    /** Spawns one enemy immediately, if a class is set and the alive limit allows it. */
    UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
    AActor* SpawnEnemyOnce();

    /** Returns the next random spawn position. Z is always the current spawn-center actor Z. */
    UFUNCTION(BlueprintPure, Category = "Enemy Spawn")
    FVector GetRandomSpawnLocation() const;

    UFUNCTION(BlueprintPure, Category = "Enemy Spawn")
    int32 GetAliveEnemyCount() const;

    UFUNCTION(BlueprintPure, Category = "Enemy Spawn")
    int32 GetSpawnedEnemyCount() const;

    /** Resets the total-spawn counter, for example before starting a new wave. */
    UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
    void ResetSpawnedEnemyCount();

protected:
    /** Enemy Blueprint/class to spawn, for example BP_Melee. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn")
    TSubclassOf<AActor> SpawnActorClass;

    /**
     * Class of the level actor to use as the spawn-circle center, for example BP_Player.
     * The first matching actor in the level is used. When empty, Player 0 is used instead.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn|Center")
    TSubclassOf<AActor> SpawnCenterActorClass;

    /** Inner diameter of the random spawn ring. Actual inner radius is Min Spawn Diameter / 2. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn", meta = (ClampMin = "0.0", Units = "cm"))
    float MinSpawnDiameter = 1200.f;

    /** Outer diameter of the random spawn ring. Actual outer radius is Max Spawn Diameter / 2. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn", meta = (ClampMin = "0.0", Units = "cm"))
    float MaxSpawnDiameter = 2000.f;

    /** Minimum center-to-center diameter between enemies spawned by this manager. 0 disables the check. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn|Overlap Prevention", meta = (ClampMin = "0.0", Units = "cm"))
    float SpawnSeparationDiameter = 150.f;

    /** Number of random positions checked before giving up until the next spawn interval. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn|Overlap Prevention", meta = (ClampMin = "1"))
    int32 MaxSpawnAttempts = 10;

    /** Seconds between automatic spawn attempts. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn", meta = (ClampMin = "0.01", Units = "s"))
    float SpawnDelay = 2.f;

    /** Maximum enemies spawned by this manager that may remain alive. 0 means unlimited. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn", meta = (ClampMin = "0"))
    int32 MaxAliveEnemies = 10;

    /** Total number of enemies this manager may spawn. 0 means unlimited. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn", meta = (ClampMin = "0"))
    int32 TotalSpawnCount = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn")
    bool bAutoStart = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn")
    bool bSpawnImmediately = true;

    /** Do not spawn when the selected location is blocked. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Spawn")
    ESpawnActorCollisionHandlingMethod SpawnCollisionHandling =
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

private:
    UFUNCTION()
    void HandleSpawnedActorDestroyed(AActor* DestroyedActor);

    void SpawnEnemyTimerTick();
    void RemoveInvalidSpawnedActors();
    AActor* GetSpawnCenterActor() const;
    bool IsLocationSeparated(const FVector& Location) const;

    UPROPERTY(Transient)
    TArray<TWeakObjectPtr<AActor>> SpawnedActors;

    UPROPERTY(Transient)
    int32 SpawnedEnemyCount = 0;

    FTimerHandle SpawnTimerHandle;
};
