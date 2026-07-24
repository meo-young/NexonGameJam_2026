#pragma once

#include "CoreMinimal.h"
#include "Data/Stage/NGJStageSelectData.h"
#include "UI/NGJUserWidget.h"
#include "NGJStageEntryWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;

/** 스테이지 카드가 선택되었을 때 해당 스테이지 인덱스를 전달합니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FNGJStageEntrySelected,
	int32, StageIndex
);

/** 스테이지 선택 목록에서 이름, 설명, 등수, 이미지를 표시하는 카드 위젯입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJStageEntryWidget : public UNGJUserWidget
{
	GENERATED_BODY()

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 카드 선택 버튼의 클릭 이벤트를 등록합니다. */
	virtual void NativeOnInitialized() override;

	/** 위젯 제거 시 카드 선택 버튼의 이벤트를 정리합니다. */
	virtual void NativeDestruct() override;


// ─────────────────────────────────────────────────────────────
// Stage Entry Function
// ─────────────────────────────────────────────────────────────
public:
	/** DataTable 행의 내용을 카드 UI에 적용합니다. */
	void ConfigureEntry(const FNGJStageSelectData& StageData);

protected:
	/** 카드가 선택되면 현재 스테이지 인덱스를 전달합니다. */
	UFUNCTION()
	void HandleStageButtonClicked();

	/** 카드 데이터가 적용된 뒤 Blueprint에서 잠금 상태 등의 연출을 갱신합니다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "스테이지")
	void OnEntryConfigured(bool bUnlocked);


// ─────────────────────────────────────────────────────────────
// Stage Entry Event
// ─────────────────────────────────────────────────────────────
public:
	/** 선택 가능한 스테이지 카드가 클릭되었을 때 호출됩니다. */
	UPROPERTY(BlueprintAssignable, Category = "스테이지")
	FNGJStageEntrySelected OnStageEntrySelected;


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 카드 전체를 선택할 수 있는 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> StageSelectButton;

	/** 스테이지 이름을 표시합니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StageNameText;

	/** 스테이지의 간단한 설명을 표시합니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StageDescriptionText;

	/** 스테이지 등수 또는 기록을 표시합니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StageRankText;

	/** 스테이지 미리보기 이미지를 표시합니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> StageThumbnailImage;


// ─────────────────────────────────────────────────────────────
// Stage Entry State
// ─────────────────────────────────────────────────────────────
private:
	/** 이 카드가 나타내는 0 기반 스테이지 인덱스입니다. */
	int32 StageIndex = INDEX_NONE;

	/** 현재 스테이지를 선택할 수 있는지 나타냅니다. */
	bool bStageUnlocked = false;
};
