#include "Settings/FlingUISettings.h"

#include "Settings/FlingColor.h"
#include "UI/FlingHUDWidget.h"
#include "UI/FlingMapScreenWidget.h"
#include "UI/FlingPauseWidget.h"
#include "UI/FlingResultsWidget.h"
#include "UI/FlingRoadPickerWidget.h"
#include "UI/FlingShopWidget.h"
#include "UI/FlingUpgradeRowWidget.h"

UFlingUISettings::UFlingUISettings()
{
	HUDWidgetClass = UFlingHUDWidget::StaticClass();
	ResultsWidgetClass = UFlingResultsWidget::StaticClass();
	ShopWidgetClass = UFlingShopWidget::StaticClass();
	PauseWidgetClass = UFlingPauseWidget::StaticClass();
	MapScreenWidgetClass = UFlingMapScreenWidget::StaticClass();
	UpgradeRowWidgetClass = UFlingUpgradeRowWidget::StaticClass();
	RoadPickerWidgetClass = UFlingRoadPickerWidget::StaticClass();

	PaperColor = FlingColor::Hex(TEXT("#FBF1E1"));
	InkColor = FlingColor::Hex(TEXT("#352622"));
	MutedTextColor = FlingColor::Hex(TEXT("#695047"));
	AccentColor = FlingColor::Hex(TEXT("#B43F2D"));
	GoldColor = FlingColor::Hex(TEXT("#9A6418"));
	GoldOnDarkColor = FlingColor::Hex(TEXT("#E8B264"));
	DisabledButtonColor = FlingColor::Hex(TEXT("#B7A48F"));
	RoadArrowColor = FlingColor::Hex(TEXT("#8F6540"));

	AimPrompt = FText::FromString(TEXT("W / S  aim        SPACE  wind up"));
	ChargePrompt = FText::FromString(TEXT("SPACE  release!"));
	FlightPrompt = FText::FromString(TEXT("A / D  steer"));
	ComboFormat = FText::FromString(TEXT("{0} hits"));
	ComboGoldFormat = FText::FromString(TEXT("gold x{0}"));
	SmashLabel = FText::FromString(TEXT("Smash!"));
	DashLabel = FText::FromString(TEXT("SPACE   Sword Dash"));
	SlamLabel = FText::FromString(TEXT("S   Shield Slam"));
	GoldLabel = FText::FromString(TEXT("GOLD"));
	MapLabel = FText::FromString(TEXT("Map"));
	MapHint = FText::FromString(TEXT("TAB  map"));
	MapCloseLabel = FText::FromString(TEXT("Close"));
	SkipPrompt = FText::FromString(TEXT("SPACE  skip"));
	ResultsTitle = FText::FromString(TEXT("Landed!"));
	DemoEndTitle = FText::FromString(TEXT("The Dragon's Tower!"));
	DemoEndSubtitle = FText::FromString(TEXT("You reached the end of the demo.\nWishlist Knight Fling to fling further!"));
	RoadEndTitle = FText::FromString(TEXT("Treasure!"));
	RoadEndSubtitle = FText::FromString(TEXT("This road ends here.\nTake the main road to fling further."));
	JunctionFoundLabel = FText::FromString(TEXT("A new road!"));
	JunctionFoundSubtitle = FText::FromString(TEXT("You reached a fork.\nChoose your path in the workshop."));
	NewBestLabel = FText::FromString(TEXT("New best!"));
	ContinueLabel = FText::FromString(TEXT("To the workshop"));
	ShopTitle = FText::FromString(TEXT("Workshop"));
	FlingLabel = FText::FromString(TEXT("Fling!"));
	MaxLabel = FText::FromString(TEXT("MAX"));
	UpgradesTabLabel = FText::FromString(TEXT("Upgrades"));
	RoadsTabLabel = FText::FromString(TEXT("Roads"));
	RoadsTitle = FText::FromString(TEXT("Choose Path"));
	LeftLabel = FText::FromString(TEXT("Left"));
	ForwardLabel = FText::FromString(TEXT("Forward"));
	RightLabel = FText::FromString(TEXT("Right"));
	RoadCostFormat = FText::FromString(TEXT("{0} gold"));
	FreeLabel = FText::FromString(TEXT("Free"));
	RoadChosenFormat = FText::FromString(TEXT("{0}: press Confirm to fly this way from the next fling on."));
	RoadTakenFormat = FText::FromString(TEXT("{0}: he flies this way now."));
	RoadClosedText = FText::FromString(TEXT("No road leads this way."));
	ConfirmRoadLabel = FText::FromString(TEXT("Confirm"));
	NextJunctionLabel = FText::FromString(TEXT("Next fork"));
	PauseTitle = FText::FromString(TEXT("Paused"));
	ResumeLabel = FText::FromString(TEXT("Resume"));
	MusicFormat = FText::FromString(TEXT("Music: {0}"));
	SoundFormat = FText::FromString(TEXT("Sounds: {0}"));
	OnLabel = FText::FromString(TEXT("on"));
	OffLabel = FText::FromString(TEXT("off"));
	QuitLabel = FText::FromString(TEXT("Quit"));
}
