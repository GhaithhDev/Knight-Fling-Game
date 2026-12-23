#include "Core/FlingInputBuilder.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Settings/FlingInputSettings.h"

namespace
{
	UInputAction* MakeAction(UObject& Outer, const TCHAR* Name, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(&Outer, Name);
		Action->ValueType = ValueType;
		return Action;
	}

	void MapKeys(UInputMappingContext& Context, UInputAction& Action, const TArray<FKey>& Keys, bool bNegate = false)
	{
		for (const FKey& Key : Keys)
		{
			FEnhancedActionKeyMapping& Mapping = Context.MapKey(&Action, Key);
			if (bNegate)
			{
				Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(&Context));
			}
		}
	}
}

FFlingInputActions FlingInputBuilder::Build(UObject& Outer)
{
	const UFlingInputSettings* Settings = GetDefault<UFlingInputSettings>();

	FFlingInputActions Actions;
	Actions.Primary = MakeAction(Outer, TEXT("IA_Primary"), EInputActionValueType::Boolean);
	Actions.Slam = MakeAction(Outer, TEXT("IA_Slam"), EInputActionValueType::Boolean);
	Actions.Aim = MakeAction(Outer, TEXT("IA_Aim"), EInputActionValueType::Axis1D);
	Actions.Steer = MakeAction(Outer, TEXT("IA_Steer"), EInputActionValueType::Axis1D);
	Actions.Music = MakeAction(Outer, TEXT("IA_Music"), EInputActionValueType::Boolean);
	Actions.Pause = MakeAction(Outer, TEXT("IA_Pause"), EInputActionValueType::Boolean);
	Actions.Pause->bTriggerWhenPaused = true;
	Actions.Map = MakeAction(Outer, TEXT("IA_Map"), EInputActionValueType::Boolean);
	Actions.Map->bTriggerWhenPaused = true;
	Actions.Context = NewObject<UInputMappingContext>(&Outer, TEXT("IMC_Fling"));

	MapKeys(*Actions.Context, *Actions.Primary, Settings->PrimaryKeys);
	MapKeys(*Actions.Context, *Actions.Slam, Settings->SlamKeys);
	MapKeys(*Actions.Context, *Actions.Aim, Settings->AimUpKeys);
	MapKeys(*Actions.Context, *Actions.Aim, Settings->AimDownKeys, true);
	MapKeys(*Actions.Context, *Actions.Aim, Settings->AimAxisKeys);
	MapKeys(*Actions.Context, *Actions.Steer, Settings->SteerRightKeys);
	MapKeys(*Actions.Context, *Actions.Steer, Settings->SteerLeftKeys, true);
	MapKeys(*Actions.Context, *Actions.Steer, Settings->SteerAxisKeys);
	MapKeys(*Actions.Context, *Actions.Music, Settings->MusicKeys);
	MapKeys(*Actions.Context, *Actions.Pause, Settings->PauseKeys);
	MapKeys(*Actions.Context, *Actions.Map, Settings->MapKeys);
	return Actions;
}
