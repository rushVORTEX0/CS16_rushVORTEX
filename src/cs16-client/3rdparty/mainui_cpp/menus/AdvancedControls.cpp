/*
Upgraded Mouse & Raw Input Settings Menu
*/

#include "q_client.h"
#include "Framework.h"
#include "MenuStrings.h"
#include "PicButton.h"
#include "CheckBox.h"
#include "Slider.h"
#include "SpinControl.h"
#include "Field.h"
#include "StringArrayModel.h"

#include <stdio.h>
#include <stdlib.h>

static const char *g_szAccelModes[] = {
	"Off (Pure 1:1)",
	"Classic",
	"Independent X/Y",
	"Quake / CS:GO"
};

class CAdvancedControls : public CMenuFramework
{
public:
	typedef CMenuFramework BaseClass;
	CAdvancedControls() : CMenuFramework( "CAdvancedControls" ) { }

	void ToggleLookCheckboxes( bool write );

private:
	void _Init( void ) override;
	void _VidInit( void ) override;
	void SaveAndPopMenu() override;

	void GetConfig( void );
	void PitchInvert( void );
	void SyncSensFromSlider();
	void SyncSensFromField();
	void UpdateAccelState();

	CMenuPicButton done, inputDev;

	CMenuCheckBox    rawinput;
	CMenuSlider      sensitivity;
	CMenuField       sensField;
	CMenuSlider      zoomRatio;
	CMenuSpinControl accelMode;
	CMenuSlider      accelExp;
	CMenuSlider      accelScale;
	CMenuCheckBox    lookFilter;
	CMenuCheckBox    invertMouse;
	CMenuField       yawField;

	CMenuCheckBox    crosshair;
	CMenuCheckBox    mouseLook;
	CMenuCheckBox    lookSpring;
	CMenuCheckBox    lookStrafe;
	CMenuCheckBox    autoaim;
};

void CAdvancedControls::SyncSensFromSlider()
{
	char buf[32];
	snprintf( buf, sizeof( buf ), "%.2f", sensitivity.GetCurrentValue() );
	sensField.SetBuffer( buf );
	EngFuncs::CvarSetValue( "sensitivity", sensitivity.GetCurrentValue() );
}

void CAdvancedControls::SyncSensFromField()
{
	const char *buf = sensField.GetBuffer();
	if( !buf || !buf[0] )
		return;
	char *endPtr = NULL;
	float val = (float)strtod( buf, &endPtr );
	if( endPtr == buf || val <= 0.0f )
		return;
	val = bound( 0.1f, val, 15.0f );
	sensitivity.SetCurrentValue( val );
	sensitivity.SetCvarValue( val );
	EngFuncs::CvarSetValue( "sensitivity", val );
}

void CAdvancedControls::UpdateAccelState()
{
	bool accelOff = ( (int)accelMode.GetCurrentValue() == 0 );
	accelExp.SetGrayed( accelOff );
	accelScale.SetGrayed( accelOff );
}

void CAdvancedControls::GetConfig()
{
	if( EngFuncs::GetCvarFloat( "m_pitch" ) < 0 )
		invertMouse.bChecked = true;
	else
		invertMouse.bChecked = false;

	kbutton_t *mlook = (kbutton_t *)EngFuncs::KEY_GetState( "in_mlook" );
	if( mlook )
		mouseLook.bChecked = ( mlook->state & 1 ) != 0;
	else
	{
		mouseLook.SetGrayed( true );
		mouseLook.bChecked = true;
	}

	rawinput.UpdateEditable();
	sensitivity.UpdateEditable();
	char buf[32];
	snprintf( buf, sizeof( buf ), "%.2f", sensitivity.GetCurrentValue() );
	sensField.SetBuffer( buf );

	zoomRatio.UpdateEditable();
	accelMode.UpdateEditable();
	accelExp.UpdateEditable();
	accelScale.UpdateEditable();
	lookFilter.UpdateEditable();
	yawField.UpdateEditable();

	crosshair.UpdateEditable();
	lookSpring.UpdateEditable();
	lookStrafe.UpdateEditable();
	autoaim.UpdateEditable();

	ToggleLookCheckboxes( false );
	UpdateAccelState();
}

