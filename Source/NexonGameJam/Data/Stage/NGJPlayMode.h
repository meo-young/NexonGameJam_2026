#pragma once

#include "CoreMinimal.h"
#include "NGJPlayMode.generated.h"

/** Identifies which gameplay rules should be used after a stage entry is selected. */
UENUM(BlueprintType)
enum class ENGJPlayMode : uint8
{
	Normal UMETA(DisplayName = "Normal"),
	Endless UMETA(DisplayName = "Endless")
};
