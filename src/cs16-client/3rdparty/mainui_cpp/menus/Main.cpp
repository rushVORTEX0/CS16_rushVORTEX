/*
Modernized Dark Tactical Main Menu for Counter-Strike 1.6 Enhanced Edition
*/

#include "Framework.h"
#include "Action.h"
#include "Bitmap.h"
#include "PicButton.h"
#include "YesNoMessageBox.h"
#include "keydefs.h"
#include "MenuStrings.h"
#include "gameinfo.h"

class CMenuMain : public CMenuFramework
{
public:
	CMenuMain() : CMenuFramework( "CMenuMain" ) { }

	bool KeyDown( int key ) override;
	void Draw() override;
	void QuitDialogCb();

private:
	void _Init() override;
	void _VidInit() override;
	void Think() override;

	void VidInit( bool connected );
	void ApplyLanguage();
	void ToggleLanguage();
	void DisconnectCb();
	void DisconnectDialogCb();

	CMenuPicButton resumeGame;
	CMenuPicButton createGame;
	CMenuPicButton multiPlayer;
	CMenuPicButton skinChanger;
	CMenuPicButton crosshairStudio;
	CMenuPicButton gameplayHud;
	CMenuPicButton configuration;
	CMenuPicButton langToggle;
	CMenuPicButton disconnect;
	CMenuPicButton console;
	CMenuPicButton quit;

	CMenuYesNoMessageBox dialog;
};

void CMenuMain::QuitDialogCb()
{
	if( CL_IsActive() && EngFuncs::GetCvarFloat( "host_serverstate" ) && EngFuncs::GetCvarFloat( "maxplayers" ) == 1.0f )
		dialog.SetMessage( L( "StringsList_235" ) );
	else
		dialog.SetMessage( L( "GameUI_QuitConfirmationText" ) );

	dialog.onPositive.SetCommand( false, "quit \"menu dialog\"\n" );
	dialog.Show();
}

void CMenuMain::DisconnectCb()
{
	EngFuncs::ClientCmd( false, "disconnect\n" );
	VidInit( false );
	CalcPosition();
	CalcSizes();
	VidInitItems();
}

void CMenuMain::DisconnectDialogCb()
{
	dialog.onPositive = VoidCb( &CMenuMain::DisconnectCb );
	dialog.SetMessage( L( "Really disconnect?" ) );
	dialog.Show();
}

bool CMenuMain::KeyDown( int key )
{
	if( UI::Key::IsEscape( key ) )
	{
		if( CL_IsActive() )
		{
			if( !dialog.IsVisible() )
				UI_CloseMenu();
		}
		else
		{
			QuitDialogCb();
		}
		return true;
	}
	return CMenuFramework::KeyDown( key );
}

void CMenuMain::Draw()
{
	// Sleek left dark translucent sidebar panel
	int panelW = (int)( 370 * uiStatic.scaleX );
	UI_FillRect( 0, 0, panelW, ScreenHeight, 0xD90B1018 );
	int divW = (int)( uiStatic.scaleX );
	if( divW < 1 ) divW = 1;
	UI_FillRect( panelW, 0, divW, ScreenHeight, 0xFF243247 );

	// Branded header
	int padX = (int)( 36 * uiStatic.scaleX );
	int headerY = (int)( 58 * uiStatic.scaleY );
	UI_DrawString( uiStatic.hBigFont, Point( padX, headerY ),
		Size( panelW - padX * 2, (int)( 44 * uiStatic.scaleY ) ),
		"COUNTER-STRIKE 1.6", 0xFFF4F7FB,
		UI_BIG_CHAR_HEIGHT * uiStatic.scaleY * 0.85f, QM_LEFT, ETF_SHADOW | ETF_FORCECOL | ETF_NOSIZELIMIT );

	UI_DrawString( uiStatic.hSmallFont, Point( padX + 2, headerY + (int)( 42 * uiStatic.scaleY ) ),
		Size( panelW - padX * 2, (int)( 24 * uiStatic.scaleY ) ),
		"ENHANCED EDITION  |  by rushVORTEX", 0xFFF5A623,
		UI_SMALL_CHAR_HEIGHT * uiStatic.scaleY, QM_LEFT, ETF_FORCECOL | ETF_NOSIZELIMIT );

	int ruleY = headerY + (int)( 76 * uiStatic.scaleY );
	int ruleH = (int)( 2 * uiStatic.scaleY );
	if( ruleH < 2 ) ruleH = 2;
	UI_FillRect( padX, ruleY, panelW - padX * 2, ruleH, 0xFFF5A623 );

	// Right side subtle feature highlights when not in game
	if( !CL_IsActive() && ScreenWidth > panelW + (int)( 360 * uiStatic.scaleX ) )
	{
		int rx = ScreenWidth - (int)( 360 * uiStatic.scaleX );
		int ry = ScreenHeight - (int)( 120 * uiStatic.scaleY );
		int barW2 = (int)( 3 * uiStatic.scaleX );
		if( barW2 < 3 ) barW2 = 3;
		UI_FillRect( rx - (int)( 18 * uiStatic.scaleX ), ry, barW2, (int)( 62 * uiStatic.scaleY ), 0xFFF5A623 );
		UI_DrawString( uiStatic.hBoldFont, Point( rx, ry ),
			Size( (int)( 320 * uiStatic.scaleX ), (int)( 24 * uiStatic.scaleY ) ),
			"MODDED BY rushVORTEX", 0xFFEAF0F7,
			UI_SMALL_CHAR_HEIGHT * uiStatic.scaleY, QM_LEFT, ETF_SHADOW | ETF_FORCECOL | ETF_NOSIZELIMIT );
		UI_DrawString( uiStatic.hSmallFont, Point( rx, ry + (int)( 24 * uiStatic.scaleY ) ),
			Size( (int)( 320 * uiStatic.scaleX ), (int)( 38 * uiStatic.scaleY ) ),
			"Crosshair Studio  |  Skin Changer\nRaw Input & Mouse Tuning", 0xFF9FB0C7,
			UI_SMALLER_CHAR_HEIGHT * uiStatic.scaleY, QM_LEFT, ETF_FORCECOL | ETF_NOSIZELIMIT );
	}

	// Bottom muted build signature in sidebar
	UI_DrawString( uiStatic.hTinyFont, Point( padX, ScreenHeight - (int)( 42 * uiStatic.scaleY ) ),
		Size( panelW - padX * 2, (int)( 24 * uiStatic.scaleY ) ),
		"Xash3D FWGS  |  rushVORTEX", 0xFF6B7B90,
		UI_TINY_CHAR_HEIGHT * uiStatic.scaleY, QM_LEFT, ETF_FORCECOL | ETF_NOSIZELIMIT );

	CMenuFramework::Draw();
}

