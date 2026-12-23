// The pause screen: a small sheet of paper over the darkened game with Resume, the map, music and sound
// switches, and Quit. The player controller opens and closes it and pauses the game with it.
// Reads Project Settings > Knight Fling > UI, and the options subsystem.
#pragma once

#include "CoreMinimal.h"
#include "UI/FlingMenuWidget.h"
#include "UI/WidgetTweener.h"

#include "FlingPauseWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFlingPauseChoice);

UCLASS()
class KNIGHTFLING_API UFlingPauseWidget : public UFlingMenuWidget
{
	GENERATED_BODY()

public:
	void Open();
	void Close();

	UPROPERTY(BlueprintAssignable, Category = "Pause")
	FOnFlingPauseChoice OnResume;

	UPROPERTY(BlueprintAssignable, Category = "Pause")
	FOnFlingPauseChoice OnQuit;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> MapButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> MusicButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MusicText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SoundButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoundText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;

private:
	void BuildDefaultLayout();
	UButton* AddButton(UVerticalBox& Column, const FText& Label, UTextBlock** OutLabel = nullptr);
	void RefreshSwitches();
	void PlayPress() const;

	UFUNCTION()
	void HandleResumeClicked();

	UFUNCTION()
	void HandleMusicClicked();

	UFUNCTION()
	void HandleSoundClicked();

	UFUNCTION()
	void HandleQuitClicked();

	FWidgetTweener Tweener;
};
