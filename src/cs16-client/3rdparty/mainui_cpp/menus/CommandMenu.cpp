/*
Quick In-Game Command, Bot, Practice & Fun Menu (by rushVORTEX)
Opened / toggled directly in-game via H or INS key
Tab 0: BOTS & MATCH     (Bot controls, match rules, Low-PC FPS mode, Perf Overlay, quick maps)
Tab 1: PRACTICE & FUN   (Auto-Bhop/Surf, Low Gravity, Noclip, God Mode, FFA DM, Infinite Ammo/Nades)
*/

#include "Framework.h"
#include "PicButton.h"
#include "CheckBox.h"
#include "SpinControl.h"
#include "StringArrayModel.h"

#include <stdio.h>
#include <time.h>

static const char *g_szBotDiffs[] = {
	"Easy (0)",
	"Normal (1)",
	"Hard (2)",
	"Expert (3)"
};

static const char *g_szMvpKits[] = {
	"Off",
	"Cyber Synth",
	"Tactical Bass"
};

class CMenuCommandPanel : public CMenuFramework
{
public:
	CMenuCommandPanel() : CMenuFramework( "CMenuCommandPanel" ), m_iOpenedTime( 0 ), curTab( 0 ) { }

	bool KeyDown( int key ) override;

private:
	int m_iOpenedTime;
	int curTab;

	void _Init() override;
	void _VidInit() override;
	void ApplyLanguage();
	void ToggleLanguage();
	void SwitchTab( int tab );
	void ClosePanel();
	void ExecCmd( const char *cmd, bool closeMenu = false );

	// Tab 0 callbacks
	void ToggleBotStop();
	void ToggleBotKnives();
	void ToggleAutoBalance();
	void ToggleNoTeamLimit();
	void ToggleLowPcMode();
	void TogglePerfOverlay();
	void ToggleKdOverlay();
	void OnBotDiffChanged();

	// Tab 1 callbacks
	void ToggleBhopSurf();
	void ToggleLowGravity();
	void ToggleFfaDm();
	void ToggleInfAmmo();
	void ToggleInfNades();
	void ToggleInstantRespawn();
	void ToggleChaosMode();
	void RollNextChaosRule();
	void ToggleClutchMode();
	void OnMvpKitChanged();
	void StartDemoRecord();
	void StopDemoRecord();

	// Tab 2 (LAN / 1v1 DUEL) callbacks
	void ToggleAllTalk();
	void ToggleFriendlyFire();
	void ToggleLanAnnounce();

	// Tab strip
	CMenuPicButton   tabBtns[3];
	CMenuPicButton   langBtn;

	// --- TAB 0: BOTS & MATCH ---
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

	// Column 2: Match & Optimization
	CMenuPicButton   restartBtn;
	CMenuPicButton   moneyBtn;
	CMenuPicButton   warmupBtn;
	CMenuPicButton   normalBtn;
	CMenuPicButton   muteRadioBtn;
	CMenuCheckBox    autoBalanceChk;
	CMenuCheckBox    noTeamLimitChk;
	CMenuCheckBox    lowPcModeChk;
	CMenuCheckBox    perfOverlayChk;
	CMenuCheckBox    kdOverlayChk;

	// Column 3: Quick Maps
	CMenuPicButton   mapDust2Btn;
	CMenuPicButton   mapInfernoBtn;
	CMenuPicButton   mapNukeBtn;
	CMenuPicButton   mapTrainBtn;
	CMenuPicButton   mapAztecBtn;
	CMenuPicButton   mapItalyBtn;

	// --- TAB 1: PRACTICE, BHOP & FUN ---
	CMenuCheckBox    bhopSurfChk;
	CMenuCheckBox    lowGravChk;
	CMenuPicButton   noclipBtn;
	CMenuPicButton   godBtn;
	CMenuPicButton   giveWeaponsBtn;

	CMenuCheckBox    ffaDmChk;
	CMenuCheckBox    infAmmoChk;
	CMenuCheckBox    infNadesChk;
	CMenuCheckBox    instantRespawnChk;
	CMenuPicButton   resetFunBtn;
	CMenuCheckBox    chaosModeChk;
	CMenuPicButton   chaosNextBtn;

	// Tab 1 Column 3: Clutch, MVP & Demo Recording
	CMenuCheckBox    clutchModeChk;
	CMenuSpinControl mvpKitSpin;
	CMenuPicButton   recDemoBtn;
	CMenuPicButton   stopDemoBtn;

	// --- TAB 2: LAN / 1v1 DUEL ---
	CMenuPicButton   duelAwpBtn;
	CMenuPicButton   duelDeagleBtn;
	CMenuPicButton   duelKnifeBhopBtn;
	CMenuPicButton   duelChaosBtn;
	CMenuPicButton   duelRifleBtn;
	CMenuPicButton   knifeRoundBtn;
	CMenuPicButton   liveMatchBtn;
	CMenuPicButton   hideSeekBtn;
	CMenuPicButton   coop2v8Btn;
	CMenuCheckBox    allTalkChk;
	CMenuCheckBox    friendlyFireChk;
	CMenuCheckBox    lanAnnounceChk;