void CMenuMain::_Init( void )
{
	resumeGame.SetNameAndStatus( "Resume Game", "Return to the active match." );
	resumeGame.SetRect( 36, 175, 298, 44 );
	resumeGame.onReleased = UI_CloseMenu;

	createGame.SetNameAndStatus( "Play / Create Game", "Start a local server with bots or friends." );
	createGame.SetRect( 36, 228, 298, 44 );
	createGame.onReleased = UI_CreateGame_Menu;

	multiPlayer.SetNameAndStatus( "Find Servers", "Browse internet and LAN Counter-Strike servers." );
	multiPlayer.SetRect( 36, 281, 298, 44 );
	multiPlayer.onReleased = UI_MultiPlayer_Menu;

	skinChanger.SetNameAndStatus( "Skin Changer", "Customize weapon finishes with live 3D preview." );
	skinChanger.SetRect( 36, 334, 298, 44 );
	skinChanger.onReleased = UI_SkinChanger_Menu;

	crosshairStudio.SetNameAndStatus( "Crosshair Studio", "Center dot, outline, recoil follow & pro presets." );
	crosshairStudio.SetRect( 36, 387, 298, 40 );
	crosshairStudio.onReleased = UI_Crosshair_Menu;

	gameplayHud.SetNameAndStatus( "Gameplay & HUD", "Viewmodel, inspect, gloves, hitmarker, scope & bhop." );
	gameplayHud.SetRect( 36, 434, 298, 40 );
	gameplayHud.onReleased = UI_Gameplay_Menu;

	configuration.SetNameAndStatus( "Options", "Mouse raw input, controls, video and audio." );
	configuration.SetRect( 36, 440, 298, 44 );
	configuration.onReleased = UI_Options_Menu;

	langToggle.SetNameAndStatus( "Language: English [EN]", "Switch game & menu language between English and Turkish." );
	langToggle.SetRect( 36, 486, 298, 40 );
	langToggle.onReleased = VoidCb( &CMenuMain::ToggleLanguage );

	disconnect.SetNameAndStatus( "Disconnect", "Leave the current server." );
	disconnect.SetRect( 36, 493, 298, 44 );
	disconnect.onReleased = VoidCb( &CMenuMain::DisconnectDialogCb );

	console.SetNameAndStatus( "Console", "Open the developer command console." );
	console.SetRect( 36, 546, 298, 44 );
	SET_EVENT_MULTI( console.onReleased,
	{
		UI_SetActiveMenu( false );
		EngFuncs::KEY_SetDest( KEY_CONSOLE );
	});

	quit.SetNameAndStatus( "Quit", "Exit Counter-Strike 1.6." );
	quit.SetRect( 36, 610, 298, 44 );
	quit.onReleased = VoidCb( &CMenuMain::QuitDialogCb );

	dialog.Link( this );

	AddItem( resumeGame );
	AddItem( createGame );
	AddItem( multiPlayer );
	AddItem( skinChanger );
	AddItem( crosshairStudio );
	AddItem( gameplayHud );
	AddItem( configuration );
	AddItem( langToggle );
	AddItem( disconnect );
	AddItem( console );
	AddItem( quit );
}

