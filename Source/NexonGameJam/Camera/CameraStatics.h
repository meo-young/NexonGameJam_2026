#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CameraStatics.generated.h"

/**
 * 카메라 쉐이크 등 여러 클래스에서 공통으로 쓰는 카메라 연출 로직을 모아둔 정적 라이브러리입니다.
 */
UCLASS()
class NEXONGAMEJAM_API UCameraStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * WorldContextObject가 속한 월드의 (0번) 로컬 플레이어 카메라를 Intensity 세기로 Duration(초) 동안 흔듭니다.
	 * APPlayerCameraManager가 아니면 아무 동작도 하지 않습니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Camera", meta = (WorldContext = "WorldContextObject"))
	static void PlayCameraShake(const UObject* WorldContextObject, float Intensity, float Duration);

};