#pragma once

#include "CoreMinimal.h"
#include "Data/Stage/NGJStageSelectData.h"
#include "UI/NGJUserWidget.h"
#include "NGJStageSelectWidget.generated.h"

class UButton;
class UDataTable;
class UTexture2D;
class UVerticalBox;
class UNGJStageEntryWidget;
class UWorld;

/** 일반·특수 스테이지를 필터링하고 스크롤 카드 목록을 생성하는 선택 화면입니다. */
UCLASS()
class NEXONGAMEJAM_API UNGJStageSelectWidget : public UNGJUserWidget
{
	GENERATED_BODY()

public:
	UNGJStageSelectWidget(const FObjectInitializer& ObjectInitializer);

// ─────────────────────────────────────────────────────────────
// User Widget Function
// ─────────────────────────────────────────────────────────────
protected:
	/** 카테고리 버튼과 뒤로가기 버튼의 클릭 이벤트를 등록합니다. */
	virtual void NativeOnInitialized() override;

	/** 화면이 표시되면 기본 카테고리의 스테이지 목록을 생성합니다. */
	virtual void NativeConstruct() override;

	/** 위젯 제거 시 버튼 이벤트와 생성된 카드 목록을 정리합니다. */
	virtual void NativeDestruct() override;


// ─────────────────────────────────────────────────────────────
// Stage Select Function
// ─────────────────────────────────────────────────────────────
public:
	/** 현재 선택된 카테고리에 해당하는 스테이지 카드 목록을 다시 생성합니다. */
	UFUNCTION(BlueprintCallable, Category = "스테이지")
	void RefreshStageList();

	/** 지정한 카테고리로 변경하고 스테이지 카드 목록을 다시 생성합니다. */
	UFUNCTION(BlueprintCallable, Category = "스테이지")
	void SelectCategory(ENGJStageCategory NewCategory);

protected:
	/** 일반 스테이지 카테고리를 선택합니다. */
	UFUNCTION()
	void HandleNormalStageButtonClicked();

	/** 특수 스테이지 카테고리를 선택합니다. */
	UFUNCTION()
	void HandleSpecialStageButtonClicked();

	/** 이전 화면으로 돌아갑니다. */
	UFUNCTION()
	void HandleBackButtonClicked();

	/** 선택한 카드의 스테이지 인덱스를 저장하고 해당 레벨로 이동합니다. */
	UFUNCTION()
	void HandleStageEntrySelected(int32 StageIndex);

	/** 카테고리가 변경된 뒤 Blueprint에서 버튼 선택 연출을 갱신합니다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "스테이지")
	void OnCategoryChanged(ENGJStageCategory NewCategory);

	/** 현재 카테고리에 맞춰 일반·특수 탭의 버튼, 아이콘, 텍스트 스타일을 갱신합니다. */
	void UpdateCategoryTabStyles();

	/** 지정한 탭 버튼과 내부 아이콘·텍스트에 활성 또는 비활성 스타일을 적용합니다. */
	void ApplyCategoryTabStyle(UButton* TabButton, bool bActive);

private:
	/** DataTable에서 지정한 인덱스에 해당하는 스테이지 정보를 찾습니다. */
	const FNGJStageSelectData* FindStageDataByIndex(int32 StageIndex) const;


// ─────────────────────────────────────────────────────────────
// Stage Select Option
// ─────────────────────────────────────────────────────────────
protected:
	/** 스테이지 카드 정보가 등록된 DataTable입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지")
	TObjectPtr<UDataTable> StageInfoDataTable;

	/** 스크롤 목록에 반복 생성할 스테이지 카드 위젯 클래스입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "스테이지")
	TSubclassOf<UNGJStageEntryWidget> StageEntryWidgetClass;

	/** 화면이 처음 열렸을 때 선택할 카테고리입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지")
	ENGJStageCategory DefaultCategory = ENGJStageCategory::Normal;

	/** 각 스테이지 카드 아래에 적용할 간격입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지", meta = (ClampMin = "0.0"))
	float StageEntrySpacing = 16.0f;

	/** 스테이지 버튼을 누른 뒤 화면이 검정색으로 변하는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지|화면 전환", meta = (ClampMin = "0.0"))
	float StageFadeOutDuration = 0.75f;

	/** 새 스테이지가 열린 뒤 검정 화면이 사라지는 시간입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지|화면 전환", meta = (ClampMin = "0.0"))
	float StageFadeInDuration = 0.75f;

	/** 뒤로가기 버튼을 눌렀을 때 이동할 레벨입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지")
	TSoftObjectPtr<UWorld> BackLevel;

	/** 활성화된 탭 버튼에 표시할 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지|탭 스타일")
	TSoftObjectPtr<UTexture2D> ActiveTabButtonImage;

	/** 활성화되지 않은 탭 버튼에 표시할 배경 이미지입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지|탭 스타일")
	TSoftObjectPtr<UTexture2D> InactiveTabButtonImage;

	/** 활성화된 탭의 텍스트 색상입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지|탭 스타일")
	FLinearColor ActiveTabTextColor = FLinearColor(0.35f, 0.05f, 0.04f, 1.0f);

	/** 활성화되지 않은 탭의 텍스트 색상입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지|탭 스타일")
	FLinearColor InactiveTabTextColor = FLinearColor(1.0f, 0.82f, 0.68f, 1.0f);

	/** 활성화된 탭의 아이콘 색상입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지|탭 스타일")
	FLinearColor ActiveTabIconColor = FLinearColor(0.35f, 0.05f, 0.04f, 1.0f);

	/** 활성화되지 않은 탭의 아이콘 색상입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "스테이지|탭 스타일")
	FLinearColor InactiveTabIconColor = FLinearColor(1.0f, 0.82f, 0.68f, 1.0f);


// ─────────────────────────────────────────────────────────────
// Widget Variable
// ─────────────────────────────────────────────────────────────
protected:
	/** 일반 스테이지 목록을 표시하는 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> NormalStageButton;

	/** 특수 스테이지 목록을 표시하는 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SpecialStageButton;

	/** 이전 화면으로 돌아가는 버튼입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BackButton;

	/** ScrollBox 안에서 스테이지 카드를 세로로 배치하는 목록입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> StageList;


// ─────────────────────────────────────────────────────────────
// Stage Select State
// ─────────────────────────────────────────────────────────────
protected:
	/** 현재 목록에 적용된 스테이지 카테고리입니다. */
	UPROPERTY(BlueprintReadOnly, Category = "스테이지")
	ENGJStageCategory CurrentCategory = ENGJStageCategory::Normal;
};