void CAdvancedControls::PitchInvert()
{
	bool invert = invertMouse.bChecked;
	float m_pitch = EngFuncs::GetCvarFloat( "m_pitch" );
	if( ( invert && ( m_pitch > 0 ) ) || ( !invert && ( m_pitch < 0 ) ) )
		EngFuncs::CvarSetValue( "m_pitch", -m_pitch );
}

void CAdvancedControls::ToggleLookCheckboxes( bool write )
{
	lookSpring.SetGrayed( mouseLook.bChecked );
	lookStrafe.SetGrayed( mouseLook.bChecked );

	if( write )
	{
		if( mouseLook.bChecked )
			EngFuncs::ClientCmd( false, "+mlook\nbind _force_write\n" );
		else
			EngFuncs::ClientCmd( false, "-mlook\nbind _force_write\n" );
	}
}

void CAdvancedControls::SaveAndPopMenu()
{
	rawinput.WriteCvar();
	sensitivity.WriteCvar();
	zoomRatio.WriteCvar();
	accelMode.WriteCvar();
	accelExp.WriteCvar();
	accelScale.WriteCvar();
	lookFilter.WriteCvar();
	EngFuncs::CvarSetValue( "m_filter", lookFilter.bChecked ? 1.0f : 0.0f );
	yawField.WriteCvar();

	crosshair.WriteCvar();
	lookSpring.WriteCvar();
	lookStrafe.WriteCvar();
	autoaim.WriteCvar();

	ToggleLookCheckboxes( true );
	CMenuFramework::SaveAndPopMenu();
}

