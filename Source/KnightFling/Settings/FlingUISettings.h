// UI tunables: the widget classes the player controller creates, the house look (paper, ink and plume-red
// colours, fonts and sizes), animation timings and every piece of on-screen text. The look follows page 8
// of Docs/ArtReference/Knight-Fling-Art-Guide.pdf.
// Project Settings > Knight Fling > UI.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingUISettings.generated.h"

class UFlingHUDWidget;
class UFlingMapScreenWidget;
class UFlingPauseWidget;
class UFlingResultsWidget;
class UFlingRoadPickerWidget;
class UFlingShopWidget;
class UFlingUpgradeRowWidget;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "UI"))
class KNIGHTFLING_API UFlingUISettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingUISettings();

	/** Widget classes. Point these at Widget Blueprints to replace the code-built placeholder layouts. */
	UPROPERTY(Config, EditAnywhere, Category = "Classes")
	TSoftClassPtr<UFlingHUDWidget> HUDWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "Classes")
	TSoftClassPtr<UFlingResultsWidget> ResultsWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "Classes")
	TSoftClassPtr<UFlingShopWidget> ShopWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "Classes")
	TSoftClassPtr<UFlingPauseWidget> PauseWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "Classes")
	TSoftClassPtr<UFlingMapScreenWidget> MapScreenWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "Classes")
	TSoftClassPtr<UFlingUpgradeRowWidget> UpgradeRowWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "Classes")
	TSoftClassPtr<UFlingRoadPickerWidget> RoadPickerWidgetClass;

	/** Font for titles, distance and big moments: a storybook serif. Empty uses the engine's Roboto. */
	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (AllowedClasses = "/Script/Engine.Font"))
	TSoftObjectPtr<UObject> HeadingFont;

	/** Font for labels and numbers: a plain sans serif. Empty uses the engine's Roboto. */
	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (AllowedClasses = "/Script/Engine.Font"))
	TSoftObjectPtr<UObject> BodyFont;

	/** Typeface inside both fonts. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FName FontTypeface = TEXT("Bold");

	/** Text sizes, in points. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	int32 HugeFontSize = 52;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	int32 LargeFontSize = 32;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	int32 MediumFontSize = 22;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	int32 SmallFontSize = 16;

	/** Paper-coloured edge round text drawn straight over the game, in pixels, so ink reads on any background. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	int32 SceneTextOutline = 3;

	/** Panel and button corner rounding, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float CornerRadius = 4.f;

	/** Panel and button ink outline thickness, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float OutlineWidth = 2.5f;

	/** Panels, and text on dark or red. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor PaperColor;

	/** Text, outlines, and the dark table in the workshop. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor InkColor;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor MutedTextColor;

	/** Plume red: buttons, charges, the gauge's needle. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor AccentColor;

	/** Gold on paper, and gold on the dark table. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor GoldColor;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor GoldOnDarkColor;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor DisabledButtonColor;

	/** The road picker: an open way that isn't chosen. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor RoadArrowColor;

	/** How much the game behind the results is darkened with ink (0 to 1). */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float ResultsShadeOpacity = 0.35f;

	/** The same behind the pause screen. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float PauseShadeOpacity = 0.55f;

	/** The same behind the map. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float MapShadeOpacity = 0.8f;

	/** Pause between the knight stopping and the results appearing, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float LandingBeatSeconds = 0.8f;

	/** Pop in: seconds, growing from 0 with a small overshoot. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float PopSeconds = 0.25f;

	/** Exit: seconds, shrinking to 0. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float ExitSeconds = 0.22f;

	/** Gap between result rows appearing, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float StaggerSeconds = 0.2f;

	/** Time for a number to count up from 0, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float CountUpSeconds = 0.6f;

	/** How long the launch grade stays up, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float GradeHoldSeconds = 0.7f;

	/** How long a zone banner stays up, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float BannerHoldSeconds = 1.1f;

	/** Fade to ink and back between screens: seconds each way, and seconds held covered. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float TransitionSeconds = 0.3f;

	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float TransitionHoldSeconds = 0.15f;

	/** Continue buttons breathe between scale 1 and this, once per period (seconds). */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float PulseScale = 1.06f;

	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float PulseSeconds = 0.8f;

	/** "+N" coin popups: rise in pixels, lifetime in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float CoinPopupRise = 90.f;

	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float CoinPopupSeconds = 0.8f;

	/** Coin counter scale punch when coins arrive (0.25 = 25% bigger for a moment). */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float CounterPunch = 0.25f;

	/** Coins grabbed within this long of the first share its popup, in seconds. Shorter than CoinPopupSeconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float CoinPopupGatherSeconds = 0.6f;

	/** Popups sit this far beside what caused them, in pixels, so they don't cover the knight. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float PopupSideOffset = 170.f;

	/** Combo count scale punch on each hit. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float ComboPunch = 0.35f;

	/** The steering hint shows on this many first runs, for this long, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	int32 FlightHintRuns = 4;

	UPROPERTY(Config, EditAnywhere, Category = "Timing")
	float FlightHintSeconds = 3.f;

	/** Feel preset played when an upgrade is bought (Project Settings > Feel). */
	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName UpgradeBoughtFeelPreset = TEXT("UpgradeBought");

	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName CannotAffordFeelPreset = TEXT("CannotAfford");

	/** Played for the buttons that move between screens. */
	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName ButtonFeelPreset = TEXT("ButtonPress");

	/** Played when the map opens and closes. */
	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName MapFeelPreset = TEXT("ButtonPress");

	/** While the results count up, when the count ends, and when the "New best!" stamp lands. */
	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName TallyFeelPreset = TEXT("TallyTick");

	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName TallyDoneFeelPreset = TEXT("TallyDone");

	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName NewBestFeelPreset = TEXT("NewBest");

	/** Gap between two ticks while counting, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	float TallyTickSeconds = 0.055f;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText AimPrompt;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText ChargePrompt;

	/** The steering hint. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText FlightPrompt;

	/** {0} is the number of hits; then what gold is multiplied by. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText ComboFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText ComboGoldFormat;

	/** Popup when a dash or slam breaks something. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText SmashLabel;

	/** Labels beside the ability diamonds: key first, then the move. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText DashLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText SlamLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText GoldLabel;

	/** The button that opens the map, the key hint under the minimap, and the button that closes the map. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText MapLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText MapHint;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText MapCloseLabel;

	/** Shown while the results are still counting. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText SkipPrompt;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText ResultsTitle;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText DemoEndTitle;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText DemoEndSubtitle;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText NewBestLabel;

	/** Results after reaching the treasure where a side road ends. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText RoadEndTitle;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText RoadEndSubtitle;

	/** Shown in flight, and under the results' title, when a junction is reached for the first time. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText JunctionFoundLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText JunctionFoundSubtitle;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText ContinueLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText ShopTitle;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText FlingLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText MaxLabel;

	/** The workshop's two pages, and the title of the second. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText UpgradesTabLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText RoadsTabLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText RoadsTitle;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText LeftLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText ForwardLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText RightLabel;

	/** {0} is the price of a way. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText RoadCostFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText FreeLabel;

	/** The line under the arrows. {0} is the road's name: chosen but not confirmed, then the one he takes now. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText RoadChosenFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText RoadTakenFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText RoadClosedText;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText ConfirmRoadLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText NextJunctionLabel;

	/** The pause screen. {0} in the two switches is the word for on or off. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText PauseTitle;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText ResumeLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText MusicFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText SoundFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText OnLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText OffLabel;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText QuitLabel;
};
