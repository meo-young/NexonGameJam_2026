#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "NGJPlayerCameraManager.generated.h"

UCLASS()
class NEXONGAMEJAM_API ANGJPlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// CameraManager Interface
// ─────────────────────────────────────────────────────────────
public:
	virtual void ApplyCameraModifiers(float DeltaTime, FMinimalViewInfo& InOutPOV) override;


// ─────────────────────────────────────────────────────────────
// Shake Method
// ─────────────────────────────────────────────────────────────
public:
	/** 카메라를 Intensity 세기로 Duration(초) 동안 흔듭니다. 이미 흔들리는 중이면 새 값으로 덮어씁니다. */
	void StartShake(float Intensity, float Duration);


// ─────────────────────────────────────────────────────────────
// Shake Variable
// ─────────────────────────────────────────────────────────────
private:
	bool bIsShaking = false;

	/** 흔들림 세기(월드 단위, cm)입니다. 시간이 지날수록 이 값에서 0으로 선형 감쇠합니다. */
	float ShakeIntensity = 0.0f;

	/** 흔들림 지속시간(초)입니다. */
	float ShakeDuration = 0.0f;

	/** 흔들림 시작 후 경과 시간(초)입니다. */
	float ShakeElapsed = 0.0f;
};
