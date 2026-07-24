#pragma once

#include "CoreMinimal.h"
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
};