	// Shared shortcuts (Column 3 bottom)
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

void CMenuCommandPanel::SwitchTab( int tab )
{
	curTab = tab;
	bool t0 = ( tab == 0 );
	bool t1 = ( tab == 1 );
	bool t2 = ( tab == 2 );

	tabBtns[0].bSelected = t0;
	tabBtns[1].bSelected = t1;
	tabBtns[2].bSelected = t2;

	addBotTBtn.SetVisibility( t0 );
	addBotCTBtn.SetVisibility( t0 );
	addBots4Btn.SetVisibility( t0 );
	match5v5Btn.SetVisibility( t0 );
	kickBotsBtn.SetVisibility( t0 );
	killBotsBtn.SetVisibility( t0 );
	botStopChk.SetVisibility( t0 );
	botKnivesChk.SetVisibility( t0 );
	botDiffSpin.SetVisibility( t0 );

	restartBtn.SetVisibility( t0 );
	moneyBtn.SetVisibility( t0 );
	warmupBtn.SetVisibility( t0 );
	normalBtn.SetVisibility( t0 );
	muteRadioBtn.SetVisibility( t0 );
	autoBalanceChk.SetVisibility( t0 );
	noTeamLimitChk.SetVisibility( t0 );
	lowPcModeChk.SetVisibility( t0 );
	perfOverlayChk.SetVisibility( t0 );
	kdOverlayChk.SetVisibility( t0 );

	mapDust2Btn.SetVisibility( t0 );
	mapInfernoBtn.SetVisibility( t0 );
	mapNukeBtn.SetVisibility( t0 );
	mapTrainBtn.SetVisibility( t0 );
	mapAztecBtn.SetVisibility( t0 );
	mapItalyBtn.SetVisibility( t0 );

	bhopSurfChk.SetVisibility( t1 );
	lowGravChk.SetVisibility( t1 );
	noclipBtn.SetVisibility( t1 );
	godBtn.SetVisibility( t1 );
	giveWeaponsBtn.SetVisibility( t1 );
	ffaDmChk.SetVisibility( t1 );
	infAmmoChk.SetVisibility( t1 );
	infNadesChk.SetVisibility( t1 );
	instantRespawnChk.SetVisibility( t1 );
	resetFunBtn.SetVisibility( t1 );
	chaosModeChk.SetVisibility( t1 );
	chaosNextBtn.SetVisibility( t1 );
	clutchModeChk.SetVisibility( t1 );
	mvpKitSpin.SetVisibility( t1 );
	recDemoBtn.SetVisibility( t1 );
	stopDemoBtn.SetVisibility( t1 );

	duelAwpBtn.SetVisibility( t2 );
	duelDeagleBtn.SetVisibility( t2 );
	duelKnifeBhopBtn.SetVisibility( t2 );
	duelChaosBtn.SetVisibility( t2 );
	duelRifleBtn.SetVisibility( t2 );
	knifeRoundBtn.SetVisibility( t2 );
	liveMatchBtn.SetVisibility( t2 );
	hideSeekBtn.SetVisibility( t2 );
	coop2v8Btn.SetVisibility( t2 );
	allTalkChk.SetVisibility( t2 );
	friendlyFireChk.SetVisibility( t2 );
	lanAnnounceChk.SetVisibility( t2 );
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

void CMenuCommandPanel::ToggleLowPcMode()
{
	if( lowPcModeChk.bChecked )
		ExecCmd( "gl_vsync 0; gl_finish 0; gl_check_errors 0; gl_vbo 1; gl_msaa 0; gl_fog 0; gl_anisotropy 0; r_dynamic 0; r_decals 0; r_lighting_extended 1; r_sprite_lighting 0; cl_tracers 0; room_off 1; m_rawinput 1; m_filter 0; m_customaccel 0; fps_max 300\n" );
	else
		ExecCmd( "gl_vsync 0; gl_finish 0; gl_check_errors 0; gl_vbo 1; gl_anisotropy 4; r_decals 128; r_lighting_extended 1; cl_tracers 1; fps_max 300\n" );
}

void CMenuCommandPanel::TogglePerfOverlay()
{
	EngFuncs::CvarSetValue( "cl_perf_overlay", perfOverlayChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleKdOverlay()
{
	EngFuncs::CvarSetValue( "cl_kd_overlay", kdOverlayChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::OnBotDiffChanged()
{
	EngFuncs::CvarSetValue( "bot_difficulty", botDiffSpin.GetCurrentValue() );
}

void CMenuCommandPanel::ToggleBhopSurf()
{
	if( bhopSurfChk.bChecked )
	{
		EngFuncs::CvarSetValue( "sv_autobunnyhopping", 1.0f );
		EngFuncs::CvarSetValue( "sv_enablebunnyhopping", 1.0f );
		EngFuncs::CvarSetValue( "sv_airaccelerate", 100.0f );
	}
	else
	{
		EngFuncs::CvarSetValue( "sv_autobunnyhopping", 0.0f );
		EngFuncs::CvarSetValue( "sv_enablebunnyhopping", 0.0f );
		EngFuncs::CvarSetValue( "sv_airaccelerate", 10.0f );
	}
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::ToggleLowGravity()
{
	EngFuncs::CvarSetValue( "sv_gravity", lowGravChk.bChecked ? 200.0f : 800.0f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::ToggleFfaDm()
{
	if( ffaDmChk.bChecked )
	{
		EngFuncs::CvarSetValue( "mp_freeforall", 1.0f );
		EngFuncs::CvarSetValue( "mp_forcerespawn", 1.0f );
		EngFuncs::CvarSetValue( "mp_free_armor", 2.0f );
		EngFuncs::CvarSetValue( "bot_deathmatch", 1.0f );
		instantRespawnChk.bChecked = true;
	}
	else
	{
		EngFuncs::CvarSetValue( "mp_freeforall", 0.0f );
		EngFuncs::CvarSetValue( "mp_forcerespawn", 0.0f );
		EngFuncs::CvarSetValue( "mp_free_armor", 0.0f );
		EngFuncs::CvarSetValue( "bot_deathmatch", 0.0f );
		instantRespawnChk.bChecked = false;
	}
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::ToggleInfAmmo()
{
	if( infAmmoChk.bChecked )
	{
		EngFuncs::CvarSetValue( "sv_cheats", 1.0f );
		EngFuncs::CvarSetValue( "mp_infinite_ammo", 2.0f );
		EngFuncs::CvarSetValue( "sv_infinite_ammo", 1.0f );
	}
	else
	{
		EngFuncs::CvarSetValue( "mp_infinite_ammo", 0.0f );
		EngFuncs::CvarSetValue( "sv_infinite_ammo", 0.0f );
	}
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::ToggleInfNades()
{
	EngFuncs::CvarSetValue( "mp_infinite_grenades", infNadesChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleInstantRespawn()
{
	EngFuncs::CvarSetValue( "mp_forcerespawn", instantRespawnChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleChaosMode()
{
	EngFuncs::CvarSetValue( "cl_chaos_mode", chaosModeChk.bChecked ? 1.0f : 0.0f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::RollNextChaosRule()
{
	chaosModeChk.bChecked = true;
	ExecCmd( "chaos_roll\n", true );
}

void CMenuCommandPanel::ToggleClutchMode()
{
	if( clutchModeChk.bChecked )
		ExecCmd( "cl_clutch_mode 1; bot_chatter off; MP3Volume 0; bgmvolume 0; room_off 1; ignorerad\n" );
	else
		ExecCmd( "cl_clutch_mode 0; bot_chatter normal; MP3Volume 0.4; ignorerad\n" );
}

void CMenuCommandPanel::OnMvpKitChanged()
{
	float kit = mvpKitSpin.GetCurrentValue();
	EngFuncs::CvarSetValue( "cl_mvp_sound", kit );
	if( kit == 1.0f )
		PlayLocalSound( "rushvortex/mvp_cyber.wav" );
	else if( kit == 2.0f )
		PlayLocalSound( "rushvortex/mvp_tactical.wav" );
}

void CMenuCommandPanel::StartDemoRecord()
{
	time_t now = time( NULL );
	struct tm *tmInfo = localtime( &now );
	char cmd[128];
	if( tmInfo )
	{
		snprintf( cmd, sizeof( cmd ), "record rv_%04d%02d%02d_%02d%02d%02d\n",
			tmInfo->tm_year + 1900, tmInfo->tm_mon + 1, tmInfo->tm_mday,
			tmInfo->tm_hour, tmInfo->tm_min, tmInfo->tm_sec );
	}
	else
	{
		snprintf( cmd, sizeof( cmd ), "record rv_match\n" );
	}
	ExecCmd( cmd, true );
}

void CMenuCommandPanel::StopDemoRecord()
{
	ExecCmd( "stop\n", true );
}

void CMenuCommandPanel::ToggleAllTalk()
{
	EngFuncs::CvarSetValue( "sv_alltalk", allTalkChk.bChecked ? 1.0f : 0.0f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::ToggleFriendlyFire()
{
	EngFuncs::CvarSetValue( "mp_friendlyfire", friendlyFireChk.bChecked ? 1.0f : 0.0f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::ToggleLanAnnounce()
{
	EngFuncs::CvarSetValue( "cl_lan_announce", lanAnnounceChk.bChecked ? 1.0f : 0.0f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::_Init()
{
	banner.szName = "QUICK COMMAND MENU  [H / INS]";
	banner.SetRect( 56, 22, 860, 52 );
	AddItem( banner );

	// 3-Tab Strip + Language Toggle
	tabBtns[0].SetNameAndStatus( "BOTS & MATCH", "Bot controls, match rules, Low-PC FPS mode, Perf Overlay & quick maps." );
	tabBtns[0].SetRect( 56, 84, 221, 36 );
	tabBtns[0].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[0].onReleased, { ((CMenuCommandPanel*)pExtra)->SwitchTab( 0 ); } );
	AddItem( tabBtns[0] );

	tabBtns[1].SetNameAndStatus( "PRACTICE / FUN", "Auto-Bhop, Chaos Round Mode, Noclip, God Mode & FFA DM." );
	tabBtns[1].SetRect( 286, 84, 221, 36 );
	tabBtns[1].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[1].onReleased, { ((CMenuCommandPanel*)pExtra)->SwitchTab( 1 ); } );
	AddItem( tabBtns[1] );

	tabBtns[2].SetNameAndStatus( "LAN / 1v1 DUEL", "Bot-free 1v1 friend duels, Knife Round, LIVE MR15 & LAN voice/FF." );
	tabBtns[2].SetRect( 516, 84, 221, 36 );
	tabBtns[2].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[2].onReleased, { ((CMenuCommandPanel*)pExtra)->SwitchTab( 2 ); } );
	AddItem( tabBtns[2] );

	langBtn.SetNameAndStatus( "Language: English [EN]", "Switch game language between English and Turkish." );
	langBtn.SetRect( 746, 84, 220, 36 );
	langBtn.onReleased = VoidCb( &CMenuCommandPanel::ToggleLanguage );
	AddItem( langBtn );

	const int c1 = 56;
	const int c2 = 368;
	const int c3 = 680;
	const int w  = 286;
	const int bh = 36;
	const int step = 44;

	// ================= TAB 0: BOTS & MATCH =================
	int y1 = 138;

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
	botStopChk.SetRect( c1, y1, 24, 24 ); y1 += 36;
	botStopChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleBotStop );

	botKnivesChk.SetNameAndStatus( "Knives Only Bots", "Restrict bots to knives only (bot_knives_only)." );
	botKnivesChk.SetRect( c1, y1, 24, 24 ); y1 += 60;
	botKnivesChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleBotKnives );

	static CStringArrayModel diffModel( g_szBotDiffs, 4 );
	botDiffSpin.SetNameAndStatus( "Bot Difficulty", "Set difficulty for newly added bots (bot_difficulty)." );
	botDiffSpin.Setup( &diffModel );
	botDiffSpin.LinkCvar( "bot_difficulty", CMenuEditable::CVAR_VALUE );
	botDiffSpin.onChanged = VoidCb( &CMenuCommandPanel::OnBotDiffChanged );
	botDiffSpin.SetRect( c1, y1, w, 32 );

	// Column 2: Match & Optimization
	int y2 = 138;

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
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; mp_autoteambalance 0; mp_limitteams 0; mp_roundtime 9; mp_freezetime 0; mp_startmoney 16000; mp_buytime 99; mp_infinite_ammo 2; sv_infinite_ammo 1; impulse 101; sv_restart 1\n", true );
	} );

	normalBtn.SetNameAndStatus( "Standard Match Rules", "Restore 1.75m round, $800 start money, normal ammo & cheats off." );
	normalBtn.SetRect( c2, y2, w, bh ); y2 += step;
	normalBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( normalBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_autoteambalance 1; mp_limitteams 2; mp_roundtime 1.75; mp_freezetime 3; mp_startmoney 800; mp_infinite_ammo 0; sv_infinite_ammo 0; sv_cheats 0; sv_restart 1\n", true );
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

	lowPcModeChk.SetNameAndStatus( "Low-PC Ultra FPS Mode", "Toggle extreme FPS boost for old PCs (decals/tracers/aniso off, VBO on)." );
	lowPcModeChk.SetRect( c2, y2, 24, 24 ); y2 += 38;
	lowPcModeChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleLowPcMode );

	perfOverlayChk.SetNameAndStatus( "Live Perf Overlay (FPS/ms)", "Toggle live FPS, Frame Time (ms) & Ping HUD overlay (cl_perf_overlay)." );
	perfOverlayChk.SetRect( c2, y2, 24, 24 ); y2 += 38;
	perfOverlayChk.onChanged = VoidCb( &CMenuCommandPanel::TogglePerfOverlay );

	kdOverlayChk.SetNameAndStatus( "Live K/D & HS% Counter", "Toggle live Kill/Death ratio & Headshot % HUD overlay (cl_kd_overlay)." );
	kdOverlayChk.SetRect( c2, y2, 24, 24 );
	kdOverlayChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleKdOverlay );

	// Column 3: Quick Maps
	int y3 = 138;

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
	mapItalyBtn.SetRect( c3, y3, w, bh );

	// ================= TAB 1: PRACTICE / BHOP / FUN =================
	int fy1 = 152;
	bhopSurfChk.SetNameAndStatus( "Auto-Bhop & Surf (AA 100)", "Hold Space to auto-bhop + unlock speed cap & sv_airaccelerate 100." );
	bhopSurfChk.SetRect( c1, fy1, 24, 24 ); fy1 += 44;
	bhopSurfChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleBhopSurf );

	lowGravChk.SetNameAndStatus( "Low Gravity Mode (200)", "Switch between Moon Gravity (200) and Normal Gravity (800)." );
	lowGravChk.SetRect( c1, fy1, 24, 24 ); fy1 += 56;
	lowGravChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleLowGravity );

	noclipBtn.SetNameAndStatus( "Toggle Noclip (Fly)", "Fly freely through walls (requires sv_cheats 1)." );
	noclipBtn.SetRect( c1, fy1, w, 40 ); fy1 += 50;
	noclipBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( noclipBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; noclip\n", true ); } );

	godBtn.SetNameAndStatus( "Toggle God Mode", "Become invincible to damage (requires sv_cheats 1)." );
	godBtn.SetRect( c1, fy1, w, 40 ); fy1 += 50;
	godBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( godBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; god\n", true ); } );

	giveWeaponsBtn.SetNameAndStatus( "Give AK47 + AWP + Deagle", "Spawn top rifles, pistol & grenades immediately." );
	giveWeaponsBtn.SetRect( c1, fy1, w, 40 );
	giveWeaponsBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( giveWeaponsBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; give weapon_ak47; give weapon_awp; give weapon_deagle; give weapon_hegrenade; give weapon_flashbang\n", true );
	} );

	int fy2 = 152;
	ffaDmChk.SetNameAndStatus( "FFA Deathmatch Mode", "Everyone vs Everyone + instant respawn + free armor." );
	ffaDmChk.SetRect( c2, fy2, 24, 24 ); fy2 += 44;
	ffaDmChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleFfaDm );

	infAmmoChk.SetNameAndStatus( "Infinite Ammo", "Unlimited reserve & clip ammo (mp_infinite_ammo 2)." );
	infAmmoChk.SetRect( c2, fy2, 24, 24 ); fy2 += 44;
	infAmmoChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleInfAmmo );

	infNadesChk.SetNameAndStatus( "Infinite Grenades", "Unlimited HE, Flash & Smoke grenades (mp_infinite_grenades 1)." );
	infNadesChk.SetRect( c2, fy2, 24, 24 ); fy2 += 44;
	infNadesChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleInfNades );

	instantRespawnChk.SetNameAndStatus( "Instant Respawn", "Respawn immediately after dying (mp_forcerespawn 1)." );
	instantRespawnChk.SetRect( c2, fy2, 24, 24 ); fy2 += 56;
	instantRespawnChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleInstantRespawn );

	resetFunBtn.SetNameAndStatus( "Reset All Fun Modes", "Restore normal gravity, bhop off, Chaos off, FFA off, cheats off." );
	resetFunBtn.SetRect( c2, fy2, w, 42 ); fy2 += 62;
	resetFunBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( resetFunBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "chaos_off; sv_gravity 800; sv_friction 4; sv_accelerate 5; sv_maxspeed 320; sv_autobunnyhopping 0; sv_enablebunnyhopping 0; sv_airaccelerate 10; bot_all_weapons; mp_free_armor 0; mp_freeforall 0; mp_forcerespawn 0; mp_infinite_ammo 0; mp_infinite_grenades 0; sv_infinite_ammo 0; bot_deathmatch 0; sv_cheats 0\n" );
		((CMenuCommandPanel*)pExtra)->_VidInit();
	} );

	chaosModeChk.SetNameAndStatus( "Kaos Raundu Modu (Rastgele)", "Her raund rastgele cilgin kural gelir (Buz, 2x Hiz, Matrix, Ninja...)." );
	chaosModeChk.SetRect( c2, fy2, 24, 24 ); fy2 += 42;
	chaosModeChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleChaosMode );

	chaosNextBtn.SetNameAndStatus( "Yeni Kaos Kurali Cevir", "Sonraki raundu beklemeden hemen yeni Kaos kurali uygula!" );
	chaosNextBtn.SetRect( c2, fy2, w, 40 );
	chaosNextBtn.onReleased = VoidCb( &CMenuCommandPanel::RollNextChaosRule );

	// Tab 1 Column 3: Clutch Mode, MVP Sound & 0-Lag Demo Recording
	int fy3 = 152;
	clutchModeChk.SetNameAndStatus( "Clutch Focus Mode", "Mute radio, bot chatter & music so you only hear footsteps." );
	clutchModeChk.SetRect( c3, fy3, 24, 24 ); fy3 += 62;
	clutchModeChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleClutchMode );

	static CStringArrayModel mvpModel( g_szMvpKits, 3 );
	mvpKitSpin.SetNameAndStatus( "MVP Round-Win Sound", "Choose sound kit played when your team wins a round." );
	mvpKitSpin.Setup( &mvpModel );
	mvpKitSpin.LinkCvar( "cl_mvp_sound", CMenuEditable::CVAR_VALUE );
	mvpKitSpin.onChanged = VoidCb( &CMenuCommandPanel::OnMvpKitChanged );
	mvpKitSpin.SetRect( c3, fy3, w, 32 ); fy3 += 52;

	recDemoBtn.SetNameAndStatus( "Start Demo Recording", "Record match to cstrike/rv_*.dem with 0 FPS loss." );
	recDemoBtn.SetRect( c3, fy3, w, 38 ); fy3 += 46;
	recDemoBtn.onReleased = VoidCb( &CMenuCommandPanel::StartDemoRecord );

	stopDemoBtn.SetNameAndStatus( "Stop Demo Recording", "Finish & save the active demo recording (stop)." );
	stopDemoBtn.SetRect( c3, fy3, w, 38 );
	stopDemoBtn.onReleased = VoidCb( &CMenuCommandPanel::StopDemoRecord );

	// ================= TAB 2: LAN / 1v1 DUEL =================
	int ly1 = 152;
	duelAwpBtn.SetNameAndStatus( "1v1 AWP Duel (No Bots)", "Kick bots, pure AWP + Knife only for both players!" );
	duelAwpBtn.SetRect( c1, ly1, w, 40 ); ly1 += 50;
	duelAwpBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( duelAwpBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; bot_quota 0; bot_kick; mp_freezetime 1; mp_buytime 0\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"awp\"; mp_t_default_weapons_primary \"awp\"; mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_restart 1; say \"[VORTEX] 1v1 AWP DUEL!\"\n", true );
	} );

	duelDeagleBtn.SetNameAndStatus( "1v1 Deagle Duel (No Bots)", "Kick bots, pure Deagle + Knife only for both players!" );
	duelDeagleBtn.SetRect( c1, ly1, w, 40 ); ly1 += 50;
	duelDeagleBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( duelDeagleBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; bot_quota 0; bot_kick; mp_freezetime 1; mp_buytime 0\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"deagle\"; mp_t_default_weapons_secondary \"deagle\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_restart 1; say \"[VORTEX] 1v1 DEAGLE DUEL!\"\n", true );
	} );

	duelKnifeBhopBtn.SetNameAndStatus( "1v1 Knife + Bhop (No Bots)", "Kick bots, Knives Only + Auto-Bhop + AirAccel 100!" );
	duelKnifeBhopBtn.SetRect( c1, ly1, w, 40 ); ly1 += 50;
	duelKnifeBhopBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( duelKnifeBhopBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; bot_quota 0; bot_kick; mp_freezetime 0; mp_buytime 0\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_autobunnyhopping 1; sv_enablebunnyhopping 1; sv_airaccelerate 100\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_restart 1; say \"[VORTEX] 1v1 KNIFE + BHOP!\"\n", true );
	} );

