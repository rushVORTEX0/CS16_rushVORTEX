/*
Modernized Options Hub Menu
*/

#include "Framework.h"
#include "Bitmap.h"
#include "PicButton.h"
#include "YesNoMessageBox.h"

class CMenuOptions : public CMenuFramework
{
private:
	void _Init( void ) override;

public:
	typedef CMenuFramework BaseClass;
	CMenuOptions() : CMenuFramework( "CMenuOptions" ) { }

	CMenuYesNoMessageBox msgBox;
};

void CMenuOptions::_Init( void )
{
	banner.szName = "OPTIONS";
	banner.SetRect( 72, 48, 700, 72 );

	msgBox.SetMessage( L( "Check the Internet for updates?" ) );
	SET_EVENT( msgBox.onPositive, UI_OpenUpdatePage( false, true ) );
	msgBox.Link( this );

	AddItem( banner );

	CMenuPicButton *btn;
	int y = 160;
	const int step = 54;
	const int w = 320;
	const int h = 44;

	btn = AddButton( "Mouse & Raw Input", "Raw input, sensitivity, zoom ratio & mouse acceleration.",
		PC_ADV_CONTROLS, UI_AdvControls_Menu, 0 );
	btn->SetRect( 72, y, w, h ); y += step;

	btn = AddButton( "Crosshair Studio", "Center dot, outline, recoil follow & pro presets.",
		PC_CONTROLS, UI_Crosshair_Menu, 0 );
	btn->SetRect( 72, y, w, h ); y += step;

	btn = AddButton( "Skin Changer", "Equip custom weapon skins & gloves with 3D preview.",
		PC_CUSTOMIZE, UI_SkinChanger_Menu, 0 );
	btn->SetRect( 72, y, w, h ); y += step;

	btn = AddButton( "Gameplay & HUD", "Viewmodel, inspect, hitmarker, scope, C4 & speedometer.",
		PC_GAME_OPTIONS, UI_Gameplay_Menu, 0 );
	btn->SetRect( 72, y, w, h ); y += step;

	btn = AddButton( "Keyboard & Controls", "Change key bindings, touch and gamepad settings.",
		PC_CONTROLS, UI_Controls_Menu, 0 );
	btn->SetRect( 72, y, w, h ); y += step;

	btn = AddButton( "Video", "Resolution, rendering mode, brightness and HUD scale.",
		PC_VIDEO, UI_Video_Menu, 0 );
	btn->SetRect( 72, y, w, h ); y += step;

	btn = AddButton( "Audio", "Change sound volume and audio quality.",
		PC_AUDIO, UI_Audio_Menu, 0 );
	btn->SetRect( 72, y, w, h ); y += step + 12;

	btn = AddButton( "Done", "Return to the Main Menu.",
		PC_DONE, VoidCb( &CMenuOptions::Hide ), 0 );
	btn->SetRect( 72, y, w, h );
}

ADD_MENU( menu_options, CMenuOptions, UI_Options_Menu );
