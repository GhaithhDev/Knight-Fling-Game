#include "Settings/FlingInputSettings.h"

UFlingInputSettings::UFlingInputSettings()
{
	PrimaryKeys = { EKeys::SpaceBar, EKeys::LeftMouseButton, EKeys::Gamepad_FaceButton_Bottom };
	SlamKeys = { EKeys::S, EKeys::Down, EKeys::RightMouseButton, EKeys::Gamepad_FaceButton_Right };
	AimUpKeys = { EKeys::W, EKeys::Up, EKeys::Gamepad_DPad_Up };
	AimDownKeys = { EKeys::S, EKeys::Down, EKeys::Gamepad_DPad_Down };
	AimAxisKeys = { EKeys::Gamepad_LeftY };
	SteerRightKeys = { EKeys::D, EKeys::Right, EKeys::Gamepad_DPad_Right };
	SteerLeftKeys = { EKeys::A, EKeys::Left, EKeys::Gamepad_DPad_Left };
	SteerAxisKeys = { EKeys::Gamepad_LeftX };
	MusicKeys = { EKeys::M };
	PauseKeys = { EKeys::Escape, EKeys::P, EKeys::Gamepad_Special_Right };
	MapKeys = { EKeys::Tab, EKeys::Gamepad_Special_Left };
}