	duelChaosBtn.SetNameAndStatus( "1v1 Chaos Duel (No Bots)", "Kick bots & enable Chaos Round Mode for 1v1!" );
	duelChaosBtn.SetRect( c1, ly1, w, 40 ); ly1 += 50;
	duelChaosBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( duelChaosBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_quota 0; bot_kick; mp_freezetime 2; cl_chaos_mode 1; sv_restart 1\n", true );
	} );

	duelRifleBtn.SetNameAndStatus( "1v1 Rifle ($16,000, No Bots)", "Kick bots, $16,000 start money & normal buying for 1v1!" );
	duelRifleBtn.SetRect( c1, ly1, w, 40 );
	duelRifleBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( duelRifleBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; bot_quota 0; bot_kick; mp_freezetime 1; mp_buytime 1.5; mp_startmoney 16000\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"usp\"; mp_t_default_weapons_secondary \"glock18\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_restart 1; say \"[VORTEX] 1v1 RIFLE DUEL ($16,000)!\"\n", true );
	} );

	int ly2 = 152;
	knifeRoundBtn.SetNameAndStatus( "Knife Round (Pick Sides)", "Start an esports Knife Round — winner picks CT or T!" );
	knifeRoundBtn.SetRect( c2, ly2, w, 42 ); ly2 += 54;
	knifeRoundBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( knifeRoundBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; mp_freezetime 2; mp_buytime 0\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_restart 1; say \"[VORTEX] KNIFE ROUND! Winner picks side!\"\n", true );
	} );

	liveMatchBtn.SetNameAndStatus( "LIVE! Start Match (MR15)", "Reset scores, $16,000 start money, no auto-balance!" );
	liveMatchBtn.SetRect( c2, ly2, w, 42 ); ly2 += 66;
	liveMatchBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( liveMatchBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; sv_gravity 800; sv_friction 4; sv_stopspeed 75; sv_accelerate 5; sv_autobunnyhopping 0\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_autoteambalance 0; mp_limitteams 0; mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"usp\"; mp_t_default_weapons_secondary \"glock18\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_buytime 0.5; mp_startmoney 16000; mp_freezetime 3; mp_roundtime 1.75; mp_maxrounds 30; sv_restart 1; say \"[VORTEX] MATCH IS LIVE! ($16,000) GL & HF!\"\n", true );
	} );

	allTalkChk.SetNameAndStatus( "All-Talk Voice (sv_alltalk)", "Hear both teams on voice chat even while dead!" );
	allTalkChk.SetRect( c2, ly2, 24, 24 ); ly2 += 44;
	allTalkChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleAllTalk );

	friendlyFireChk.SetNameAndStatus( "Friendly Fire (mp_friendlyfire)", "Enable or disable teammate damage." );
	friendlyFireChk.SetRect( c2, ly2, 24, 24 ); ly2 += 44;
	friendlyFireChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleFriendlyFire );

	lanAnnounceChk.SetNameAndStatus( "LAN Chat Broadcasts (ACE/Revenge)", "Announce Knife kills, ACE, Nemesis & Revenge in chat!" );
	lanAnnounceChk.SetRect( c2, ly2, 24, 24 );
	lanAnnounceChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleLanAnnounce );

	int ly3 = 152;
	hideSeekBtn.SetNameAndStatus( "Hide & Seek LAN Mode", "Knives only, flashlight ON, Bhop & light gravity — T hides, CT seeks!" );
	hideSeekBtn.SetRect( c3, ly3, w, 42 ); ly3 += 54;
	hideSeekBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( hideSeekBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; bot_quota 0; bot_kick; mp_buytime 0; mp_flashlight 1\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_autobunnyhopping 1; sv_enablebunnyhopping 1; sv_airaccelerate 100; sv_gravity 650\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_freezetime 5; mp_roundtime 4; sv_restart 1\n", true );
	} );

	coop2v8Btn.SetNameAndStatus( "CO-OP: 2v8 vs Expert Bots", "Both friends join CT against 8 Expert Terrorist bots ($16,000)!" );
	coop2v8Btn.SetRect( c3, ly3, w, 42 );
	coop2v8Btn.onReleased.pExtra = this;
	SET_EVENT_MULTI( coop2v8Btn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; mp_autoteambalance 0; mp_limitteams 0; mp_freezetime 2; mp_startmoney 16000; mp_buytime 1\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"usp\"; mp_t_default_weapons_secondary \"glock18\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_difficulty 3; bot_all_weapons; bot_join_team t; bot_kick; bot_quota 8; sv_restart 1\n", true );
	} );

	// Shared Column 3 bottom shortcuts
	skinsBtn.SetNameAndStatus( "Open Skin Changer", "Jump directly to weapon skins, knives, gloves & skyboxes." );
	skinsBtn.SetRect( c3, 418, w, 38 );
	skinsBtn.onReleased = UI_SkinChanger_Menu;

	xhairBtn.SetNameAndStatus( "Open Crosshair Studio", "Customize crosshair presets and live preview." );
	xhairBtn.SetRect( c3, 466, w, 38 );
	xhairBtn.onReleased = UI_Crosshair_Menu;

	closeBtn.SetNameAndStatus( "Close Menu  [H / INS / ESC]", "Return to the game." );
	closeBtn.SetRect( c3, 526, w, 44 );
	closeBtn.onReleased = VoidCb( &CMenuCommandPanel::ClosePanel );

	AddItem( addBotTBtn ); AddItem( addBotCTBtn ); AddItem( addBots4Btn );
	AddItem( match5v5Btn ); AddItem( kickBotsBtn ); AddItem( killBotsBtn );
	AddItem( botStopChk ); AddItem( botKnivesChk ); AddItem( botDiffSpin );

	AddItem( restartBtn ); AddItem( moneyBtn ); AddItem( warmupBtn );
	AddItem( normalBtn ); AddItem( muteRadioBtn );
	AddItem( autoBalanceChk ); AddItem( noTeamLimitChk ); AddItem( lowPcModeChk ); AddItem( perfOverlayChk ); AddItem( kdOverlayChk );

	AddItem( mapDust2Btn ); AddItem( mapInfernoBtn ); AddItem( mapNukeBtn );
	AddItem( mapTrainBtn ); AddItem( mapAztecBtn ); AddItem( mapItalyBtn );

	AddItem( bhopSurfChk ); AddItem( lowGravChk ); AddItem( noclipBtn ); AddItem( godBtn ); AddItem( giveWeaponsBtn );
	AddItem( ffaDmChk ); AddItem( infAmmoChk ); AddItem( infNadesChk ); AddItem( instantRespawnChk ); AddItem( resetFunBtn );
	AddItem( chaosModeChk ); AddItem( chaosNextBtn );
	AddItem( clutchModeChk ); AddItem( mvpKitSpin ); AddItem( recDemoBtn ); AddItem( stopDemoBtn );
	AddItem( duelAwpBtn ); AddItem( duelDeagleBtn ); AddItem( duelKnifeBhopBtn ); AddItem( duelChaosBtn ); AddItem( duelRifleBtn );
	AddItem( knifeRoundBtn ); AddItem( liveMatchBtn ); AddItem( hideSeekBtn ); AddItem( coop2v8Btn ); AddItem( allTalkChk ); AddItem( friendlyFireChk ); AddItem( lanAnnounceChk );

	AddItem( skinsBtn ); AddItem( xhairBtn ); AddItem( closeBtn );
	SwitchTab( 0 );
}

