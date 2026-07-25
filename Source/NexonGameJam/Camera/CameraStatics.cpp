#include "CameraStatics.h"
#include "NGJPlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"

void UCameraStatics::PlayCameraShake(const UObject* WorldContextObject, float Intensity, float Duration)
{
	if (ANGJPlayerCameraManager* CameraManager = Cast<ANGJPlayerCameraManager>(UGameplayStatics::GetPlayerCameraManager(WorldContextObject, 0)))
	{
		CameraManager->StartShake(Intensity, Duration);
	}
}
