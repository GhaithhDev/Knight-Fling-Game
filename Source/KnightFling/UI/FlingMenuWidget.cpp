#include "UI/FlingMenuWidget.h"

#include "Settings/FlingInputSettings.h"

FReply UFlingMenuWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!GetDefault<UFlingInputSettings>()->MapKeys.Contains(InKeyEvent.GetKey()))
	{
		return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
	}
	if (!InKeyEvent.IsRepeat())
	{
		OnMap.Broadcast();
	}
	return FReply::Handled();
}

void UFlingMenuWidget::HandleMapClicked()
{
	OnMap.Broadcast();
}