void CMenuMain::ApplyLanguage()
{
	bool tr = ( EngFuncs::GetCvarFloat( "cl_lang" ) >= 0.5f );
	resumeGame.SetNameAndStatus(      tr ? "Oyuna Devam Et"         : "Resume Game",        tr ? "Aktif maca geri don." : "Return to the active match." );
	createGame.SetNameAndStatus(      tr ? "Oyna / Oda Kur"         : "Play / Create Game", tr ? "Botlarla veya arkadaslarla oyun kur." : "Start a local server with bots or friends." );
	multiPlayer.SetNameAndStatus(     tr ? "Sunucu Bul"             : "Find Servers",       tr ? "Internet ve LAN sunucularini listele." : "Browse internet and LAN Counter-Strike servers." );
	skinChanger.SetNameAndStatus(     tr ? "Skin & Ajan Degistirici": "Skin Changer",       tr ? "Silah, bicak, eldiven ve ajan modellerini sec." : "Customize weapons, knives, gloves & agents in 3D." );
	crosshairStudio.SetNameAndStatus( tr ? "Crosshair Studyosu"     : "Crosshair Studio",   tr ? "Nisangah ayarlari, pro hazirlar ve canli onizleme." : "Center dot, outline, recoil follow & pro presets." );
	gameplayHud.SetNameAndStatus(     tr ? "Oynanis & HUD"          : "Gameplay & HUD",     tr ? "FOV, viewmodel, hitmarker ve HUD ayarlari." : "FOV, viewmodel, hitmarker, scope & bhop." );
	configuration.SetNameAndStatus(   tr ? "Ayarlar"                : "Options",            tr ? "Fare, kontroller, goruntu ve ses ayarlari." : "Mouse raw input, controls, video and audio." );
	langToggle.SetNameAndStatus(      tr ? "Dil: Turkce  [TR]"      : "Language: English  [EN]", tr ? "Oyun dilini Ingilizce / Turkce olarak degistir." : "Switch game language between English and Turkish." );
	disconnect.SetNameAndStatus(      tr ? "Baglantiyi Kes"         : "Disconnect",         tr ? "Mevcut sunucudan cik." : "Leave the current server." );
	console.SetNameAndStatus(         tr ? "Konsol"                 : "Console",            tr ? "Gelistirici komut konsolunu ac." : "Open the developer command console." );
	quit.SetNameAndStatus(            tr ? "Oyundan Cik"            : "Quit",               tr ? "Counter-Strike 1.6'dan cik." : "Exit Counter-Strike 1.6." );
}

void CMenuMain::ToggleLanguage()
{
	bool tr = ( EngFuncs::GetCvarFloat( "cl_lang" ) >= 0.5f );
	EngFuncs::CvarSetValue( "cl_lang", tr ? 0.0f : 1.0f );
	ApplyLanguage();
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuMain::VidInit( bool connected )
{
	int x = 36;
	int y = 152;
	int step = 42;
	int w = 298;
	int h = 36;

	resumeGame.SetVisibility( connected );
	disconnect.SetVisibility( connected );

	if( connected )
	{
		resumeGame.SetRect( x, y, w, h );
		y += step;
	}

	createGame.SetRect( x, y, w, h );      y += step;
	multiPlayer.SetRect( x, y, w, h );     y += step;
	skinChanger.SetRect( x, y, w, h );     y += step;
	crosshairStudio.SetRect( x, y, w, h ); y += step;
	gameplayHud.SetRect( x, y, w, h );     y += step;
	configuration.SetRect( x, y, w, h );   y += step;
	langToggle.SetRect( x, y, w, h );      y += step;

	if( connected )
	{
		disconnect.SetRect( x, y, w, h );
		y += step;
	}

	console.SetRect( x, y, w, h ); y += step + 4;
	quit.SetRect( x, y, w, h );
	ApplyLanguage();
}

void CMenuMain::_VidInit()
{
	if( !CL_IsActive() )
	{
		EngFuncs::CvarSetValue( "sys_timescale", 1.0f );
		EngFuncs::CvarSetValue( "cl_chaos_mode", 0.0f );
		EngFuncs::CvarSetValue( "cl_quick_mode", 0.0f );
	}
	VidInit( CL_IsActive() );
}

void CMenuMain::Think()
{
	CMenuFramework::Think();
}

ADD_MENU( menu_main, CMenuMain, UI_Main_Menu );

static void UI_QuitDialog_f( void )
{
	if( !CL_IsActive() )
	{
		EngFuncs::ClientCmd( false, "quit \"menu\"\n" );
		return;
	}

	if( !UI_IsVisible() )
		UI_Main_Menu();

	menu_main->QuitDialogCb();
}
ADD_COMMAND( menu_quit, UI_QuitDialog_f );
