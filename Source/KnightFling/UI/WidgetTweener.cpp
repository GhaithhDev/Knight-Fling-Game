#include "UI/WidgetTweener.h"

#include "Components/Widget.h"

void FWidgetTweener::To(UWidget* Widget, EWidgetTweenChannel Channel, float From, float To, float Duration, EFlingEase Ease,
	float Delay, TFunction<void()> OnComplete)
{
	if (!Widget)
	{
		return;
	}
	Tweens.RemoveAll([Widget, Channel](const FTween& Tween) { return Tween.Widget == Widget && Tween.Channel == Channel; });

	FTween& Tween = Tweens.AddDefaulted_GetRef();
	Tween.Widget = Widget;
	Tween.Channel = Channel;
	Tween.From = From;
	Tween.To = To;
	Tween.Duration = FMath::Max(Duration, KINDA_SMALL_NUMBER);
	Tween.Delay = Delay;
	Tween.Ease = Ease;
	Tween.OnComplete = MoveTemp(OnComplete);

	// Without a delay the start value shows this frame, so a pop never flashes at full size first.
	if (Delay <= 0.f)
	{
		Apply(*Widget, Channel, From);
	}
}

void FWidgetTweener::Pop(UWidget* Widget, float Duration, float Delay, float FromScale, ESlateVisibility Visibility, TFunction<void()> OnComplete)
{
	if (!Widget)
	{
		return;
	}
	Widget->SetVisibility(Visibility);
	Apply(*Widget, EWidgetTweenChannel::Scale, FromScale);
	Apply(*Widget, EWidgetTweenChannel::Opacity, 0.f);
	To(Widget, EWidgetTweenChannel::Scale, FromScale, 1.f, Duration, EFlingEase::BackOut, Delay, MoveTemp(OnComplete));
	To(Widget, EWidgetTweenChannel::Opacity, 0.f, 1.f, Duration * 0.5f, EFlingEase::QuadOut, Delay);
}

void FWidgetTweener::PopHoldExit(UWidget* Widget, float PopSeconds, float HoldSeconds, float ExitSeconds, float FromScale)
{
	// The exit is queued from the pop's completion: queuing it now would replace the pop on the same channel.
	TWeakObjectPtr<UWidget> WeakWidget(Widget);
	Pop(Widget, PopSeconds, 0.f, FromScale, ESlateVisibility::HitTestInvisible,
		[this, WeakWidget, HoldSeconds, ExitSeconds]()
		{
			if (WeakWidget.IsValid())
			{
				Exit(WeakWidget.Get(), ExitSeconds, HoldSeconds);
			}
		});
}

void FWidgetTweener::Exit(UWidget* Widget, float Duration, float Delay, TFunction<void()> OnComplete)
{
	if (!Widget)
	{
		return;
	}
	TWeakObjectPtr<UWidget> WeakWidget(Widget);
	To(Widget, EWidgetTweenChannel::Opacity, 1.f, 0.f, Duration, EFlingEase::QuadIn, Delay);
	To(Widget, EWidgetTweenChannel::Scale, 1.f, 0.f, Duration, EFlingEase::BackIn, Delay,
		[WeakWidget, OnComplete = MoveTemp(OnComplete)]()
		{
			if (WeakWidget.IsValid())
			{
				WeakWidget->SetVisibility(ESlateVisibility::Collapsed);
			}
			if (OnComplete)
			{
				OnComplete();
			}
		});
}

void FWidgetTweener::Punch(UWidget* Widget, float Amount, float Duration)
{
	To(Widget, EWidgetTweenChannel::Scale, 1.f + Amount, 1.f, Duration, EFlingEase::QuadOut);
}

void FWidgetTweener::Cancel(UWidget* Widget)
{
	Tweens.RemoveAll([Widget](const FTween& Tween) { return Tween.Widget == Widget; });
}

void FWidgetTweener::Tick(float DeltaSeconds)
{
	TArray<TFunction<void()>> Finished;
	for (int32 Index = Tweens.Num() - 1; Index >= 0; --Index)
	{
		FTween& Tween = Tweens[Index];
		UWidget* Widget = Tween.Widget.Get();
		if (!Widget)
		{
			Tweens.RemoveAtSwap(Index);
			continue;
		}
		if (Tween.Delay > 0.f)
		{
			Tween.Delay -= DeltaSeconds;
			continue;
		}
		Tween.Elapsed += DeltaSeconds;
		const float Alpha = FMath::Min(Tween.Elapsed / Tween.Duration, 1.f);
		Apply(*Widget, Tween.Channel, FMath::Lerp(Tween.From, Tween.To, FlingEasing::Evaluate(Tween.Ease, Alpha)));
		if (Alpha >= 1.f)
		{
			if (Tween.OnComplete)
			{
				Finished.Add(MoveTemp(Tween.OnComplete));
			}
			Tweens.RemoveAtSwap(Index);
		}
	}
	// Run callbacks after the loop: they may start new tweens.
	for (TFunction<void()>& Callback : Finished)
	{
		Callback();
	}
}

void FWidgetTweener::Apply(UWidget& Widget, EWidgetTweenChannel Channel, float Value)
{
	switch (Channel)
	{
	case EWidgetTweenChannel::Scale:
		Widget.SetRenderScale(FVector2D(Value, Value));
		break;
	case EWidgetTweenChannel::Opacity:
		Widget.SetRenderOpacity(Value);
		break;
	case EWidgetTweenChannel::OffsetY:
		Widget.SetRenderTranslation(FVector2D(0.f, Value));
		break;
	}
}
