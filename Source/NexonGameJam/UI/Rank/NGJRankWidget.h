#pragma once

#include "CoreMinimal.h"
#include "Data/Rank/NGJRankData.h"
#include "UI/NGJUserWidget.h"
#include "NGJRankWidget.generated.h"

class UButton;
class UPanelWidget;
class UScrollBox;
class UMongoAPISubsystem;
class UNGJRankEntry;

/** MongoDB 상위 랭킹과 현재 플레이어의 랭킹을 표시하는 위젯입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJRankWidget : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 뒤로가기 버튼의 이벤트를 등록합니다. */
	virtual void NativeOnInitialized() override;

	/** MongoDB 이벤트를 등록하고 랭킹 조회를 시작합니다. */
	virtual void NativeConstruct() override;

	/** MongoDB와 버튼 이벤트를 정리합니다. */
	virtual void NativeDestruct() override;


// ─────────────────────────────────────────────────────────────
// Rank Function
// ─────────────────────────────────────────────────────────────
public:
	/** 현재 설정된 플레이어 정보로 MongoDB 랭킹을 다시 조회합니다. */
	UFUNCTION(BlueprintCallable, Category = "랭킹")
	void LoadRankings();

	/** 게임을 끝낸 플레이어의 이름과 현재 점수를 설정하고 랭킹을 다시 조회합니다. */
	UFUNCTION(BlueprintCallable, Category = "랭킹")
	void SetCurrentPlayerData(const FString& PlayerName, int32 PlayerScore);

	/** 조회할 스테이지를 변경하고 해당 스테이지 랭킹을 다시 불러옵니다. */
	UFUNCTION(BlueprintCallable, Category = "랭킹")
	void SetCurrentStageIndex(int32 StageIndex);

protected:
	/** MongoDB에서 전달된 상위 랭킹과 현재 플레이어 Entry를 화면에 생성합니다. */
	UFUNCTION()
	void HandleRankDataLoaded(
		const TArray<FNGJRankData>& Rankings,
		FNGJRankData PlayerRank
	);

	/** MongoDB 랭킹 조회 실패를 Blueprint에 전달합니다. */
	UFUNCTION()
	void HandleRankRequestFailed(int32 StatusCode, FString ErrorMessage);

	/** 뒤로가기 버튼을 누르면 랭킹 위젯을 제거합니다. */
	UFUNCTION()
	void HandleBackButtonClicked();

	/** 랭킹 조회에 실패했을 때 Blueprint에서 오류 연출을 처리합니다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "랭킹")
	void OnRankLoadFailed(const FString& ErrorMessage);

private:
	/** 지정한 클래스와 데이터로 랭킹 Entry 하나를 생성합니다. */
	UNGJRankEntry* CreateRankEntry(
		TSubclassOf<UNGJRankEntry> EntryClass,
		const FNGJRankData& RankData
	);


// ─────────────────────────────────────────────────────────────
// Rank Option
// ─────────────────────────────────────────────────────────────
protected:
	/** 스크롤 영역에 생성할 일반 랭킹 Entry 클래스입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "랭킹")
	TSubclassOf<UNGJRankEntry> RankEntryWidgetClass;

	/** 화면 아래 고정 영역에 생성할 현재 플레이어 Entry 클래스입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "랭킹")
	TSubclassOf<UNGJRankEntry> PlayerRankEntryWidgetClass;

	/** MongoDB에서 가져와 표시할 최대 상위 랭킹 개수입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹", meta = (ClampMin = "1", ClampMax = "100"))
	int32 MaxRankCount = 10;

	/** 스크롤 영역의 각 랭킹 Entry 아래에 적용할 간격입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹", meta = (ClampMin = "0.0"))
	float RankEntrySpacing = 12.0f;

	/** 게임을 끝낸 현재 플레이어의 이름입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "랭킹", meta = (ExposeOnSpawn = "true"))
	FString CurrentPlayerName = TEXT("플레이어");

	/** 게임을 끝낸 현재 플레이어의 점수입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "랭킹", meta = (ExposeOnSpawn = "true"))
	int32 CurrentPlayerScore = 0;

	/** 조회할 스테이지 인덱스입니다. 음수이면 StageSubsystem의 현재 스테이지를 사용합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "랭킹", meta = (ExposeOnSpawn = "true", ClampMin = "-1"))
	int32 CurrentStageIndex = INDEX_NONE;


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** MongoDB 상위 랭킹 Entry가 추가되는 스크롤 영역입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> RankScrollBox;

	/** 현재 플레이어 Entry 하나가 추가되는 고정 영역입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> PlayerRankContainer;

	/** 랭킹 화면을 닫는 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BackButton;


// ─────────────────────────────────────────────────────────────
// Rank State
// ─────────────────────────────────────────────────────────────
private:
	/** MongoDB 랭킹 조회 이벤트를 제공하는 GameInstanceSubsystem입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UMongoAPISubsystem> MongoAPISubsystem;
};
