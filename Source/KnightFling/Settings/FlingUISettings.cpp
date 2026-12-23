#include "Settings/FlingUISettings.h"

#include "Settings/FlingColor.h"
#include "UI/FlingHUDWidget.h"
#include "UI/FlingPauseWidget.h"
#include "UI/FlingResultsWidget.h"
#include "UI/FlingShopWidget.h"
#include "UI/FlingUpgradeRowWidget.h"

UFlingUISettings::UFlingUISettings()
{
	HUDWidgetClass = UFlingHUDWidget::StaticClass();
	ResultsWidgetClass = UFlingResultsWidget::StaticClass();
	ShopWidgetClass = UFlingShopWidget::StaticClass();
	PauseWidgetClass = UFlingPauseWidget::StaticClass();
	UpgradeRowWidgetClass = UFlingUpgradeRowWidget::StaticClass();

	PaperColor = FlingColor::Hex(TEXT("#FBF1E1"));
	InkColor = FlingColor::Hex(TEXT("#352622"));
	MutedTextColor = FlingColor::Hex(TEXT("#695047"));
	AccentColor = FlingColor::Hex(TEXT("#B43F2D"));
	GoldColor = FlingColor::Hex(TEXT("#9A6418"));
	GoldOnDarkColor = FlingColor::Hex(TEXT("#E8B264"));
	DisabledButtonColor = FlingColor::Hex(TEXT("#B7A48F"));

	AimPrompt = FText::FromString(TEXT("W / S  aim        SPACE  wind up"));
	ChargePrompt = FText::FromString(TEXT("SPACE  release!"));
	FlightPrompt = FText::FromString(TEXT("A / D  steer"));
	ComboFormat = FText::FromString(TEXT("{0} hits"));
	ComboGoldFormat = FText::FromString(TEXT("gold x{0}"));
	SmashLabel = FText::FromString(TEXT("Smash!"));
	DashLabel = FText::FromString(TEXT("SPACE   Sword Dash"));
	SlamLabel = FText::FromString(TEXT("S   Shield Slam"));
	GoldLabel = FText::FromString(TEXT("GOLD"));
	SkipPrompt = FText::FromString(TEXT("SPACE  skip"));
	ResultsTitle = FText::FromString(TEXT("Landed!"));
	DemoEndTitle = FText::FromString(TEXT("The Dragon's Tower!"));
	DemoEndSubtitle = FText::FromString(TEXT("You reached the end of the demo.\nWishlist Knight Fling to fling further!"));
	NewBestLabel = FText::FromString(TEXT("New best!"));
	ContinueLabel = FText::FromString(TEXT("To the workshop"));
	ShopTitle = FText::FromString(TEXT("Workshop"));
	FlingLabel = FText::FromString(TEXT("Fling!"));
	MaxLabel = FText::FromString(TEXT("MAX"));
	PauseTitle = FText::FromString(TEXT("Paused"));
	ResumeLabel = FText::FromString(TEXT("Resume"));
	MusicFormat = FText::FromString(TEXT("Music: {0}"));
	SoundFormat = FText::FromString(TEXT("Sounds: {0}"));
	OnLabel = FText::FromString(TEXT("on"));
	OffLabel = FText::FromString(TEXT("off"));
	QuitLabel = FText::FromString(TEXT("Quit"));
}