void CAdvancedControls::_Init( void )
{
	banner.szName = "MOUSE & RAW INPUT";
	banner.SetRect( 56, 32, 700, 60 );
	AddItem( banner );

	// Left column: Raw Input, Sensitivity & Acceleration
	const int c1 = 56;
	const int col1W = 360;
	int y = 128;

	rawinput.SetNameAndStatus( "Raw Mouse Input (m_rawinput)", "Direct hardware input bypassing Windows acceleration & scaling." );
	rawinput.LinkCvar( "m_rawinput" );
	rawinput.SetRect( c1, y, 24, 24 ); y += 64;

	sensitivity.SetNameAndStatus( "Mouse Sensitivity", "Primary aiming sensitivity (sensitivity)." );
	sensitivity.Setup( 0.1f, 15.0f, 0.05f );
	sensitivity.LinkCvar( "sensitivity" );
	sensitivity.SetRect( c1, y, 262, 22 );
	sensitivity.onChanged = VoidCb( &CAdvancedControls::SyncSensFromSlider );

	sensField.iMaxLength = 8;
	sensField.SetRect( c1 + 274, y - 5, 86, 32 );
	sensField.onChanged = VoidCb( &CAdvancedControls::SyncSensFromField );
	y += 66;

	zoomRatio.SetNameAndStatus( "Zoom Sensitivity Ratio", "Scoped sniper sensitivity multiplier (zoom_sensitivity_ratio)." );
	zoomRatio.Setup( 0.1f, 2.5f, 0.05f );
	zoomRatio.LinkCvar( "zoom_sensitivity_ratio" );
	zoomRatio.SetRect( c1, y, col1W, 22 ); y += 72;

	static CStringArrayModel accelModel( g_szAccelModes, 4 );
	accelMode.SetNameAndStatus( "Mouse Acceleration Mode", "Select acceleration curve (Off = Pure 1:1 raw tracking)." );
	accelMode.Setup( &accelModel );
	accelMode.LinkCvar( "m_customaccel", CMenuEditable::CVAR_VALUE );
	accelMode.onChanged = VoidCb( &CAdvancedControls::UpdateAccelState );
	accelMode.SetRect( c1, y, col1W, 32 ); y += 74;

	accelExp.SetNameAndStatus( "Acceleration Exponent", "Curve steepness when acceleration is active (m_customaccel_exponent)." );
	accelExp.Setup( 1.0f, 2.0f, 0.01f );
	accelExp.LinkCvar( "m_customaccel_exponent" );
	accelExp.SetRect( c1, y, col1W, 22 ); y += 66;

	accelScale.SetNameAndStatus( "Acceleration Scale", "Acceleration multiplier strength (m_customaccel_scale)." );
	accelScale.Setup( 0.0f, 0.2f, 0.005f );
	accelScale.LinkCvar( "m_customaccel_scale" );
	accelScale.SetRect( c1, y, col1W, 22 ); y += 54;

	lookFilter.SetNameAndStatus( "Mouse Filter (Smoothing)", "Averages mouse movement over two frames (m_filter)." );
	lookFilter.LinkCvar( "m_filter" );
	lookFilter.SetRect( c1, y, 24, 24 ); y += 38;

	invertMouse.SetNameAndStatus( "Invert Mouse (Pitch)", "Reverse vertical look direction." );
	invertMouse.onChanged = VoidCb( &CAdvancedControls::PitchInvert );
	invertMouse.SetRect( c1, y, 24, 24 );

	// Right column: Extra Controls & Actions
	const int c2 = 500;
	const int col2W = 280;
	int ry = 152;

	yawField.SetNameAndStatus( "Mouse Yaw (m_yaw)", "Horizontal degrees turned per count (default: 0.022)." );
	yawField.iMaxLength = 10;
	yawField.LinkCvar( "m_yaw" );
	yawField.SetRect( c2, ry, col2W, 32 ); ry += 64;

	mouseLook.SetNameAndStatus( "Mouse Look", "Use mouse to look around freely." );
	SET_EVENT( mouseLook.onChanged,
		((CAdvancedControls*)pSelf->Parent())->ToggleLookCheckboxes( true ) );
	mouseLook.SetRect( c2, ry, 24, 24 ); ry += 40;

	lookSpring.SetNameAndStatus( "Look Spring", "Return view to center when moving forward (requires Mouse Look off)." );
	lookSpring.LinkCvar( "lookspring" );
	lookSpring.SetRect( c2, ry, 24, 24 ); ry += 40;

	lookStrafe.SetNameAndStatus( "Look Strafe", "Strafe instead of turn with look modifier (requires Mouse Look off)." );
	lookStrafe.LinkCvar( "lookstrafe" );
	lookStrafe.SetRect( c2, ry, 24, 24 ); ry += 40;

	crosshair.SetNameAndStatus( "Crosshair Enabled", "Show aiming crosshair in-game." );
	crosshair.LinkCvar( "crosshair" );
	crosshair.SetRect( c2, ry, 24, 24 ); ry += 40;

	autoaim.SetNameAndStatus( "Auto-Aim", "Server-controlled aim assistance (sv_aim)." );
	autoaim.LinkCvar( "sv_aim" );
	autoaim.SetRect( c2, ry, 24, 24 ); ry += 62;

	inputDev.SetNameAndStatus( "Input Devices", "Toggle mouse, touch or gamepad controls." );
	inputDev.onReleased = UI_InputDevices_Menu;
	inputDev.SetRect( c2, ry, col2W, 42 );
	if( CL_IsActive() && !EngFuncs::GetCvarFloat( "host_serverstate" ) )
		inputDev.SetGrayed( true );

	done.SetNameAndStatus( "Done", "Save mouse settings and return." );
	done.SetRect( c2, 608, col2W, 44 );
	done.onReleased = VoidCb( &CAdvancedControls::SaveAndPopMenu );

	AddItem( rawinput );
	AddItem( sensitivity );
	AddItem( sensField );
	AddItem( zoomRatio );
	AddItem( accelMode );
	AddItem( accelExp );
	AddItem( accelScale );
	AddItem( lookFilter );
	AddItem( invertMouse );

	AddItem( yawField );
	AddItem( mouseLook );
	AddItem( lookSpring );
	AddItem( lookStrafe );
	AddItem( crosshair );
	AddItem( autoaim );
	AddItem( inputDev );
	AddItem( done );
}

void CAdvancedControls::_VidInit()
{
	GetConfig();
}

ADD_MENU( menu_advcontrols, CAdvancedControls, UI_AdvControls_Menu );
