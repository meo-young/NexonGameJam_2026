#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PlayerProfileSubsystem.generated.h"

/** 플레이어 이름이 변경되었을 때 새 이름을 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FNGJPlayerNameChanged,
	FString, PlayerName
);

/**
 * 게임 실행 중 사용할 플레이어 정보를 관리하는 서브시스템입니다.
 * GameInstanceSubsystem이므로 레벨을 이동해도 저장된 플레이어 이름이 유지됩니다.
 */
UCLASS()
class NEXONGAMEJAM_API UPlayerProfileSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// Singleton
// ─────────────────────────────────────────────────────────────
public:
	/** WorldContextObject로 PlayerProfileSubsystem을 반환합니다. */
	static UPlayerProfileSubsystem& Get(const UObject* WorldContextObject);


// ─────────────────────────────────────────────────────────────
// Player Profile Event
// ─────────────────────────────────────────────────────────────
public:
	/** 플레이어 이름이 변경되었을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "Player Profile")
	FNGJPlayerNameChanged OnPlayerNameChanged;


// ─────────────────────────────────────────────────────────────
// Player Profile Function
// ─────────────────────────────────────────────────────────────
public:
	/** 앞뒤 공백을 제거한 플레이어 이름을 저장합니다. 빈 이름은 저장하지 않습니다. */
	UFUNCTION(BlueprintCallable, Category = "Player Profile")
	bool SetPlayerName(const FString& NewPlayerName);

	/** 현재 저장된 플레이어 이름을 반환합니다. */
	UFUNCTION(BlueprintPure, Category = "Player Profile")
	const FString& GetPlayerName() const { return PlayerName; }

	/** 사용할 수 있는 플레이어 이름이 저장되어 있는지 반환합니다. */
	UFUNCTION(BlueprintPure, Category = "Player Profile")
	bool HasPlayerName() const { return !PlayerName.IsEmpty(); }

	/** 저장된 플레이어 이름을 삭제합니다. */
	UFUNCTION(BlueprintCallable, Category = "Player Profile")
	void ClearPlayerName();


// ─────────────────────────────────────────────────────────────
// Player Profile State
// ─────────────────────────────────────────────────────────────
private:
	/** 현재 게임에서 사용할 플레이어 이름입니다. */
	UPROPERTY(VisibleAnywhere, BlueprintGetter = GetPlayerName, Category = "Player Profile")
	FString PlayerName;
};