void CMenuCommandPanel::ApplyLanguage()
{
	bool tr = ( EngFuncs::GetCvarFloat( "cl_lang" ) >= 0.5f );
	banner.szName = tr ? "HIZLI KOMUT MENUSU  [H / INS]" : "QUICK COMMAND MENU  [H / INS]";
	tabBtns[0].SetNameAndStatus( tr ? "BOTLAR & MAC" : "BOTS & MATCH",
		tr ? "Bot kontrolleri, mac kurallari, Low-PC FPS ve hizli haritalar." : "Bot controls, match rules, Low-PC FPS mode & quick maps." );
	tabBtns[1].SetNameAndStatus( tr ? "ANTRENMAN / KAOS" : "PRACTICE / FUN",
		tr ? "Auto-Bhop, Kaos Raundu, Noclip, God Mode, FFA DM ve Demo." : "Auto-Bhop, Chaos Round Mode, Noclip, God Mode & FFA DM." );
	tabBtns[2].SetNameAndStatus( tr ? "LAN / 1v1 DUELLO" : "LAN / 1v1 DUEL",
		tr ? "Botsuz 1v1 arkadas duellolari, Bicak Raundu, LIVE ve LAN ayarlari." : "Bot-free 1v1 duels, Knife Round, LIVE MR15 & LAN toggles." );
	langBtn.SetNameAndStatus( tr ? "Dil: Turkce [TR]" : "Language: EN",
		tr ? "Oyun dilini Ingilizce / Turkce olarak degistir." : "Switch game language between English and Turkish." );

	addBotTBtn.SetNameAndStatus(     tr ? "+1 Bot (Terorist)"      : "+1 Bot (Terrorist)",     "bot_add_t" );
	addBotCTBtn.SetNameAndStatus(    tr ? "+1 Bot (Anti-Terorist)" : "+1 Bot (Counter-T)",     "bot_add_ct" );
	addBots4Btn.SetNameAndStatus(    tr ? "+4 Bot (Karisik)"       : "+4 Bots (Mixed)",        "bot_add x4" );
	match5v5Btn.SetNameAndStatus(    tr ? "5v5 Mac (9 Bot)"        : "5v5 Match (9 Bots)",     "bot_quota 9" );
	kickBotsBtn.SetNameAndStatus(    tr ? "Tum Botlari At"         : "Kick All Bots",          "bot_kick" );
	killBotsBtn.SetNameAndStatus(    tr ? "Tum Botlari Oldur"      : "Kill All Bots",          "bot_kill" );
	botStopChk.SetNameAndStatus(     tr ? "Botlari Dondur"         : "Freeze / Stop Bots",     "bot_stop" );
	botKnivesChk.SetNameAndStatus(   tr ? "Botlar Sadece Bicak"    : "Knives Only Bots",       "bot_knives_only" );
	botDiffSpin.SetNameAndStatus(    tr ? "Bot Zorlugu"            : "Bot Difficulty",         "bot_difficulty" );

	restartBtn.SetNameAndStatus(     tr ? "Raundu Yenile (1s)"     : "Restart Round (1s)",     "sv_restart 1" );
	moneyBtn.SetNameAndStatus(       tr ? "$16,000 Para Ver"       : "Give $16,000 Cash",      "impulse 101" );
	warmupBtn.SetNameAndStatus(      tr ? "Aim Antrenman Isinma"   : "Aim Practice Warmup",    tr ? "9dk raund, $16000, sinirsiz mermi." : "9m round, $16000, infinite ammo." );
	normalBtn.SetNameAndStatus(      tr ? "Standart Mac Kurallari" : "Standard Match Rules",   tr ? "Normal mac kurallarina don." : "Restore standard match rules." );
	muteRadioBtn.SetNameAndStatus(   tr ? "Bot Telsizini Sustur"   : "Mute Bot Radio",         "bot_chatter off" );
	autoBalanceChk.SetNameAndStatus( tr ? "Otomatik Takim Dengele" : "Auto Team Balance",      "mp_autoteambalance" );
	noTeamLimitChk.SetNameAndStatus( tr ? "Takim Limiti Kaldir"    : "Unlock Teams (1v10)",    "mp_limitteams 0" );
	lowPcModeChk.SetNameAndStatus(   tr ? "Eski PC Ultra FPS Modu" : "Low-PC Ultra FPS Mode",  tr ? "Eski PC icin maksimum FPS optimizasyonu." : "Extreme FPS boost for older PCs." );
	perfOverlayChk.SetNameAndStatus( tr ? "Canli FPS / ms / Ping"  : "Live Perf Overlay (FPS/ms)", "cl_perf_overlay" );
	kdOverlayChk.SetNameAndStatus(   tr ? "Canli K/D & HS% Sayaci" : "Live K/D & HS% Counter", "cl_kd_overlay" );

	bhopSurfChk.SetNameAndStatus(       tr ? "Auto-Bhop & Surf (AA 100)" : "Auto-Bhop & Surf (AA 100)", "sv_autobunnyhopping 1" );
	lowGravChk.SetNameAndStatus(        tr ? "Dusuk Yercekimi (200)"     : "Low Gravity Mode (200)",    "sv_gravity 200" );
	noclipBtn.SetNameAndStatus(         tr ? "Ucus Modu (Noclip)"        : "Toggle Noclip (Fly)",       "noclip" );
	godBtn.SetNameAndStatus(            tr ? "Olumsuzluk (God Mode)"     : "Toggle God Mode",           "god" );
	giveWeaponsBtn.SetNameAndStatus(    tr ? "AK47 + AWP + Deagle Ver"   : "Give AK47 + AWP + Deagle",  "give weapons" );
	ffaDmChk.SetNameAndStatus(          tr ? "Herkes Tek (FFA DM)"       : "FFA Deathmatch Mode",       "mp_freeforall 1" );
	infAmmoChk.SetNameAndStatus(        tr ? "Sinirsiz Mermi"            : "Infinite Ammo",             "mp_infinite_ammo 2" );
	infNadesChk.SetNameAndStatus(       tr ? "Sinirsiz Bomba"            : "Infinite Grenades",         "mp_infinite_grenades 1" );
	instantRespawnChk.SetNameAndStatus( tr ? "Aninda Dogma (Respawn)"    : "Instant Respawn",           "mp_forcerespawn 1" );
	resetFunBtn.SetNameAndStatus(       tr ? "Tum Fun Modlarini Sifirla" : "Reset All Fun Modes",       tr ? "Tum eglence ve kaos ayarlarini kapat." : "Restore all normal physics & match rules." );
	chaosModeChk.SetNameAndStatus(      tr ? "Kaos Raundu Modu (Rastgele)" : "Chaos Round Mode (Random)", tr ? "Her raund rastgele cilgin kural gelir! [ALT: Bilgi]" : "Every round activates a random crazy rule! [ALT: Info]" );
	chaosNextBtn.SetNameAndStatus(      tr ? "Yeni Kaos Kurali Cevir"    : "Roll Next Chaos Rule Now",  tr ? "Hemen yeni rastgele Kaos kurali uygula!" : "Trigger a new random Chaos Round rule immediately!" );

	clutchModeChk.SetNameAndStatus( tr ? "Clutch Odak Modu"        : "Clutch Focus Mode",       tr ? "Telsiz ve muzigi sustur, sadece ayak sesi duy." : "Mute radio & music so you only hear footsteps." );
	mvpKitSpin.SetNameAndStatus(    tr ? "MVP Raund Sesi"          : "MVP Round-Win Sound",     "cl_mvp_sound" );
	recDemoBtn.SetNameAndStatus(    tr ? "Demo Kaydini Baslat"     : "Start Demo Recording",    tr ? "0 FPS kaybi ile maci kaydet." : "Record match with 0 FPS loss." );
	stopDemoBtn.SetNameAndStatus(   tr ? "Demo Kaydini Durdur"     : "Stop Demo Recording",     "stop" );
	skinsBtn.SetNameAndStatus(      tr ? "Skin & Ajan Degistirici" : "Open Skin Changer",       tr ? "Silah, bicak, eldiven, ajan ve gokyuzu sec." : "Weapon skins, knives, gloves, agents & skyboxes." );
	xhairBtn.SetNameAndStatus(      tr ? "Crosshair Studyosu"      : "Open Crosshair Studio",   tr ? "Nisangah ayarlari ve canli onizleme." : "Customize crosshair presets and live preview." );
	closeBtn.SetNameAndStatus(      tr ? "Menuyu Kapat  [H / ESC]" : "Close Menu  [H / INS / ESC]", tr ? "Oyuna geri don." : "Return to the game." );

	duelAwpBtn.SetNameAndStatus(       tr ? "1v1 AWP Duellosu (Botsuz)"    : "1v1 AWP Duel (No Bots)",        tr ? "Botlari atar, ikinize de sadece AWP + Bicak verir." : "Kick bots, pure AWP + Knife only for both players!" );
	duelDeagleBtn.SetNameAndStatus(    tr ? "1v1 Deagle Duellosu (Botsuz)" : "1v1 Deagle Duel (No Bots)",     tr ? "Botlari atar, ikinize de sadece Deagle verir." : "Kick bots, pure Deagle + Knife only for both players!" );
	duelKnifeBhopBtn.SetNameAndStatus( tr ? "1v1 Bicak + Bhop (Botsuz)"    : "1v1 Knife + Bhop (No Bots)",    tr ? "Botlari atar, Sadece Bicak + Auto-Bhop acar." : "Kick bots, Knives Only + Auto-Bhop!" );
	duelChaosBtn.SetNameAndStatus(     tr ? "1v1 Kaos Duellosu (Botsuz)"   : "1v1 Chaos Duel (No Bots)",      tr ? "Botlari atar, her raund rastgele Kaos kurali acar." : "Kick bots & enable Chaos Round Mode for 1v1!" );
	duelRifleBtn.SetNameAndStatus(     tr ? "1v1 Tufek ($16,000, Botsuz)"  : "1v1 Rifle ($16,000, No Bots)",  tr ? "Botlari atar, $16,000 ile normal satin alma acar." : "Kick bots, $16,000 & normal buying for 1v1!" );
	knifeRoundBtn.SetNameAndStatus(    tr ? "Bicak Raundu (Taraf Sec)"     : "Knife Round (Pick Sides)",      tr ? "E-spor Bicak Raundu baslatir — kazanan taraf secer!" : "Start an esports Knife Round — winner picks side!" );
	liveMatchBtn.SetNameAndStatus(     tr ? "LIVE! Maci Baslat (MR15)"     : "LIVE! Start Match (MR15)",      tr ? "Skoru sifirlar, $16,000 para ve takim dengesiz (limitsiz) mac baslatir!" : "Reset scores, $16,000 start money & unlocked teams!" );
	hideSeekBtn.SetNameAndStatus(      tr ? "Saklambac Modu (Hide & Seek)" : "Hide & Seek LAN Mode",          tr ? "Sadece bicak, el feneri, bhop ve hafif yercekimi — T saklanir, CT arar!" : "Knives only, flashlight ON, Bhop & light gravity — T hides, CT seeks!" );
	coop2v8Btn.SetNameAndStatus(       tr ? "CO-OP: 2v8 Botlara Karsi"     : "CO-OP: 2v8 vs Expert Bots",     tr ? "Ikiniz de CT gecin — karsiya 8 Expert T botu ve $16,000 para!" : "Both friends join CT against 8 Expert Terrorist bots ($16,000)!" );
	allTalkChk.SetNameAndStatus(       tr ? "All-Talk Mikrofon (sv_alltalk)": "All-Talk Voice (sv_alltalk)",  tr ? "Iki takim birbirini sesli sohbette duyar." : "Hear both teams on voice chat even while dead!" );
	friendlyFireChk.SetNameAndStatus(  tr ? "Dost Atesi (mp_friendlyfire)" : "Friendly Fire (mp_friendlyfire)", tr ? "Takim arkadasina hasar vermeyi ac/kapat." : "Enable or disable teammate damage." );
	lanAnnounceChk.SetNameAndStatus(   tr ? "LAN Sohbet Duyurulari"        : "LAN Chat Broadcasts",           tr ? "Bicak kill, ACE, Bas Dusman ve Intikam sohbete yazilir." : "Announce Knife kills, ACE, Nemesis & Revenge in chat!" );
}

