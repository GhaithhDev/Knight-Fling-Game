// Small tween runner for code-driven UI motion: pops (grow from 0 with overshoot), exits, punches,
// fades and slides on a widget's render transform. A widget owns one and ticks it from NativeTick.
// Starting a tween on a widget channel replaces the one already running there, so a delayed exit
// can never close something that was shown again since.
#pragma once

#include "CoreMinimal.h"
#include "Components/SlateWrapperTypes.h"
#include "Feel/FlingEasing.h"

class UWidget;

enum class EWidgetTweenChannel : uint8
{
	Scale,
	Opacity,
	OffsetY
};

class FWidgetTweener
{
public:
	void To(UWidget* Widget, EWidgetTweenChannel Channel, float From, float To, float Duration, EFlingEase Ease,
		float Delay = 0.f, TFunction<void()> OnComplete = nullptr);

	/**
	 * Shows the widget, growing from FromScale to 1 with an overshoot and fading in. Pass
	 * ESlateVisibility::Visible for anything clickable.
	 */
	void Pop(UWidget* Widget, float Duration, float Delay = 0.f, float FromScale = 0.f,
		ESlateVisibility Visibility = ESlateVisibility::HitTestInvisible, TFunction<void()> OnComplete = nullptr);

	/** Pops in, stays up for HoldSeconds, then exits. Showing it again restarts the whole sequence. */
	void PopHoldExit(UWidget* Widget, float PopSeconds, float HoldSeconds, float ExitSeconds, float FromScale = 0.f);

	/** Shrinks to 0 and fades out, then hides the widget. */
	void Exit(UWidget* Widget, float Duration, float Delay = 0.f, TFunction<void()> OnComplete = nullptr);

	/** Jumps 1 + Amount bigger and settles back. */
	void Punch(UWidget* Widget, float Amount, float Duration);

	void Cancel(UWidget* Widget);
	void Tick(float DeltaSeconds);

private:
	struct FTween
	{
		TWeakObjectPtr<UWidget> Widget;
		EWidgetTweenChannel Channel = EWidgetTweenChannel::Scale;
		float From = 0.f;
		float To = 1.f;
		float Duration = 0.f;
		float Delay = 0.f;
		float Elapsed = 0.f;
		EFlingEase Ease = EFlingEase::Linear;
		TFunction<void()> OnComplete;
	};

	static void Apply(UWidget& Widget, EWidgetTweenChannel Channel, float Value);

	TArray<FTween> Tweens;
};
