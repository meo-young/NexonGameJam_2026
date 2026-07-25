#pragma once

#include "CoreMinimal.h"
#include "Data/Rank/NGJRankData.h"
#include "UI/NGJUserWidget.h"
#include "NGJRankStatusWidget.generated.h"

class UButton;
class UImage;
class UPanelWidget;
class UScrollBox;
class USizeBox;
class UTexture2D;
class UWorld;
class UMongoAPISubsystem;
class UNGJRankEntry;

UENUM(BlueprintType)
enum class ENGJRankStatus : uint8
{
	Win,
	Lose,
	Rank
};

/** MongoDB 상위 랭킹과 현재 플레이어의 랭킹을 표시하는 위젯입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJRankStatusWidget : public UNGJUserWidget
{
	GENERATED_BODY()

public:
	/** 스테이지 선택 레벨의 기본 경로를 설정합니다. */
	UNGJRankStatusWidget(const FObjectInitializer& ObjectInitializer);

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 다시하기·나가기 버튼의 이벤트를 등록합니다. */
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
	void SetCurrentPlayerData(
		const FString& PlayerName,
		int32 PlayerScore,
		int32 StageIndex = 0
	);

	/** 현재 플레이어 기록을 DB에 제출할지 설정합니다. */
	UFUNCTION(BlueprintCallable, Category = "랭킹")
	void SetShouldSubmitCurrentPlayerRank(bool bShouldSubmit);

	/** 조회할 스테이지를 변경하고 해당 스테이지의 랭킹을 다시 불러옵니다. */
	UFUNCTION(BlueprintCallable, Category = "랭킹")
	void SetCurrentStageIndex(int32 StageIndex);

	/** 결과 상태를 설정하고 RankImage를 Win/Lose 이미지로 갱신합니다. */
	UFUNCTION(BlueprintCallable, Category = "랭킹|결과")
	void SetRankStatus(ENGJRankStatus NewStatus);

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

	/** 다시하기 버튼을 누르면 현재 플레이 중인 레벨을 다시 엽니다. */
	UFUNCTION()
	void HandleRetryButtonClicked();

	/** 나가기 버튼을 누르면 스테이지 선택 레벨로 이동합니다. */
	UFUNCTION()
	void HandleExitButtonClicked();

	/** 랭킹 조회에 실패했을 때 Blueprint에서 오류 연출을 처리합니다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "랭킹")
	void OnRankLoadFailed(const FString& ErrorMessage);

private:
	/** 지정한 클래스와 데이터로 랭킹 Entry 하나를 생성합니다. */
	UNGJRankEntry* CreateRankEntry(
		TSubclassOf<UNGJRankEntry> EntryClass,
		const FNGJRankData& RankData
	);

	/** 1·2·3등 Entry의 CountText와 RankText에 설정된 강조 색상을 적용합니다. */
	void ApplyTopRankTextColor(
		UNGJRankEntry* RankEntry,
		int32 Rank
	) const;

	/** 현재 승패 상태에 맞는 이미지를 RankImage에 적용합니다. */
	void UpdateRankImage();

	/** 현재 상태에 맞춰 뒤로가기·다시하기·나가기 버튼을 표시합니다. */
	void UpdateActionButtons();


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

	/** Ranking list viewport height. Prevents the ScrollBox from growing with its entries. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank", meta = (ClampMin = "1.0"))
	float RankScrollViewportHeight = 553.0f;

	/** 1등 Entry의 CountText와 RankText에 적용할 색상입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹|상위 순위 색상")
	FLinearColor FirstPlaceTextColor = FLinearColor(1.0f, 0.72f, 0.08f, 1.0f);

	/** 2등 Entry의 CountText와 RankText에 적용할 색상입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹|상위 순위 색상")
	FLinearColor SecondPlaceTextColor = FLinearColor(0.72f, 0.76f, 0.82f, 1.0f);

	/** 3등 Entry의 CountText와 RankText에 적용할 색상입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹|상위 순위 색상")
	FLinearColor ThirdPlaceTextColor = FLinearColor(0.80f, 0.42f, 0.16f, 1.0f);

	/** 게임을 끝낸 현재 플레이어의 이름입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "랭킹", meta = (ExposeOnSpawn = "true"))
	FString CurrentPlayerName = TEXT("플레이어");

	/** 게임을 끝낸 현재 플레이어의 점수입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "랭킹", meta = (ExposeOnSpawn = "true"))
	int32 CurrentPlayerScore = 0;

	/** 현재 결과와 랭킹 조회가 속한 스테이지 인덱스입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "랭킹", meta = (ExposeOnSpawn = "true", ClampMin = "0"))
	int32 CurrentStageIndex = 0;

	/** 승리 기록일 때만 현재 플레이어 점수를 DB에 저장합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "랭킹", meta = (ExposeOnSpawn = "true"))
	bool bShouldSubmitCurrentPlayerRank = true;

	/** 승리 상태에서 RankImage에 표시할 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹|결과")
	TSoftObjectPtr<UTexture2D> WinImage;

	/** 패배 상태에서 RankImage에 표시할 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹|결과")
	TSoftObjectPtr<UTexture2D> LoseImage;

	/** 랭킹 조회 상태에서 RankImage에 표시할 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹|결과", meta = (DisplayName = "Rank Image"))
	TSoftObjectPtr<UTexture2D> RankStatusImage;

	/** 나가기 버튼을 눌렀을 때 이동할 스테이지 선택 레벨입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹")
	TSoftObjectPtr<UWorld> StageSelectLevel;

	/** 결과 화면에서 레벨을 이동하기 전 검정색으로 변하는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹|화면 전환", meta = (ClampMin = "0.0"))
	float TransitionFadeOutDuration = 0.75f;

	/** 이동한 레벨에서 검정 화면이 사라지는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "랭킹|화면 전환", meta = (ClampMin = "0.0"))
	float TransitionFadeInDuration = 0.75f;


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** MongoDB 상위 랭킹 Entry가 추가되는 스크롤 영역입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> RankScrollBox;

	/** Fixed-height runtime viewport that owns RankScrollBox. */
	UPROPERTY(Transient)
	TObjectPtr<USizeBox> RankScrollViewport;

	/** 현재 플레이어 Entry 하나가 추가되는 고정 영역입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> PlayerRankContainer;

	/** 현재 결과의 Win/Lose 이미지를 표시합니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> RankImage;

	/** 현재 스테이지를 처음부터 다시 시작하는 버튼입니다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> RetryButton;

	/** 현재 스테이지에서 나가 스테이지 선택 화면으로 이동하는 버튼입니다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ExitButton;

	/** 랭킹 조회 화면을 닫는 버튼입니다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> BackButton;


// ─────────────────────────────────────────────────────────────
// Rank State
// ─────────────────────────────────────────────────────────────
private:
	/** MongoDB 랭킹 조회 이벤트를 제공하는 GameInstanceSubsystem입니다. */
	UPROPERTY(Transient)
	TObjectPtr<UMongoAPISubsystem> MongoAPISubsystem;

	/** 위젯에 표시할 현재 승패 상태입니다. */
	UPROPERTY(Transient)
	ENGJRankStatus CurrentRankStatus = ENGJRankStatus::Win;
};
