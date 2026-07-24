#include "Spawner/EnemySpawnManager.h"

#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AEnemySpawnManager::AEnemySpawnManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AEnemySpawnManager::BeginPlay()
{
    Super::BeginPlay();

    if (bAutoStart)
    {
        StartSpawning();
    }
}

void AEnemySpawnManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopSpawning();
    Super::EndPlay(EndPlayReason);
}

void AEnemySpawnManager::StartSpawning()
{
    if (GetWorldTimerManager().IsTimerActive(SpawnTimerHandle))
    {
        return;
    }

    if (bSpawnImmediately)
    {
        SpawnEnemyOnce();
    }

    GetWorldTimerManager().SetTimer(
        SpawnTimerHandle,
        this,
        &AEnemySpawnManager::SpawnEnemyTimerTick,
        FMath::Max(SpawnDelay, 0.01f),
        true);
}

void AEnemySpawnManager::StopSpawning()
{
    GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
}

void AEnemySpawnManager::SpawnEnemyTimerTick()
{
    SpawnEnemyOnce();
}

AActor* AEnemySpawnManager::SpawnEnemyOnce()
{
    RemoveInvalidSpawnedActors();

    if (TotalSpawnCount > 0 && SpawnedEnemyCount >= TotalSpawnCount)
    {
        StopSpawning();
        return nullptr;
    }

    if (!SpawnActorClass || (MaxAliveEnemies > 0 && SpawnedActors.Num() >= MaxAliveEnemies))
    {
        return nullptr;
    }

    for (int32 Attempt = 0; Attempt < FMath::Max(MaxSpawnAttempts, 1); ++Attempt)
    {
        const FVector SpawnLocation = GetRandomSpawnLocation();
        if (!IsLocationSeparated(SpawnLocation))
        {
            continue;
        }

        FActorSpawnParameters SpawnParameters;
        SpawnParameters.Owner = this;
        SpawnParameters.SpawnCollisionHandlingOverride = SpawnCollisionHandling;

        AActor* SpawnedActor = GetWorld()->SpawnActor<AActor>(
            SpawnActorClass,
            SpawnLocation,
            FRotator::ZeroRotator,
            SpawnParameters);

        if (!SpawnedActor)
        {
            continue;
        }

        SpawnedActors.Add(SpawnedActor);
        ++SpawnedEnemyCount;
        SpawnedActor->OnDestroyed.AddDynamic(this, &AEnemySpawnManager::HandleSpawnedActorDestroyed);

        if (TotalSpawnCount > 0 && SpawnedEnemyCount >= TotalSpawnCount)
        {
            StopSpawning();
        }

        return SpawnedActor;
    }

    return nullptr;
}

FVector AEnemySpawnManager::GetRandomSpawnLocation() const
{
    const AActor* SpawnCenterActor = GetSpawnCenterActor();
    if (!SpawnCenterActor)
    {
        return GetActorLocation();
    }

    const float RandomAngle = FMath::FRandRange(0.f, 2.f * PI);
    const FVector Direction(FMath::Cos(RandomAngle), FMath::Sin(RandomAngle), 0.f);
    const float InnerRadius = FMath::Min(MinSpawnDiameter, MaxSpawnDiameter) * 0.5f;
    const float OuterRadius = FMath::Max(MinSpawnDiameter, MaxSpawnDiameter) * 0.5f;
    // Sampling the squared radius makes positions uniformly random across the ring's area.
    const float Distance = FMath::Sqrt(FMath::FRandRange(
        FMath::Square(InnerRadius), FMath::Square(OuterRadius)));

    FVector SpawnLocation = SpawnCenterActor->GetActorLocation() + Direction * Distance;
    SpawnLocation.Z = SpawnCenterActor->GetActorLocation().Z;
    return SpawnLocation;
}

int32 AEnemySpawnManager::GetAliveEnemyCount() const
{
    int32 AliveCount = 0;
    for (const TWeakObjectPtr<AActor>& SpawnedActor : SpawnedActors)
    {
        if (SpawnedActor.IsValid())
        {
            ++AliveCount;
        }
    }

    return AliveCount;
}

int32 AEnemySpawnManager::GetSpawnedEnemyCount() const
{
    return SpawnedEnemyCount;
}

void AEnemySpawnManager::ResetSpawnedEnemyCount()
{
    SpawnedEnemyCount = 0;
}

void AEnemySpawnManager::HandleSpawnedActorDestroyed(AActor* DestroyedActor)
{
    SpawnedActors.RemoveAll([DestroyedActor](const TWeakObjectPtr<AActor>& SpawnedActor)
    {
        return !SpawnedActor.IsValid() || SpawnedActor.Get() == DestroyedActor;
    });
}

void AEnemySpawnManager::RemoveInvalidSpawnedActors()
{
    SpawnedActors.RemoveAll([](const TWeakObjectPtr<AActor>& SpawnedActor)
    {
        return !SpawnedActor.IsValid();
    });
}

AActor* AEnemySpawnManager::GetSpawnCenterActor() const
{
    if (SpawnCenterActorClass)
    {
        return UGameplayStatics::GetActorOfClass(this, SpawnCenterActorClass);
    }

    return UGameplayStatics::GetPlayerCharacter(this, 0);
}

bool AEnemySpawnManager::IsLocationSeparated(const FVector& Location) const
{
    if (SpawnSeparationDiameter <= 0.f)
    {
        return true;
    }

    const float MinDistanceSquared = FMath::Square(SpawnSeparationDiameter);
    for (const TWeakObjectPtr<AActor>& SpawnedActor : SpawnedActors)
    {
        if (SpawnedActor.IsValid() &&
            FVector::DistSquared2D(Location, SpawnedActor->GetActorLocation()) < MinDistanceSquared)
        {
            return false;
        }
    }

    return true;
}
