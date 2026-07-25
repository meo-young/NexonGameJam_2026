#pragma once

#include "CoreMinimal.h"
#include "Data/Rank/NGJRankData.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MongoAPISubsystem.generated.h"

/** 데이터 저장 요청이 성공했을 때 결과 메시지를 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FNGJMongoDataSaved,
	FString, ResultMessage
);

/** MongoDB에서 조회한 모든 데이터를 배열로 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FNGJMongoDataLoaded,
	const TArray<int32>&, Numbers
);

/** MongoDB에서 조회한 상위 랭킹과 현재 플레이어의 랭킹을 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FNGJMongoRankDataLoaded,
	const TArray<FNGJRankData>&, Rankings,
	FNGJRankData, PlayerRank
);

/** 입력한 닉네임의 사용 가능 여부를 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FNGJMongoPlayerNameChecked,
	bool, bAvailable
);

/** 숫자 저장 요청이 실패했을 때 상태 코드와 오류 내용을 전달하는 델리게이트입니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FNGJMongoRequestFailed,
	int32, StatusCode,
	FString, ErrorMessage
);

UCLASS()
class NEXONGAMEJAM_API UMongoAPISubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// Singleton
// ─────────────────────────────────────────────────────────────
public:
	/** WorldContextObject를 사용하여 MongoAPISubsystem을 반환합니다. */
	static UMongoAPISubsystem& Get(const UObject* WorldContextObject);


// ─────────────────────────────────────────────────────────────
// Mongo API Event
// ─────────────────────────────────────────────────────────────
public:
	/** 숫자 1이 성공적으로 저장되었을 때 호출되는 이벤트입니다. */
	UPROPERTY(BlueprintAssignable, Category = "Mongo API")
	FNGJMongoDataSaved OnDataSaved;

	/** MongoDB의 모든 숫자 조회가 성공했을 때 호출되는 이벤트입니다. */
	UPROPERTY(BlueprintAssignable, Category = "Mongo API")
	FNGJMongoDataLoaded OnDataLoaded;

	/** 상위 랭킹과 현재 플레이어의 등수 계산이 완료되었을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "Mongo API")
	FNGJMongoRankDataLoaded OnRankDataLoaded;

	/** 닉네임 중복 확인이 완료되었을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "Mongo API")
	FNGJMongoPlayerNameChecked OnPlayerNameChecked;

	/** 숫자 저장 요청이 실패했을 때 호출되는 이벤트입니다. */
	UPROPERTY(BlueprintAssignable, Category = "Mongo API")
	FNGJMongoRequestFailed OnRequestFailed;


// ─────────────────────────────────────────────────────────────
// Mongo API Function
// ─────────────────────────────────────────────────────────────
public:
	/**
	 * MongoDB 컬렉션에 { "value": 1 } 문서를 직접 저장합니다.
	 * 접속 정보는 Project Settings의 MongoDB 설정을 사용합니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mongo API")
	void SaveData();

	/**
	 * MongoDB 컬렉션의 모든 문서를 조회하여 value 필드를 숫자 배열로 반환합니다.
	 * value 필드가 없거나 숫자 형식이 아닌 문서는 제외합니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mongo API")
	void LoadAllData();

	/**
	 * 점수가 높은 순서대로 최대 MaxRankCount개의 랭킹을 조회합니다.
	 * 현재 플레이어의 등수는 자신보다 높은 점수의 문서 수를 기준으로 계산합니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mongo API")
	void LoadRankData(
		const FString& CurrentPlayerName,
		int32 CurrentPlayerScore,
		int32 MaxRankCount = 10,
		int32 StageIndex = 0
	);

	/**
	 * 현재 플레이어의 기록을 닉네임 기준으로 저장한 뒤 전체 랭킹을 조회합니다.
	 * 같은 닉네임의 기록이 이미 있으면 더 적은 시도 횟수만 유지합니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mongo API")
	void SubmitRankData(
		const FString& CurrentPlayerName,
		int32 CurrentPlayerScore,
		int32 MaxRankCount = 10,
		int32 StageIndex = 0
	);

	/** 전체 랭킹 데이터에서 동일한 닉네임이 존재하는지 비동기로 확인합니다. */
	UFUNCTION(BlueprintCallable, Category = "Mongo API")
	void CheckPlayerNameAvailability(const FString& PlayerName);

private:
	void RequestRankData(
		const FString& CurrentPlayerName,
		int32 CurrentPlayerScore,
		int32 MaxRankCount,
		int32 StageIndex,
		bool bSaveCurrentPlayer
	);
};
