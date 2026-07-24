#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MongoSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "MongoDB"))
class NEXONGAMEJAM_API UMongoSettings : public UDeveloperSettings
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// Developer Settings
// ─────────────────────────────────────────────────────────────
public:
	/** Project Settings에 표시할 설정 카테고리를 반환합니다. */
	virtual FName GetCategoryName() const override;

	/** Project Settings에 표시할 설정 섹션을 반환합니다. */
	virtual FName GetSectionName() const override;


// ─────────────────────────────────────────────────────────────
// MongoDB Connection
// ─────────────────────────────────────────────────────────────
public:
	/** MongoDB Atlas Database Access에서 생성한 사용자 아이디입니다. */
	UPROPERTY(Config, EditAnywhere, Category = "MongoDB", meta = (DisplayName = "아이디"))
	FString Username;

	/** MongoDB Atlas Database Access에서 생성한 사용자 비밀번호입니다. */
	UPROPERTY(Config, EditAnywhere, Category = "MongoDB", meta = (DisplayName = "비밀번호", PasswordField = true))
	FString Password;

	/**
	 * MongoDB Atlas 클러스터 호스트 주소입니다.
	 * 예: cluster0.abcde.mongodb.net
	 */
	UPROPERTY(
		Config,
		EditAnywhere,
		Category = "MongoDB",
		meta = (DisplayName = "클러스터 주소", ToolTip = "예: cluster0.abcde.mongodb.net")
	)
	FString ClusterAddress;

	/** 숫자 데이터를 저장할 MongoDB 데이터베이스 이름입니다. */
	UPROPERTY(Config, EditAnywhere, Category = "MongoDB")
	FString DatabaseName = TEXT("NexonGameJam");

	/** 숫자 데이터를 저장할 MongoDB 컬렉션 이름입니다. */
	UPROPERTY(Config, EditAnywhere, Category = "MongoDB")
	FString CollectionName = TEXT("numbers");

	/** 플레이어 이름과 점수를 저장할 MongoDB 랭킹 컬렉션 이름입니다. */
	UPROPERTY(Config, EditAnywhere, Category = "MongoDB")
	FString RankCollectionName = TEXT("rankings");
};
