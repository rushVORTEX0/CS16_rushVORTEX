/*
Quick In-Game Command & Bot Control Menu (by rushVORTEX)
Opened / toggled via INS key (bind "INS" "menu_cmdpanel")
*/

#include "Framework.h"
#include "PicButton.h"
#include "CheckBox.h"
#include "SpinControl.h"
#include "StringArrayModel.h"

static const char *g_szBotDiffs[] = {
	"Easy (0)",
	"Normal (1)",
	"Hard (2)",
	"Expert (3)"
};

class CMenuCommandPanel : public CMenuFramework
{
public:
	CMenuCommandPanel() : CMenuFramework( "CMenuCommandPanel" ), m_iOpenedTime( 0 ) { }

	bool KeyDown( int key ) override;

private:
	int m_iOpenedTime;
	void _Init() override;
	void _VidInit() override;
	void ClosePanel();
	void ExecCmd( const char *cmd, bool closeMenu = false );
	void ToggleBotStop();
	void ToggleBotKnives();
	void ToggleAutoBalance();
	void ToggleNoTeamLimit();
	void ToggleInfAmmo();
	void ToggleBotDM();
	void ToggleLowPcMode();
	void OnBotDiffChanged();

	// Column 1: Bots
	CMenuPicButton   addBotTBtn;
	CMenuPicButton   addBotCTBtn;
	CMenuPicButton   addBots4Btn;
	CMenuPicButton   match5v5Btn;
	CMenuPicButton   kickBotsBtn;
	CMenuPicButton   killBotsBtn;
	CMenuCheckBox    botStopChk;
	CMenuCheckBox    botKnivesChk;
	CMenuSpinControl botDiffSpin;

	// Column 2: Match & Team Rules
	CMenuPicButton   restartBtn;
	CMenuPicButton   moneyBtn;
	CMenuPicButton   warmupBtn;
	CMenuPicButton   normalBtn;
	CMenuPicButton   muteRadioBtn;
	CMenuCheckBox    autoBalanceChk;
	CMenuCheckBox    noTeamLimitChk;
	CMenuCheckBox    infAmmoChk;
	CMenuCheckBox    botDmChk;
	CMenuCheckBox    lowPcModeChk;

	// Column 3: Quick Maps & Shortcuts
	CMenuPicButton   mapDust2Btn;
	CMenuPicButton   mapInfernoBtn;
	CMenuPicButton   mapNukeBtn;
	CMenuPicButton   mapTrainBtn;
	CMenuPicButton   mapAztecBtn;
	CMenuPicButton   mapItalyBtn;
	CMenuPicButton   skinsBtn;
	CMenuPicButton   xhairBtn;
	CMenuPicButton   closeBtn;
};

void CMenuCommandPanel::ClosePanel()
{
	if( CL_IsActive() )
		UI_CloseMenu();
	else
		Hide();
}

bool CMenuCommandPanel::KeyDown( int key )
{
	if( key == K_INS || key == 'h' || key == 'H' || key == K_ESCAPE )
	{
		// Ignore the same keypress that just opened the panel from in-game bind
		if( key != K_ESCAPE && ( uiStatic.realTime - m_iOpenedTime ) < 250 )
			return true;
		ClosePanel();
		return true;
	}
	return CMenuFramework::KeyDown( key );
}

void CMenuCommandPanel::ExecCmd( const char *cmd, bool closeMenu )
{
	EngFuncs::ClientCmd( false, cmd );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
	if( closeMenu )
		ClosePanel();
}