void CMenuCommandPanel::ToggleLanguage()
{
	bool tr = ( EngFuncs::GetCvarFloat( "cl_lang" ) >= 0.5f );
	EngFuncs::CvarSetValue( "cl_lang", tr ? 0.0f : 1.0f );
	ApplyLanguage();
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::_VidInit()
{
	m_iOpenedTime           = uiStatic.realTime;
	botStopChk.bChecked     = ( EngFuncs::GetCvarFloat( "bot_stop" ) != 0.0f );
	botKnivesChk.bChecked   = ( EngFuncs::GetCvarFloat( "bot_knives_only" ) != 0.0f );
	botDiffSpin.UpdateEditable();

	autoBalanceChk.bChecked = ( EngFuncs::GetCvarFloat( "mp_autoteambalance" ) != 0.0f );
	noTeamLimitChk.bChecked = ( EngFuncs::GetCvarFloat( "mp_limitteams" ) == 0.0f );
	lowPcModeChk.bChecked   = ( EngFuncs::GetCvarFloat( "r_decals" ) <= 0.0f && EngFuncs::GetCvarFloat( "gl_anisotropy" ) <= 0.0f );
	perfOverlayChk.bChecked = ( EngFuncs::GetCvarFloat( "cl_perf_overlay" ) != 0.0f );
	kdOverlayChk.bChecked   = ( EngFuncs::GetCvarFloat( "cl_kd_overlay" ) != 0.0f );

	bhopSurfChk.bChecked       = ( EngFuncs::GetCvarFloat( "sv_autobunnyhopping" ) != 0.0f );
	lowGravChk.bChecked        = ( EngFuncs::GetCvarFloat( "sv_gravity" ) < 400.0f );
	ffaDmChk.bChecked          = ( EngFuncs::GetCvarFloat( "mp_freeforall" ) != 0.0f );
	infAmmoChk.bChecked        = ( EngFuncs::GetCvarFloat( "mp_infinite_ammo" ) != 0.0f || EngFuncs::GetCvarFloat( "sv_infinite_ammo" ) != 0.0f );
	infNadesChk.bChecked       = ( EngFuncs::GetCvarFloat( "mp_infinite_grenades" ) != 0.0f );
	instantRespawnChk.bChecked = ( EngFuncs::GetCvarFloat( "mp_forcerespawn" ) != 0.0f );
	chaosModeChk.bChecked      = ( EngFuncs::GetCvarFloat( "cl_chaos_mode" ) != 0.0f );
	clutchModeChk.bChecked     = ( EngFuncs::GetCvarFloat( "cl_clutch_mode" ) != 0.0f );
	allTalkChk.bChecked        = ( EngFuncs::GetCvarFloat( "sv_alltalk" ) != 0.0f );
	friendlyFireChk.bChecked   = ( EngFuncs::GetCvarFloat( "mp_friendlyfire" ) != 0.0f );
	lanAnnounceChk.bChecked    = ( EngFuncs::GetCvarFloat( "cl_lan_announce" ) != 0.0f );
	mvpKitSpin.UpdateEditable();

	ApplyLanguage();
	SwitchTab( curTab );
}

ADD_MENU( menu_cmdpanel, CMenuCommandPanel, UI_CommandPanel_Menu );
