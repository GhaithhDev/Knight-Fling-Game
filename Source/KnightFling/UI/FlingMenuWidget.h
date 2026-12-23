// Base of the screens that take the mouse (results, workshop, pause, map): asks for the map to be opened or
// closed when its key or a Map button is pressed. It has to look at the key first, because Slate otherwise
// uses Tab to walk from button to button. Reads Project Settings > Knight Fling > Controls.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "FlingMenuWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFlingMenuMap);

UCLASS(Abstract)
class KNIGHTFLING_API UFlingMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** The player asked for the map: open it, or close it if it is open. */
	UPROPERTY(BlueprintAssignable, Category = "Menu")
	FOnFlingMenuMap OnMap;

protected:
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** For the screen's Map button. */
	UFUNCTION()
	void HandleMapClicked();
};
