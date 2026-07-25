#include "NGJPlayerCameraManager.h"

void ANGJPlayerCameraManager::ApplyCameraModifiers(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	Super::ApplyCameraModifiers(DeltaTime, InOutPOV);

	if (!bIsShaking)
	{
		return;
	}

	ShakeElapsed += DeltaTime;
	if (ShakeElapsed >= ShakeDuration)
	{
		bIsShaking = false;
		return;
	}

	// 지속시간이 지날수록 세기가 0으로 선형 감쇠합니다.
	const float RemainingRatio = 1.0f - (ShakeElapsed / ShakeDuration);
	const float CurrentIntensity = ShakeIntensity * RemainingRatio;

	// Top-Down 시점이므로 화면상 X/Y로 보이는 월드 X/Y 평면에서 흔듭니다.
	const FVector RandomOffset(FMath::RandRange(-1.0f, 1.0f), FMath::RandRange(-1.0f, 1.0f), 0.0f);
	InOutPOV.Location += RandomOffset * CurrentIntensity;
}

void ANGJPlayerCameraManager::StartShake(float Intensity, float Duration)
{
	ShakeIntensity = Intensity;
	ShakeDuration = FMath::Max(Duration, KINDA_SMALL_NUMBER);
	ShakeElapsed = 0.0f;
	bIsShaking = true;
}