void CMenuCommandPanel::ToggleBotStop()
{
	EngFuncs::CvarSetValue( "bot_stop", botStopChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleBotKnives()
{
	EngFuncs::CvarSetValue( "bot_knives_only", botKnivesChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleAutoBalance()
{
	EngFuncs::CvarSetValue( "mp_autoteambalance", autoBalanceChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleNoTeamLimit()
{
	if( noTeamLimitChk.bChecked )
	{
		EngFuncs::CvarSetValue( "mp_limitteams", 0.0f );
		EngFuncs::CvarSetValue( "mp_autoteambalance", 0.0f );
		autoBalanceChk.bChecked = false;
	}
	else
	{
		EngFuncs::CvarSetValue( "mp_limitteams", 2.0f );
	}
}

void CMenuCommandPanel::ToggleInfAmmo()
{
	if( infAmmoChk.bChecked )
		EngFuncs::CvarSetValue( "sv_cheats", 1.0f );
	EngFuncs::CvarSetValue( "sv_infinite_ammo", infAmmoChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleBotDM()
{
	EngFuncs::CvarSetValue( "bot_deathmatch", botDmChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleLowPcMode()
{
	if( lowPcModeChk.bChecked )
	{
		ExecCmd( "gl_vsync 0; gl_finish 0; gl_check_errors 0; gl_vbo 1; gl_msaa 0; gl_fog 0; gl_anisotropy 0; r_dynamic 0; r_decals 0; r_lighting_extended 0; r_sprite_lighting 0; cl_tracers 0; room_off 1; m_rawinput 1; m_filter 0; m_customaccel 0; fps_max 300\n" );
	}
	else
	{
		ExecCmd( "gl_vsync 0; gl_finish 0; gl_check_errors 0; gl_vbo 1; gl_anisotropy 4; r_decals 128; r_lighting_extended 1; cl_tracers 1; fps_max 300\n" );
	}
}

void CMenuCommandPanel::OnBotDiffChanged()
{
	EngFuncs::CvarSetValue( "bot_difficulty", botDiffSpin.GetCurrentValue() );
}

void CMenuCommandPanel::_Init()
{
	banner.szName = "QUICK COMMAND MENU  [H / INS]";
	banner.SetRect( 56, 28, 860, 56 );
	AddItem( banner );

	const int c1 = 56;
	const int c2 = 368;
	const int c3 = 680;
	const int w  = 286;
	const int bh = 38;
	const int step = 46;

	// --- COLUMN 1: BOT CONTROLS ---
	int y1 = 112;

	addBotTBtn.SetNameAndStatus( "+1 Bot (Terrorist)", "Add 1 bot to Terrorist team (bot_add_t)." );
	addBotTBtn.SetRect( c1, y1, w, bh ); y1 += step;
	addBotTBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( addBotTBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_add_t\n" ); } );

	addBotCTBtn.SetNameAndStatus( "+1 Bot (Counter-T)", "Add 1 bot to Counter-Terrorist team (bot_add_ct)." );
	addBotCTBtn.SetRect( c1, y1, w, bh ); y1 += step;
	addBotCTBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( addBotCTBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_add_ct\n" ); } );

	addBots4Btn.SetNameAndStatus( "+4 Bots (Mixed)", "Add 4 bots to the match (bot_add x4)." );
	addBots4Btn.SetRect( c1, y1, w, bh ); y1 += step;
	addBots4Btn.onReleased.pExtra = this;
	SET_EVENT_MULTI( addBots4Btn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_add; bot_add; bot_add; bot_add\n" ); } );

	match5v5Btn.SetNameAndStatus( "5v5 Match (9 Bots)", "Kick current bots and set bot_quota 9 for a 5v5 match." );
	match5v5Btn.SetRect( c1, y1, w, bh ); y1 += step;
	match5v5Btn.onReleased.pExtra = this;
	SET_EVENT_MULTI( match5v5Btn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_kick; bot_quota 9\n" ); } );

	kickBotsBtn.SetNameAndStatus( "Kick All Bots", "Remove all bots from the server (bot_kick)." );
	kickBotsBtn.SetRect( c1, y1, w, bh ); y1 += step;
	kickBotsBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( kickBotsBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_kick\n" ); } );

	killBotsBtn.SetNameAndStatus( "Kill All Bots", "Slay all active bots immediately (bot_kill)." );
	killBotsBtn.SetRect( c1, y1, w, bh ); y1 += step + 8;
	killBotsBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( killBotsBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_kill\n" ); } );

	botStopChk.SetNameAndStatus( "Freeze / Stop Bots", "Pause all bot movement & shooting for aim practice (bot_stop)." );
	botStopChk.SetRect( c1, y1, 24, 24 ); y1 += 38;
	botStopChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleBotStop );

	botKnivesChk.SetNameAndStatus( "Knives Only Bots", "Restrict bots to knives only (bot_knives_only)." );
	botKnivesChk.SetRect( c1, y1, 24, 24 ); y1 += 62;
	botKnivesChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleBotKnives );

	static CStringArrayModel diffModel( g_szBotDiffs, 4 );
	botDiffSpin.SetNameAndStatus( "Bot Difficulty", "Set difficulty for newly added bots (bot_difficulty)." );
	botDiffSpin.Setup( &diffModel );
	botDiffSpin.LinkCvar( "bot_difficulty", CMenuEditable::CVAR_VALUE );
	botDiffSpin.onChanged = VoidCb( &CMenuCommandPanel::OnBotDiffChanged );
	botDiffSpin.SetRect( c1, y1, w, 32 );

	// --- COLUMN 2: MATCH & TEAM RULES ---
	int y2 = 112;

	restartBtn.SetNameAndStatus( "Restart Round (1s)", "Restart the current match in 1 second (sv_restart 1)." );
	restartBtn.SetRect( c2, y2, w, bh ); y2 += step;
	restartBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( restartBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_restart 1\n", true ); } );

	moneyBtn.SetNameAndStatus( "Give $16,000 Cash", "Grant maximum cash immediately (sv_cheats 1; impulse 101)." );
	moneyBtn.SetRect( c2, y2, w, bh ); y2 += step;
	moneyBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( moneyBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; impulse 101\n", true ); } );

	warmupBtn.SetNameAndStatus( "Aim Practice Warmup", "9m round, 0s freeze, $16000, infinite ammo, no team limit." );
	warmupBtn.SetRect( c2, y2, w, bh ); y2 += step;
	warmupBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( warmupBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; mp_autoteambalance 0; mp_limitteams 0; mp_roundtime 9; mp_freezetime 0; mp_startmoney 16000; mp_buytime 99; sv_infinite_ammo 1; impulse 101; sv_restart 1\n", true );
	} );

	normalBtn.SetNameAndStatus( "Standard Match Rules", "Restore 1.75m round, $800 start money, normal ammo & cheats off." );
	normalBtn.SetRect( c2, y2, w, bh ); y2 += step;
	normalBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( normalBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_autoteambalance 1; mp_limitteams 2; mp_roundtime 1.75; mp_freezetime 3; mp_startmoney 800; sv_infinite_ammo 0; sv_cheats 0; sv_restart 1\n", true );
	} );

	muteRadioBtn.SetNameAndStatus( "Mute Bot Radio", "Silence bot radio chatter (bot_chatter off)." );
	muteRadioBtn.SetRect( c2, y2, w, bh ); y2 += step + 12;
	muteRadioBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( muteRadioBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_chatter off\n" ); } );

	autoBalanceChk.SetNameAndStatus( "Auto Team Balance", "Automatically equalize teams at round end (mp_autoteambalance)." );
	autoBalanceChk.SetRect( c2, y2, 24, 24 ); y2 += 38;
	autoBalanceChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleAutoBalance );

	noTeamLimitChk.SetNameAndStatus( "Unlock Teams (1v10)", "Disable team size limit & auto-balance (mp_limitteams 0)." );
	noTeamLimitChk.SetRect( c2, y2, 24, 24 ); y2 += 38;
	noTeamLimitChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleNoTeamLimit );

	infAmmoChk.SetNameAndStatus( "Infinite Ammo", "Never run out of bullets (sv_infinite_ammo 1)." );
	infAmmoChk.SetRect( c2, y2, 24, 24 ); y2 += 38;
	infAmmoChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleInfAmmo );

	botDmChk.SetNameAndStatus( "Bot Deathmatch Mode", "Make bots play aggressively like FFA deathmatch (bot_deathmatch)." );
	botDmChk.SetRect( c2, y2, 24, 24 ); y2 += 38;
	botDmChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleBotDM );

	lowPcModeChk.SetNameAndStatus( "Low-PC Ultra FPS Mode", "Toggle extreme FPS boost for old PCs (decals/tracers/aniso off, VBO on)." );
	lowPcModeChk.SetRect( c2, y2, 24, 24 );
	lowPcModeChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleLowPcMode );

	// --- COLUMN 3: QUICK MAPS & SHORTCUTS ---
	int y3 = 112;

	mapDust2Btn.SetNameAndStatus( "Map: de_dust2", "Switch map immediately to de_dust2." );
	mapDust2Btn.SetRect( c3, y3, w, bh ); y3 += step;
	mapDust2Btn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapDust2Btn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_dust2\n", true ); } );

	mapInfernoBtn.SetNameAndStatus( "Map: de_inferno", "Switch map immediately to de_inferno." );
	mapInfernoBtn.SetRect( c3, y3, w, bh ); y3 += step;
	mapInfernoBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapInfernoBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_inferno\n", true ); } );

	mapNukeBtn.SetNameAndStatus( "Map: de_nuke", "Switch map immediately to de_nuke." );
	mapNukeBtn.SetRect( c3, y3, w, bh ); y3 += step;
	mapNukeBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapNukeBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_nuke\n", true ); } );

	mapTrainBtn.SetNameAndStatus( "Map: de_train", "Switch map immediately to de_train." );
	mapTrainBtn.SetRect( c3, y3, w, bh ); y3 += step;
	mapTrainBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapTrainBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_train\n", true ); } );

	mapAztecBtn.SetNameAndStatus( "Map: de_aztec", "Switch map immediately to de_aztec." );
	mapAztecBtn.SetRect( c3, y3, w, bh ); y3 += step;
	mapAztecBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapAztecBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_aztec\n", true ); } );

	mapItalyBtn.SetNameAndStatus( "Map: cs_italy", "Switch map immediately to cs_italy." );
	mapItalyBtn.SetRect( c3, y3, w, bh ); y3 += step + 14;
	mapItalyBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapItalyBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel cs_italy\n", true ); } );

	skinsBtn.SetNameAndStatus( "Open Skin Changer", "Jump directly to weapon skins, knives, gloves & skyboxes." );
	skinsBtn.SetRect( c3, y3, w, bh ); y3 += step;
	skinsBtn.onReleased = UI_SkinChanger_Menu;

	xhairBtn.SetNameAndStatus( "Open Crosshair Studio", "Customize crosshair presets and live preview." );
	xhairBtn.SetRect( c3, y3, w, bh ); y3 += step + 14;
	xhairBtn.onReleased = UI_Crosshair_Menu;

	closeBtn.SetNameAndStatus( "Close Menu  [H / INS / ESC]", "Return to the game." );
	closeBtn.SetRect( c3, y3, w, 42 );
	closeBtn.onReleased = VoidCb( &CMenuCommandPanel::ClosePanel );

	AddItem( addBotTBtn ); AddItem( addBotCTBtn ); AddItem( addBots4Btn );
	AddItem( match5v5Btn ); AddItem( kickBotsBtn ); AddItem( killBotsBtn );
	AddItem( botStopChk ); AddItem( botKnivesChk ); AddItem( botDiffSpin );

	AddItem( restartBtn ); AddItem( moneyBtn ); AddItem( warmupBtn );
	AddItem( normalBtn ); AddItem( muteRadioBtn );
	AddItem( autoBalanceChk ); AddItem( noTeamLimitChk ); AddItem( infAmmoChk ); AddItem( botDmChk ); AddItem( lowPcModeChk );

	AddItem( mapDust2Btn ); AddItem( mapInfernoBtn ); AddItem( mapNukeBtn );
	AddItem( mapTrainBtn ); AddItem( mapAztecBtn ); AddItem( mapItalyBtn );
	AddItem( skinsBtn ); AddItem( xhairBtn ); AddItem( closeBtn );
}

void CMenuCommandPanel::_VidInit()
{
	m_iOpenedTime = uiStatic.realTime;
	botStopChk.bChecked     = ( EngFuncs::GetCvarFloat( "bot_stop" ) != 0.0f );
	botKnivesChk.bChecked   = ( EngFuncs::GetCvarFloat( "bot_knives_only" ) != 0.0f );
	botDiffSpin.UpdateEditable();

	autoBalanceChk.bChecked = ( EngFuncs::GetCvarFloat( "mp_autoteambalance" ) != 0.0f );
	noTeamLimitChk.bChecked = ( EngFuncs::GetCvarFloat( "mp_limitteams" ) == 0.0f );
	infAmmoChk.bChecked     = ( EngFuncs::GetCvarFloat( "sv_infinite_ammo" ) != 0.0f );
	botDmChk.bChecked       = ( EngFuncs::GetCvarFloat( "bot_deathmatch" ) != 0.0f );
	lowPcModeChk.bChecked   = ( EngFuncs::GetCvarFloat( "r_decals" ) <= 0.0f && EngFuncs::GetCvarFloat( "gl_anisotropy" ) <= 0.0f );
}

ADD_MENU( menu_cmdpanel, CMenuCommandPanel, UI_CommandPanel_Menu );
