// The results screen after a run: a sheet of paper that pops in, then counts the distance first and the
// gold second, each big, then where the gold came from in small rows, with a NEW BEST stamp when earned.
// Reaching the Dragon's Tower swaps the title for the demo-end message. The primary input first skips to
// the end, then continues; the button breathes once everything is in.
// Reads Project Settings > Knight Fling > UI.
#pragma once

#include "CoreMinimal.h"
#include "Core/FlingTypes.h"
#include "UI/FlingMenuWidget.h"
#include "UI/WidgetTweener.h"

#include "FlingResultsWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFlingResultsContinue);

UCLASS()
class KNIGHTFLING_API UFlingResultsWidget : public UFlingMenuWidget
{
	GENERATED_BODY()

public:
	void ShowResults(const FFlingRunStats& Stats, const FFlingRunReward& Reward);
	void Hide();

	/** First press finishes the reveal at once; the next one continues. */
	void AdvanceOrSkip();

	UPROPERTY(BlueprintAssignable, Category = "Results")
	FOnFlingResultsContinue OnContinue;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SubtitleText;

	/** Rows are added here, one per line of the payout. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RowList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NewBestText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ContinueButton;

	/** Tells the player they can skip; replaced by the button once the count is done. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SkipText;

private:
	struct FCountUp
	{
		TWeakObjectPtr<UTextBlock> Text;
		int32 Target = 0;
		float StartTime = 0.f;
		FText Format;
	};

	void BuildDefaultLayout();
	void AddRow(const FText& Label, int32 Value, const FText& Format, bool bHighlight);
	void FinishReveal();
	void PlayTallyTick();
	void ShowContinue();
	static FText FormatValue(const FText& Format, int32 Value);

	UFUNCTION()
	void HandleContinueClicked();

	FWidgetTweener Tweener;
	TArray<FCountUp> CountUps;
	float RevealTime = 0.f;
	float ContinueTime = 0.f;
	float ContinueShownAt = -1.f;
	float NextTickTime = 0.f;
	bool bRevealing = false;
	bool bNewBest = false;
};
