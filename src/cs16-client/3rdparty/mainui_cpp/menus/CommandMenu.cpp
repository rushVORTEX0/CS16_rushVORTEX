/*
Quick In-Game Command Menu (by rushVORTEX)
Opened / toggled directly in-game via H or INS key
Tab 0: MATCH & BOTS    (Bot Management | Server Rules | Quick Maps)
Tab 1: PRACTICE & FUN  (Aim & Practice | Movement & DM | Chaos Mode)
Tab 2: LAN & 1v1       (1v1 Duels | Party & Co-op | LAN Match Flow)
Tab 3: HUD & TOOLS     (Performance & HUD | Audio & Clutch | Demo Recorder)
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
	void Draw() override;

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

	// Tab 0: Match & Bots callbacks
	void ToggleBotStop();
	void ToggleBotKnives();
	void OnBotDiffChanged();
	void ToggleAutoBalance();
	void ToggleNoTeamLimit();
	void ToggleFriendlyFire();
	void ToggleAllTalk();

	// Tab 1: Practice & Fun callbacks
	void ToggleInfAmmo();
	void ToggleInfNades();
	void ToggleInstantRespawn();
	void ToggleBhopSurf();
	void ToggleLowGravity();
	void ToggleFfaDm();
	void ToggleChaosMode();
	void RollNextChaosRule();
	void ToggleWeaponRoulette();
	void RollNextRouletteWeapon();

	// Tab 2: LAN & 1v1 callbacks
	void ToggleLanAnnounce();
	void ToggleGunGame();

	// Tab 3: HUD & Tools callbacks
	void ToggleLowPcMode();
	void TogglePerfOverlay();
	void ToggleKdOverlay();
	void ToggleKillBanner();
	void ToggleDamageRecap();
	void ToggleClutchMode();
	void OnMvpKitChanged();
	void StartDemoRecord();
	void StopDemoRecord();

	// Top 4-Tab Strip + Language Toggle
	CMenuPicButton   tabBtns[4];
	CMenuPicButton   langBtn;

	// --- TAB 0: MATCH & BOTS ---
	// Col 1: Bot Management
	CMenuPicButton   addBotTBtn;
	CMenuPicButton   addBotCTBtn;
	CMenuPicButton   addBots4Btn;
	CMenuPicButton   match5v5Btn;
	CMenuPicButton   kickBotsBtn;
	CMenuPicButton   killBotsBtn;
	CMenuPicButton   muteRadioBtn;
	CMenuCheckBox    botStopChk;
	CMenuCheckBox    botKnivesChk;
	CMenuSpinControl botDiffSpin;

	// Col 2: Server Rules
	CMenuPicButton   restartBtn;
	CMenuPicButton   moneyBtn;
	CMenuPicButton   normalBtn;
	CMenuCheckBox    autoBalanceChk;
	CMenuCheckBox    noTeamLimitChk;
	CMenuCheckBox    friendlyFireChk;
	CMenuCheckBox    allTalkChk;

	// Col 3: Quick Maps
	CMenuPicButton   mapDust2Btn;
	CMenuPicButton   mapInfernoBtn;
	CMenuPicButton   mapNukeBtn;
	CMenuPicButton   mapTrainBtn;
	CMenuPicButton   mapAztecBtn;
	CMenuPicButton   mapItalyBtn;

	// --- TAB 1: PRACTICE & FUN ---
	// Col 1: Aim & Practice
	CMenuPicButton   warmupBtn;
	CMenuPicButton   giveWeaponsBtn;
	CMenuPicButton   noclipBtn;
	CMenuPicButton   godBtn;
	CMenuCheckBox    infAmmoChk;
	CMenuCheckBox    infNadesChk;
	CMenuCheckBox    instantRespawnChk;

	// Col 2: Movement & DM
	CMenuCheckBox    bhopSurfChk;
	CMenuCheckBox    lowGravChk;
	CMenuCheckBox    ffaDmChk;
	CMenuPicButton   resetFunBtn;

	// Col 3: Chaos & Roulette Modes
	CMenuCheckBox    chaosModeChk;
	CMenuPicButton   chaosNextBtn;
	CMenuCheckBox    rouletteChk;
	CMenuPicButton   rouletteNextBtn;

	// --- TAB 2: LAN & 1v1 ---
	// Col 1: 1v1 Duels (No Bots)
	CMenuPicButton   duelAwpBtn;
	CMenuPicButton   duelDeagleBtn;
	CMenuPicButton   duelRifleBtn;
	CMenuPicButton   duelKnifeBhopBtn;
	CMenuPicButton   duelChaosBtn;

	// Col 2: Party & Co-op
	CMenuPicButton   gunGameBtn;
	CMenuPicButton   hideSeekBtn;
	CMenuPicButton   coop2v8Btn;
	CMenuCheckBox    gunGameChk;

	// Col 3: LAN Match Flow
	CMenuPicButton   knifeRoundBtn;
	CMenuPicButton   liveMatchBtn;
	CMenuCheckBox    lanAnnounceChk;

	// --- TAB 3: HUD & TOOLS ---
	// Col 1: Performance & HUD
	CMenuCheckBox    lowPcModeChk;
	CMenuCheckBox    perfOverlayChk;
	CMenuCheckBox    kdOverlayChk;
	CMenuCheckBox    killBannerChk;
	CMenuCheckBox    damageRecapChk;

	// Col 2: Audio & Clutch
	CMenuCheckBox    clutchModeChk;
	CMenuSpinControl mvpKitSpin;

	// Col 3: Demo Recorder
	CMenuPicButton   recDemoBtn;
	CMenuPicButton   stopDemoBtn;

	// Shared Bottom Footer Action Bar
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

void CMenuCommandPanel::Draw()
{
	bool tr = ( EngFuncs::GetCvarFloat( "cl_lang" ) >= 0.5f );
	const char *h1 = "", *h2 = "", *h3 = "";
	if( curTab == 0 )
	{
		h1 = tr ? "BOT YONETIMI" : "BOT MANAGEMENT";
		h2 = tr ? "SUNUCU & MAC KURALLARI" : "SERVER & MATCH RULES";
		h3 = tr ? "HIZLI HARITALAR" : "QUICK MAPS";
	}
	else if( curTab == 1 )
	{
		h1 = tr ? "ANTRENMAN & PRATIK" : "AIM & PRACTICE";
		h2 = tr ? "FIZIK, HAREKET & DM" : "MOVEMENT & DEATHMATCH";
		h3 = tr ? "KAOS & SILAH RULETI" : "CHAOS & WEAPON ROULETTE";
	}
	else if( curTab == 2 )
	{
		h1 = tr ? "1v1 DUELLOLAR (BOTSUZ)" : "1v1 DUELS (NO BOTS)";
		h2 = tr ? "PARTI & CO-OP MODLARI" : "PARTY & CO-OP MODES";
		h3 = tr ? "LAN MAC YONETIMI" : "LAN MATCH FLOW";
	}
	else
	{
		h1 = tr ? "PERFORMANS & HUD" : "PERFORMANCE & HUD";
		h2 = tr ? "SES & ODAK" : "AUDIO & FOCUS";
		h3 = tr ? "DEMO KAYIT (0 LAG)" : "DEMO RECORDER (0 LAG)";
	}

	const int cols[3] = { 44, 356, 668 };
	const char *hdrs[3] = { h1, h2, h3 };
	const int cardW = 310;
	const int cardY = 128;
	const int cardH = 486;

	for( int i = 0; i < 3; i++ )
	{
		int x = (int)( cols[i] * uiStatic.scaleX );
		int y = (int)( cardY * uiStatic.scaleY );
		int w = (int)( cardW * uiStatic.scaleX );
		int h = (int)( cardH * uiStatic.scaleY );
		int topH = (int)( 2 * uiStatic.scaleY );
		if( topH < 2 ) topH = 2;
		int hdrH = (int)( 28 * uiStatic.scaleY );

		UI_FillRect( x, y, w, h, 0xCC0D131F );
		UI_DrawRectangleExt( Point( x, y ), Size( w, h ), 0xFF28364A, 1 );
		UI_FillRect( x, y, w, topH, 0xFFF5A623 );
		UI_FillRect( x + 1, y + hdrH, w - 2, 1, 0xFF223044 );

		UI_DrawString( uiStatic.hTinyFont,
			Point( x + (int)( 12 * uiStatic.scaleX ), y + (int)( 7 * uiStatic.scaleY ) ),
			Size( w - (int)( 24 * uiStatic.scaleX ), (int)( 18 * uiStatic.scaleY ) ),
			hdrs[i], 0xFFF5A623,
			UI_TINY_CHAR_HEIGHT * uiStatic.scaleY, QM_LEFT, ETF_FORCECOL | ETF_NOSIZELIMIT );
	}

	// Bottom Footer Divider
	int fy = (int)( 624 * uiStatic.scaleY );
	UI_FillRect( (int)( 44 * uiStatic.scaleX ), fy, (int)( 934 * uiStatic.scaleX ), 1, 0xFF2A394E );

	CMenuFramework::Draw();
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
	bool t3 = ( tab == 3 );

	tabBtns[0].bSelected = t0;
	tabBtns[1].bSelected = t1;
	tabBtns[2].bSelected = t2;
	tabBtns[3].bSelected = t3;

	// Tab 0: Match & Bots
	addBotTBtn.SetVisibility( t0 );
	addBotCTBtn.SetVisibility( t0 );
	addBots4Btn.SetVisibility( t0 );
	match5v5Btn.SetVisibility( t0 );
	kickBotsBtn.SetVisibility( t0 );
	killBotsBtn.SetVisibility( t0 );
	muteRadioBtn.SetVisibility( t0 );
	botStopChk.SetVisibility( t0 );
	botKnivesChk.SetVisibility( t0 );
	botDiffSpin.SetVisibility( t0 );

	restartBtn.SetVisibility( t0 );
	moneyBtn.SetVisibility( t0 );
	normalBtn.SetVisibility( t0 );
	autoBalanceChk.SetVisibility( t0 );
	noTeamLimitChk.SetVisibility( t0 );
	friendlyFireChk.SetVisibility( t0 );
	allTalkChk.SetVisibility( t0 );

	mapDust2Btn.SetVisibility( t0 );
	mapInfernoBtn.SetVisibility( t0 );
	mapNukeBtn.SetVisibility( t0 );
	mapTrainBtn.SetVisibility( t0 );
	mapAztecBtn.SetVisibility( t0 );
	mapItalyBtn.SetVisibility( t0 );

	// Tab 1: Practice & Fun
	warmupBtn.SetVisibility( t1 );
	giveWeaponsBtn.SetVisibility( t1 );
	noclipBtn.SetVisibility( t1 );
	godBtn.SetVisibility( t1 );
	infAmmoChk.SetVisibility( t1 );
	infNadesChk.SetVisibility( t1 );
	instantRespawnChk.SetVisibility( t1 );

	bhopSurfChk.SetVisibility( t1 );
	lowGravChk.SetVisibility( t1 );
	ffaDmChk.SetVisibility( t1 );
	resetFunBtn.SetVisibility( t1 );

	chaosModeChk.SetVisibility( t1 );
	chaosNextBtn.SetVisibility( t1 );
	rouletteChk.SetVisibility( t1 );
	rouletteNextBtn.SetVisibility( t1 );

	// Tab 2: LAN & 1v1
	duelAwpBtn.SetVisibility( t2 );
	duelDeagleBtn.SetVisibility( t2 );
	duelRifleBtn.SetVisibility( t2 );
	duelKnifeBhopBtn.SetVisibility( t2 );
	duelChaosBtn.SetVisibility( t2 );

	gunGameBtn.SetVisibility( t2 );
	hideSeekBtn.SetVisibility( t2 );
	coop2v8Btn.SetVisibility( t2 );
	gunGameChk.SetVisibility( t2 );

	knifeRoundBtn.SetVisibility( t2 );
	liveMatchBtn.SetVisibility( t2 );
	lanAnnounceChk.SetVisibility( t2 );

	// Tab 3: HUD & Tools
	lowPcModeChk.SetVisibility( t3 );
	perfOverlayChk.SetVisibility( t3 );
	kdOverlayChk.SetVisibility( t3 );
	killBannerChk.SetVisibility( t3 );
	damageRecapChk.SetVisibility( t3 );

	clutchModeChk.SetVisibility( t3 );
	mvpKitSpin.SetVisibility( t3 );

	recDemoBtn.SetVisibility( t3 );
	stopDemoBtn.SetVisibility( t3 );
}

void CMenuCommandPanel::ToggleBotStop()
{
	EngFuncs::CvarSetValue( "bot_stop", botStopChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleBotKnives()
{
	EngFuncs::CvarSetValue( "bot_knives_only", botKnivesChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::OnBotDiffChanged()
{
	EngFuncs::CvarSetValue( "bot_difficulty", botDiffSpin.GetCurrentValue() );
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

void CMenuCommandPanel::ToggleFriendlyFire()
{
	EngFuncs::CvarSetValue( "mp_friendlyfire", friendlyFireChk.bChecked ? 1.0f : 0.0f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::ToggleAllTalk()
{
	EngFuncs::CvarSetValue( "sv_alltalk", allTalkChk.bChecked ? 1.0f : 0.0f );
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

void CMenuCommandPanel::ToggleWeaponRoulette()
{
	EngFuncs::CvarSetValue( "cl_weapon_roulette", rouletteChk.bChecked ? 1.0f : 0.0f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::RollNextRouletteWeapon()
{
	rouletteChk.bChecked = true;
	ExecCmd( "roulette_roll\n", true );
}

void CMenuCommandPanel::ToggleLanAnnounce()
{
	EngFuncs::CvarSetValue( "cl_lan_announce", lanAnnounceChk.bChecked ? 1.0f : 0.0f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCommandPanel::ToggleGunGame()
{
	EngFuncs::CvarSetValue( "cl_gungame", gunGameChk.bChecked ? 1.0f : 0.0f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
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

void CMenuCommandPanel::ToggleKillBanner()
{
	EngFuncs::CvarSetValue( "cl_killstreak_hud", killBannerChk.bChecked ? 1.0f : 0.0f );
}

void CMenuCommandPanel::ToggleDamageRecap()
{
	EngFuncs::CvarSetValue( "cl_damage_log", damageRecapChk.bChecked ? 1.0f : 0.0f );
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

void CMenuCommandPanel::_Init()
{
	banner.szName = "QUICK COMMAND MENU  [H / INS]";
	banner.SetRect( 44, 22, 934, 52 );
	AddItem( banner );

	// 4 Pure Category Tabs + Language Toggle (Aligned with 44..978 card grid)
	tabBtns[0].SetNameAndStatus( "MATCH & BOTS", "Bot management, server match rules & quick map switcher." );
	tabBtns[0].SetRect( 44, 84, 186, 36 );
	tabBtns[0].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[0].onReleased, { ((CMenuCommandPanel*)pExtra)->SwitchTab( 0 ); } );
	AddItem( tabBtns[0] );

	tabBtns[1].SetNameAndStatus( "PRACTICE & FUN", "Aim warmup, sandbox cheats, Auto-Bhop, FFA DM & Chaos Round Mode." );
	tabBtns[1].SetRect( 238, 84, 186, 36 );
	tabBtns[1].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[1].onReleased, { ((CMenuCommandPanel*)pExtra)->SwitchTab( 1 ); } );
	AddItem( tabBtns[1] );

	tabBtns[2].SetNameAndStatus( "LAN & 1v1", "Bot-free 1v1 duels, Hide & Seek, CO-OP 2v8, Knife Round & LIVE MR15." );
	tabBtns[2].SetRect( 432, 84, 186, 36 );
	tabBtns[2].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[2].onReleased, { ((CMenuCommandPanel*)pExtra)->SwitchTab( 2 ); } );
	AddItem( tabBtns[2] );

	tabBtns[3].SetNameAndStatus( "HUD & TOOLS", "FPS optimization, Perf/KD overlays, Clutch Focus, MVP sound & Demo Recorder." );
	tabBtns[3].SetRect( 626, 84, 186, 36 );
	tabBtns[3].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[3].onReleased, { ((CMenuCommandPanel*)pExtra)->SwitchTab( 3 ); } );
	AddItem( tabBtns[3] );

	langBtn.SetNameAndStatus( "LANG: EN", "Switch game language between English and Turkish." );
	langBtn.SetRect( 820, 84, 158, 36 );
	langBtn.onReleased = VoidCb( &CMenuCommandPanel::ToggleLanguage );
	AddItem( langBtn );

	const int c1 = 56;
	const int c2 = 368;
	const int c3 = 680;
	const int w  = 286;
	const int bh = 34;
	const int step = 40;

	// ================= TAB 0: MATCH & BOTS =================
	// Col 1: Bot Management (All bot controls in one card)
	int y1 = 164;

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
	killBotsBtn.SetRect( c1, y1, w, bh ); y1 += step;
	killBotsBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( killBotsBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_kill\n" ); } );

	muteRadioBtn.SetNameAndStatus( "Mute Bot Radio", "Silence bot radio chatter (bot_chatter off)." );
	muteRadioBtn.SetRect( c1, y1, w, bh ); y1 += step + 6;
	muteRadioBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( muteRadioBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_chatter off\n" ); } );

	botStopChk.SetNameAndStatus( "Freeze / Stop Bots", "Pause all bot movement & shooting for aim practice (bot_stop)." );
	botStopChk.SetRect( c1, y1, 24, 24 ); y1 += 32;
	botStopChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleBotStop );

	botKnivesChk.SetNameAndStatus( "Knives Only Bots", "Restrict bots to knives only (bot_knives_only)." );
	botKnivesChk.SetRect( c1, y1, 24, 24 ); y1 += 54;
	botKnivesChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleBotKnives );

	static CStringArrayModel diffModel( g_szBotDiffs, 4 );
	botDiffSpin.SetNameAndStatus( "Bot Difficulty", "Set difficulty for newly added bots (bot_difficulty)." );
	botDiffSpin.Setup( &diffModel );
	botDiffSpin.LinkCvar( "bot_difficulty", CMenuEditable::CVAR_VALUE );
	botDiffSpin.onChanged = VoidCb( &CMenuCommandPanel::OnBotDiffChanged );
	botDiffSpin.SetRect( c1, y1, w, 30 );

	// Col 2: Server & Match Rules (Pure server/match settings only)
	int y2 = 164;

	restartBtn.SetNameAndStatus( "Restart Round (1s)", "Restart the current match in 1 second (sv_restart 1)." );
	restartBtn.SetRect( c2, y2, w, 38 ); y2 += 48;
	restartBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( restartBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_restart 1\n", true ); } );

	moneyBtn.SetNameAndStatus( "Give $16,000 Cash", "Grant maximum cash immediately (sv_cheats 1; impulse 101)." );
	moneyBtn.SetRect( c2, y2, w, 38 ); y2 += 48;
	moneyBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( moneyBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; impulse 101\n", true ); } );

	normalBtn.SetNameAndStatus( "Standard Match Rules", "Restore 1.75m round, $800 start money, normal ammo & cheats off." );
	normalBtn.SetRect( c2, y2, w, 38 ); y2 += 56;
	normalBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( normalBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_autoteambalance 1; mp_limitteams 2; mp_roundtime 1.75; mp_freezetime 3; mp_startmoney 800; mp_infinite_ammo 0; sv_infinite_ammo 0; sv_cheats 0; sv_restart 1\n", true );
	} );

	autoBalanceChk.SetNameAndStatus( "Auto Team Balance", "Automatically equalize teams at round end (mp_autoteambalance)." );
	autoBalanceChk.SetRect( c2, y2, 24, 24 ); y2 += 40;
	autoBalanceChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleAutoBalance );

	noTeamLimitChk.SetNameAndStatus( "Unlock Teams (1v10)", "Disable team size limit & auto-balance (mp_limitteams 0)." );
	noTeamLimitChk.SetRect( c2, y2, 24, 24 ); y2 += 40;
	noTeamLimitChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleNoTeamLimit );

	friendlyFireChk.SetNameAndStatus( "Friendly Fire (mp_friendlyfire)", "Enable or disable teammate damage." );
	friendlyFireChk.SetRect( c2, y2, 24, 24 ); y2 += 40;
	friendlyFireChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleFriendlyFire );

	allTalkChk.SetNameAndStatus( "All-Talk Voice (sv_alltalk)", "Hear both teams on voice chat even while dead!" );
	allTalkChk.SetRect( c2, y2, 24, 24 );
	allTalkChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleAllTalk );

	// Col 3: Quick Maps
	int y3 = 164;

	mapDust2Btn.SetNameAndStatus( "Map: de_dust2", "Switch map immediately to de_dust2." );
	mapDust2Btn.SetRect( c3, y3, w, 38 ); y3 += 46;
	mapDust2Btn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapDust2Btn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_dust2\n", true ); } );

	mapInfernoBtn.SetNameAndStatus( "Map: de_inferno", "Switch map immediately to de_inferno." );
	mapInfernoBtn.SetRect( c3, y3, w, 38 ); y3 += 46;
	mapInfernoBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapInfernoBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_inferno\n", true ); } );

	mapNukeBtn.SetNameAndStatus( "Map: de_nuke", "Switch map immediately to de_nuke." );
	mapNukeBtn.SetRect( c3, y3, w, 38 ); y3 += 46;
	mapNukeBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapNukeBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_nuke\n", true ); } );

	mapTrainBtn.SetNameAndStatus( "Map: de_train", "Switch map immediately to de_train." );
	mapTrainBtn.SetRect( c3, y3, w, 38 ); y3 += 46;
	mapTrainBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapTrainBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_train\n", true ); } );

	mapAztecBtn.SetNameAndStatus( "Map: de_aztec", "Switch map immediately to de_aztec." );
	mapAztecBtn.SetRect( c3, y3, w, 38 ); y3 += 46;
	mapAztecBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapAztecBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel de_aztec\n", true ); } );

	mapItalyBtn.SetNameAndStatus( "Map: cs_italy", "Switch map immediately to cs_italy." );
	mapItalyBtn.SetRect( c3, y3, w, 38 );
	mapItalyBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( mapItalyBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "changelevel cs_italy\n", true ); } );

	// ================= TAB 1: PRACTICE & FUN =================
	// Col 1: Aim & Practice (All warmup, sandbox & infinite ammo tools)
	int fy1 = 166;

	warmupBtn.SetNameAndStatus( "Aim Practice Warmup", "9m round, 0s freeze, $16000, infinite ammo, no team limit." );
	warmupBtn.SetRect( c1, fy1, w, 38 ); fy1 += 46;
	warmupBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( warmupBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; mp_autoteambalance 0; mp_limitteams 0; mp_roundtime 9; mp_freezetime 0; mp_startmoney 16000; mp_buytime 99; mp_infinite_ammo 2; sv_infinite_ammo 1; impulse 101; sv_restart 1\n", true );
	} );

	giveWeaponsBtn.SetNameAndStatus( "Give AK47 + AWP + Deagle", "Spawn top rifles, pistol & grenades immediately." );
	giveWeaponsBtn.SetRect( c1, fy1, w, 38 ); fy1 += 46;
	giveWeaponsBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( giveWeaponsBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; give weapon_ak47; give weapon_awp; give weapon_deagle; give weapon_hegrenade; give weapon_flashbang\n", true );
	} );

	noclipBtn.SetNameAndStatus( "Toggle Noclip (Fly)", "Fly freely through walls (requires sv_cheats 1)." );
	noclipBtn.SetRect( c1, fy1, w, 38 ); fy1 += 46;
	noclipBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( noclipBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; noclip\n", true ); } );

	godBtn.SetNameAndStatus( "Toggle God Mode", "Become invincible to damage (requires sv_cheats 1)." );
	godBtn.SetRect( c1, fy1, w, 38 ); fy1 += 54;
	godBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( godBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_cheats 1; god\n", true ); } );

	infAmmoChk.SetNameAndStatus( "Infinite Ammo", "Unlimited reserve & clip ammo (mp_infinite_ammo 2)." );
	infAmmoChk.SetRect( c1, fy1, 24, 24 ); fy1 += 40;
	infAmmoChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleInfAmmo );

	infNadesChk.SetNameAndStatus( "Infinite Grenades", "Unlimited HE, Flash & Smoke grenades (mp_infinite_grenades 1)." );
	infNadesChk.SetRect( c1, fy1, 24, 24 ); fy1 += 40;
	infNadesChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleInfNades );

	instantRespawnChk.SetNameAndStatus( "Instant Respawn", "Respawn immediately after dying (mp_forcerespawn 1)." );
	instantRespawnChk.SetRect( c1, fy1, 24, 24 );
	instantRespawnChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleInstantRespawn );

	// Col 2: Movement & Deathmatch
	int fy2 = 170;

	bhopSurfChk.SetNameAndStatus( "Auto-Bhop & Surf (AA 100)", "Hold Space to auto-bhop + unlock speed cap & sv_airaccelerate 100." );
	bhopSurfChk.SetRect( c2, fy2, 24, 24 ); fy2 += 44;
	bhopSurfChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleBhopSurf );

	lowGravChk.SetNameAndStatus( "Low Gravity Mode (200)", "Switch between Moon Gravity (200) and Normal Gravity (800)." );
	lowGravChk.SetRect( c2, fy2, 24, 24 ); fy2 += 44;
	lowGravChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleLowGravity );

	ffaDmChk.SetNameAndStatus( "FFA Deathmatch Mode", "Everyone vs Everyone + instant respawn + free armor." );
	ffaDmChk.SetRect( c2, fy2, 24, 24 ); fy2 += 56;
	ffaDmChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleFfaDm );

	resetFunBtn.SetNameAndStatus( "Reset All Fun Modes", "Restore normal gravity, bhop off, Chaos off, FFA off, cheats off." );
	resetFunBtn.SetRect( c2, fy2, w, 42 );
	resetFunBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( resetFunBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "chaos_off; sv_gravity 800; sv_friction 4; sv_accelerate 5; sv_maxspeed 320; sv_autobunnyhopping 0; sv_enablebunnyhopping 0; sv_airaccelerate 10; bot_all_weapons; mp_free_armor 0; mp_freeforall 0; mp_forcerespawn 0; mp_infinite_ammo 0; mp_infinite_grenades 0; sv_infinite_ammo 0; bot_deathmatch 0; sv_cheats 0\n" );
		((CMenuCommandPanel*)pExtra)->_VidInit();
	} );

	// Col 3: Chaos & Weapon Roulette Modes
	int fy3 = 170;

	chaosModeChk.SetNameAndStatus( "Chaos Round Mode (Random)", "Every round activates a random crazy rule! [Hold ALT: Info]" );
	chaosModeChk.SetRect( c3, fy3, 24, 24 ); fy3 += 44;
	chaosModeChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleChaosMode );

	chaosNextBtn.SetNameAndStatus( "Roll Next Chaos Rule Now", "Trigger a new random Chaos Round rule immediately!" );
	chaosNextBtn.SetRect( c3, fy3, w, 40 ); fy3 += 66;
	chaosNextBtn.onReleased = VoidCb( &CMenuCommandPanel::RollNextChaosRule );

	rouletteChk.SetNameAndStatus( "Weapon Roulette (Random Gun)", "Normal physics, random weapon every round (buying disabled)!" );
	rouletteChk.SetRect( c3, fy3, 24, 24 ); fy3 += 44;
	rouletteChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleWeaponRoulette );

	rouletteNextBtn.SetNameAndStatus( "Spin New Roulette Weapon", "Roll a fresh random weapon immediately!" );
	rouletteNextBtn.SetRect( c3, fy3, w, 40 );
	rouletteNextBtn.onReleased = VoidCb( &CMenuCommandPanel::RollNextRouletteWeapon );

	// ================= TAB 2: LAN & 1v1 =================
	// Col 1: 1v1 Duels (No Bots)
	int ly1 = 170;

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

	duelRifleBtn.SetNameAndStatus( "1v1 Rifle ($16,000, No Bots)", "Kick bots, $16,000 start money & normal buying for 1v1!" );
	duelRifleBtn.SetRect( c1, ly1, w, 40 ); ly1 += 50;
	duelRifleBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( duelRifleBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; bot_quota 0; bot_kick; mp_freezetime 1; mp_buytime 1.5; mp_startmoney 16000\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"usp\"; mp_t_default_weapons_secondary \"glock18\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_restart 1; say \"[VORTEX] 1v1 RIFLE DUEL ($16,000)!\"\n", true );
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
	duelChaosBtn.SetRect( c1, ly1, w, 40 );
	duelChaosBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( duelChaosBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_quota 0; bot_kick; mp_freezetime 2; cl_chaos_mode 1; sv_restart 1\n", true );
	} );

	// Col 2: Party & Co-op Modes
	int ly2 = 170;

	gunGameBtn.SetNameAndStatus( "Gun Game (12-Weapon Ladder)", "Every kill upgrades your weapon! Final Golden Knife kill wins!" );
	gunGameBtn.SetRect( c2, ly2, w, 42 ); ly2 += 54;
	gunGameBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( gunGameBtn.onReleased, { ((CMenuCommandPanel*)pExtra)->ExecCmd( "gungame_start\n", true ); } );

	hideSeekBtn.SetNameAndStatus( "Hide & Seek LAN Mode", "Knives only, flashlight ON, Bhop & light gravity — T hides, CT seeks!" );
	hideSeekBtn.SetRect( c2, ly2, w, 42 ); ly2 += 54;
	hideSeekBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( hideSeekBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_gungame 0; cl_chaos_mode 0; sys_timescale 1; bot_quota 0; bot_kick; mp_buytime 0; mp_flashlight 1\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_autobunnyhopping 1; sv_enablebunnyhopping 1; sv_airaccelerate 100; sv_gravity 650\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_freezetime 5; mp_roundtime 4; sv_restart 1\n", true );
	} );

	coop2v8Btn.SetNameAndStatus( "CO-OP: 2v8 vs Expert Bots", "Both friends join CT against 8 Expert Terrorist bots ($16,000)!" );
	coop2v8Btn.SetRect( c2, ly2, w, 42 ); ly2 += 60;
	coop2v8Btn.onReleased.pExtra = this;
	SET_EVENT_MULTI( coop2v8Btn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_gungame 0; cl_chaos_mode 0; sys_timescale 1; mp_autoteambalance 0; mp_limitteams 0; mp_freezetime 2; mp_startmoney 16000; mp_buytime 1\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"usp\"; mp_t_default_weapons_secondary \"glock18\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "bot_difficulty 3; bot_all_weapons; bot_join_team t; bot_kick; bot_quota 8; sv_restart 1\n", true );
	} );

	gunGameChk.SetNameAndStatus( "Gun Game Mode Active", "Toggle Gun Game weapon progression on/off." );
	gunGameChk.SetRect( c2, ly2, 24, 24 );
	gunGameChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleGunGame );

	// Col 3: LAN Match Flow
	int ly3 = 170;

	knifeRoundBtn.SetNameAndStatus( "Knife Round (Pick Sides)", "Start an esports Knife Round — winner picks CT or T!" );
	knifeRoundBtn.SetRect( c3, ly3, w, 42 ); ly3 += 54;
	knifeRoundBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( knifeRoundBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; mp_freezetime 2; mp_buytime 0\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "sv_restart 1; say \"[VORTEX] KNIFE ROUND! Winner picks side!\"\n", true );
	} );

	liveMatchBtn.SetNameAndStatus( "LIVE! Start Match (MR15)", "Reset scores, $16,000 start money, unlocked teams!" );
	liveMatchBtn.SetRect( c3, ly3, w, 42 ); ly3 += 60;
	liveMatchBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( liveMatchBtn.onReleased, {
		((CMenuCommandPanel*)pExtra)->ExecCmd( "cl_chaos_mode 0; sys_timescale 1; sv_gravity 800; sv_friction 4; sv_stopspeed 75; sv_accelerate 5; sv_autobunnyhopping 0\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_autoteambalance 0; mp_limitteams 0; mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"usp\"; mp_t_default_weapons_secondary \"glock18\"\n" );
		((CMenuCommandPanel*)pExtra)->ExecCmd( "mp_buytime 0.5; mp_startmoney 16000; mp_freezetime 3; mp_roundtime 1.75; mp_maxrounds 30; sv_restart 1; say \"[VORTEX] MATCH IS LIVE! ($16,000) GL & HF!\"\n", true );
	} );

	lanAnnounceChk.SetNameAndStatus( "LAN Chat Broadcasts", "Announce Knife kills, ACE, Nemesis & Revenge in chat!" );
	lanAnnounceChk.SetRect( c3, ly3, 24, 24 );
	lanAnnounceChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleLanAnnounce );

	// ================= TAB 3: HUD & TOOLS =================
	// Col 1: Performance & HUD
	int hy1 = 172;

	lowPcModeChk.SetNameAndStatus( "Low-PC Ultra FPS Mode", "Toggle extreme FPS boost for old PCs (decals/tracers/aniso off, VBO on)." );
	lowPcModeChk.SetRect( c1, hy1, 24, 24 ); hy1 += 44;
	lowPcModeChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleLowPcMode );

	perfOverlayChk.SetNameAndStatus( "Live Perf Overlay (FPS/ms)", "Toggle live FPS, Frame Time (ms) & Ping HUD overlay (cl_perf_overlay)." );
	perfOverlayChk.SetRect( c1, hy1, 24, 24 ); hy1 += 44;
	perfOverlayChk.onChanged = VoidCb( &CMenuCommandPanel::TogglePerfOverlay );

	kdOverlayChk.SetNameAndStatus( "Live K/D & HS% Counter", "Toggle live Kill/Death ratio & Headshot % HUD overlay (cl_kd_overlay)." );
	kdOverlayChk.SetRect( c1, hy1, 24, 24 ); hy1 += 44;
	kdOverlayChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleKdOverlay );

	killBannerChk.SetNameAndStatus( "Kill Banner & Streak HUD", "Show animated CS2/Valorant kill banner & 5-pip streak bar." );
	killBannerChk.SetRect( c1, hy1, 24, 24 ); hy1 += 44;
	killBannerChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleKillBanner );

	damageRecapChk.SetNameAndStatus( "Combat & Damage Recap", "Show detailed Combat & Damage Recap card on death or round end." );
	damageRecapChk.SetRect( c1, hy1, 24, 24 );
	damageRecapChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleDamageRecap );

	// Col 2: Audio & Focus
	int hy2 = 172;

	clutchModeChk.SetNameAndStatus( "Clutch Focus Mode", "Mute radio, bot chatter & music so you only hear footsteps." );
	clutchModeChk.SetRect( c2, hy2, 24, 24 ); hy2 += 64;
	clutchModeChk.onChanged = VoidCb( &CMenuCommandPanel::ToggleClutchMode );

	static CStringArrayModel mvpModel( g_szMvpKits, 3 );
	mvpKitSpin.SetNameAndStatus( "MVP Round-Win Sound", "Choose sound kit played when your team wins a round." );
	mvpKitSpin.Setup( &mvpModel );
	mvpKitSpin.LinkCvar( "cl_mvp_sound", CMenuEditable::CVAR_VALUE );
	mvpKitSpin.onChanged = VoidCb( &CMenuCommandPanel::OnMvpKitChanged );
	mvpKitSpin.SetRect( c2, hy2, w, 32 );

	// Col 3: Demo Recorder
	int hy3 = 172;

	recDemoBtn.SetNameAndStatus( "Start Demo Recording", "Record match to cstrike/rv_*.dem with 0 FPS loss." );
	recDemoBtn.SetRect( c3, hy3, w, 42 ); hy3 += 54;
	recDemoBtn.onReleased = VoidCb( &CMenuCommandPanel::StartDemoRecord );

	stopDemoBtn.SetNameAndStatus( "Stop Demo Recording", "Finish & save the active demo recording (stop)." );
	stopDemoBtn.SetRect( c3, hy3, w, 42 );
	stopDemoBtn.onReleased = VoidCb( &CMenuCommandPanel::StopDemoRecord );

	// Shared Bottom Footer Action Bar
	skinsBtn.SetNameAndStatus( "Open Skin Changer", "Jump directly to weapon skins, knives, gloves, sleeves & agents." );
	skinsBtn.SetRect( c1, 636, w, 40 );
	skinsBtn.onReleased = UI_SkinChanger_Menu;

	xhairBtn.SetNameAndStatus( "Open Crosshair Studio", "Customize crosshair presets and live preview." );
	xhairBtn.SetRect( c2, 636, w, 40 );
	xhairBtn.onReleased = UI_Crosshair_Menu;

	closeBtn.SetNameAndStatus( "Close Menu  [H / INS / ESC]", "Return to the game." );
	closeBtn.SetRect( c3, 636, w, 40 );
	closeBtn.onReleased = VoidCb( &CMenuCommandPanel::ClosePanel );

	// Register Tab 0 items
	AddItem( addBotTBtn ); AddItem( addBotCTBtn ); AddItem( addBots4Btn );
	AddItem( match5v5Btn ); AddItem( kickBotsBtn ); AddItem( killBotsBtn ); AddItem( muteRadioBtn );
	AddItem( botStopChk ); AddItem( botKnivesChk ); AddItem( botDiffSpin );

	AddItem( restartBtn ); AddItem( moneyBtn ); AddItem( normalBtn );
	AddItem( autoBalanceChk ); AddItem( noTeamLimitChk ); AddItem( friendlyFireChk ); AddItem( allTalkChk );

	AddItem( mapDust2Btn ); AddItem( mapInfernoBtn ); AddItem( mapNukeBtn );
	AddItem( mapTrainBtn ); AddItem( mapAztecBtn ); AddItem( mapItalyBtn );

	// Register Tab 1 items
	AddItem( warmupBtn ); AddItem( giveWeaponsBtn ); AddItem( noclipBtn ); AddItem( godBtn );
	AddItem( infAmmoChk ); AddItem( infNadesChk ); AddItem( instantRespawnChk );
	AddItem( bhopSurfChk ); AddItem( lowGravChk ); AddItem( ffaDmChk ); AddItem( resetFunBtn );
	AddItem( chaosModeChk ); AddItem( chaosNextBtn );
	AddItem( rouletteChk ); AddItem( rouletteNextBtn );

	// Register Tab 2 items
	AddItem( duelAwpBtn ); AddItem( duelDeagleBtn ); AddItem( duelRifleBtn );
	AddItem( duelKnifeBhopBtn ); AddItem( duelChaosBtn );
	AddItem( gunGameBtn ); AddItem( hideSeekBtn ); AddItem( coop2v8Btn ); AddItem( gunGameChk );
	AddItem( knifeRoundBtn ); AddItem( liveMatchBtn ); AddItem( lanAnnounceChk );

	// Register Tab 3 items
	AddItem( lowPcModeChk ); AddItem( perfOverlayChk ); AddItem( kdOverlayChk );
	AddItem( killBannerChk ); AddItem( damageRecapChk );
	AddItem( clutchModeChk ); AddItem( mvpKitSpin );
	AddItem( recDemoBtn ); AddItem( stopDemoBtn );

	// Register Footer items
	AddItem( skinsBtn ); AddItem( xhairBtn ); AddItem( closeBtn );
	SwitchTab( 0 );
}

void CMenuCommandPanel::ApplyLanguage()
{
	bool tr = ( EngFuncs::GetCvarFloat( "cl_lang" ) >= 0.5f );
	banner.szName = tr ? "HIZLI KOMUT MENUSU  [H / INS]" : "QUICK COMMAND MENU  [H / INS]";

	tabBtns[0].SetNameAndStatus( tr ? "MAC & BOTLAR" : "MATCH & BOTS",
		tr ? "Bot yonetimi, sunucu kurallari ve hizli haritalar." : "Bot management, server match rules & quick maps." );
	tabBtns[1].SetNameAndStatus( tr ? "ANTRENMAN / FUN" : "PRACTICE & FUN",
		tr ? "Aim isinma, hileler, Auto-Bhop, FFA DM ve Kaos Raundu." : "Aim warmup, sandbox cheats, Auto-Bhop, FFA DM & Chaos Mode." );
	tabBtns[2].SetNameAndStatus( tr ? "LAN & 1v1" : "LAN & 1v1",
		tr ? "Botsuz 1v1 duellolar, Saklambac, CO-OP 2v8 ve LAN maci." : "Bot-free 1v1 duels, Hide & Seek, CO-OP 2v8 & LAN match flow." );
	tabBtns[3].SetNameAndStatus( tr ? "HUD & ARACLAR" : "HUD & TOOLS",
		tr ? "FPS optimizasyonu, HUD sayaclari, Clutch Odak, MVP ve Demo." : "FPS boost, Perf/KD overlays, Clutch Focus, MVP sound & Demo." );
	langBtn.SetNameAndStatus( tr ? "DIL: TR" : "LANG: EN",
		tr ? "Oyun dilini Ingilizce / Turkce olarak degistir." : "Switch game language between English and Turkish." );

	// Tab 0
	addBotTBtn.SetNameAndStatus(     tr ? "+1 Bot (Terorist)"      : "+1 Bot (Terrorist)",     "bot_add_t" );
	addBotCTBtn.SetNameAndStatus(    tr ? "+1 Bot (Anti-Terorist)" : "+1 Bot (Counter-T)",     "bot_add_ct" );
	addBots4Btn.SetNameAndStatus(    tr ? "+4 Bot (Karisik)"       : "+4 Bots (Mixed)",        "bot_add x4" );
	match5v5Btn.SetNameAndStatus(    tr ? "5v5 Mac (9 Bot)"        : "5v5 Match (9 Bots)",     "bot_quota 9" );
	kickBotsBtn.SetNameAndStatus(    tr ? "Tum Botlari At"         : "Kick All Bots",          "bot_kick" );
	killBotsBtn.SetNameAndStatus(    tr ? "Tum Botlari Oldur"      : "Kill All Bots",          "bot_kill" );
	muteRadioBtn.SetNameAndStatus(   tr ? "Bot Telsizini Sustur"   : "Mute Bot Radio",         "bot_chatter off" );
	botStopChk.SetNameAndStatus(     tr ? "Botlari Dondur"         : "Freeze / Stop Bots",     "bot_stop" );
	botKnivesChk.SetNameAndStatus(   tr ? "Botlar Sadece Bicak"    : "Knives Only Bots",       "bot_knives_only" );
	botDiffSpin.SetNameAndStatus(    tr ? "Bot Zorlugu"            : "Bot Difficulty",         "bot_difficulty" );

	restartBtn.SetNameAndStatus(     tr ? "Raundu Yenile (1s)"     : "Restart Round (1s)",     "sv_restart 1" );
	moneyBtn.SetNameAndStatus(       tr ? "$16,000 Para Ver"       : "Give $16,000 Cash",      "impulse 101" );
	normalBtn.SetNameAndStatus(      tr ? "Standart Mac Kurallari" : "Standard Match Rules",   tr ? "Normal mac kurallarina don." : "Restore standard match rules." );
	autoBalanceChk.SetNameAndStatus( tr ? "Otomatik Takim Dengele" : "Auto Team Balance",      "mp_autoteambalance" );
	noTeamLimitChk.SetNameAndStatus( tr ? "Takim Limiti Kaldir"    : "Unlock Teams (1v10)",    "mp_limitteams 0" );
	friendlyFireChk.SetNameAndStatus(tr ? "Dost Atesi (Friendly Fire)" : "Friendly Fire",      "mp_friendlyfire" );
	allTalkChk.SetNameAndStatus(     tr ? "All-Talk Mikrofon"      : "All-Talk Voice",         "sv_alltalk" );

	// Tab 1
	warmupBtn.SetNameAndStatus(         tr ? "Aim Antrenman Isinma"      : "Aim Practice Warmup",       tr ? "9dk raund, $16000, sinirsiz mermi." : "9m round, $16000, infinite ammo." );
	giveWeaponsBtn.SetNameAndStatus(    tr ? "AK47 + AWP + Deagle Ver"   : "Give AK47 + AWP + Deagle",  "give weapons" );
	noclipBtn.SetNameAndStatus(         tr ? "Ucus Modu (Noclip)"        : "Toggle Noclip (Fly)",       "noclip" );
	godBtn.SetNameAndStatus(            tr ? "Olumsuzluk (God Mode)"     : "Toggle God Mode",           "god" );
	infAmmoChk.SetNameAndStatus(        tr ? "Sinirsiz Mermi"            : "Infinite Ammo",             "mp_infinite_ammo 2" );
	infNadesChk.SetNameAndStatus(       tr ? "Sinirsiz Bomba"            : "Infinite Grenades",         "mp_infinite_grenades 1" );
	instantRespawnChk.SetNameAndStatus( tr ? "Aninda Dogma (Respawn)"    : "Instant Respawn",           "mp_forcerespawn 1" );
	bhopSurfChk.SetNameAndStatus(       tr ? "Auto-Bhop & Surf (AA 100)" : "Auto-Bhop & Surf (AA 100)", "sv_autobunnyhopping 1" );
	lowGravChk.SetNameAndStatus(        tr ? "Dusuk Yercekimi (200)"     : "Low Gravity Mode (200)",    "sv_gravity 200" );
	ffaDmChk.SetNameAndStatus(          tr ? "Herkes Tek (FFA DM)"       : "FFA Deathmatch Mode",       "mp_freeforall 1" );
	resetFunBtn.SetNameAndStatus(       tr ? "Tum Fun Modlarini Sifirla" : "Reset All Fun Modes",       tr ? "Tum eglence ve kaos ayarlarini kapat." : "Restore all normal physics & match rules." );
	chaosModeChk.SetNameAndStatus(      tr ? "Kaos Raundu Modu (Rastgele)" : "Chaos Round Mode (Random)", tr ? "Her raund rastgele cilgin kural gelir! [ALT: Bilgi]" : "Every round activates a random crazy rule! [ALT: Info]" );
	chaosNextBtn.SetNameAndStatus(      tr ? "Yeni Kaos Kurali Cevir"    : "Roll Next Chaos Rule Now",  tr ? "Hemen yeni rastgele Kaos kurali uygula!" : "Trigger a new random Chaos Round rule immediately!" );
	rouletteChk.SetNameAndStatus(       tr ? "Silah Ruleti (Rastgele Silah)" : "Weapon Roulette (Random Gun)", tr ? "Normal fizik, her raund herkese rastgele silah!" : "Normal physics, random weapon every round!" );
	rouletteNextBtn.SetNameAndStatus(   tr ? "Yeni Rulet Silahi Cevir"   : "Spin New Roulette Weapon",  tr ? "Hemen yeni rastgele silah cevir!" : "Roll a fresh random weapon immediately!" );

	// Tab 2
	duelAwpBtn.SetNameAndStatus(       tr ? "1v1 AWP Duellosu (Botsuz)"    : "1v1 AWP Duel (No Bots)",        tr ? "Botlari atar, ikinize de sadece AWP + Bicak verir." : "Kick bots, pure AWP + Knife only for both players!" );
	duelDeagleBtn.SetNameAndStatus(    tr ? "1v1 Deagle Duellosu (Botsuz)" : "1v1 Deagle Duel (No Bots)",     tr ? "Botlari atar, ikinize de sadece Deagle verir." : "Kick bots, pure Deagle + Knife only for both players!" );
	duelRifleBtn.SetNameAndStatus(     tr ? "1v1 Tufek ($16,000, Botsuz)"  : "1v1 Rifle ($16,000, No Bots)",  tr ? "Botlari atar, $16,000 ile normal satin alma acar." : "Kick bots, $16,000 & normal buying for 1v1!" );
	duelKnifeBhopBtn.SetNameAndStatus( tr ? "1v1 Bicak + Bhop (Botsuz)"    : "1v1 Knife + Bhop (No Bots)",    tr ? "Botlari atar, Sadece Bicak + Auto-Bhop acar." : "Kick bots, Knives Only + Auto-Bhop!" );
	duelChaosBtn.SetNameAndStatus(     tr ? "1v1 Kaos Duellosu (Botsuz)"   : "1v1 Chaos Duel (No Bots)",      tr ? "Botlari atar, her raund rastgele Kaos kurali acar." : "Kick bots & enable Chaos Round Mode for 1v1!" );
	gunGameBtn.SetNameAndStatus(       tr ? "Silah Yarisi (12 Seviye)"     : "Gun Game (12-Weapon Ladder)",   tr ? "Her kill silah atlatir! Son Altin Bicak kill'i kazandirir!" : "Every kill upgrades your weapon! Final Golden Knife kill wins!" );
	hideSeekBtn.SetNameAndStatus(      tr ? "Saklambac Modu (Hide & Seek)" : "Hide & Seek LAN Mode",          tr ? "Sadece bicak, el feneri, bhop ve hafif yercekimi!" : "Knives only, flashlight ON, Bhop & light gravity!" );
	coop2v8Btn.SetNameAndStatus(       tr ? "CO-OP: 2v8 Botlara Karsi"     : "CO-OP: 2v8 vs Expert Bots",     tr ? "Ikiniz de CT gecin — karsiya 8 Expert T botu!" : "Both friends join CT against 8 Expert Terrorist bots!" );
	gunGameChk.SetNameAndStatus(       tr ? "Silah Yarisi Modu Aktif"      : "Gun Game Mode Active",          "cl_gungame" );
	knifeRoundBtn.SetNameAndStatus(    tr ? "Bicak Raundu (Taraf Sec)"     : "Knife Round (Pick Sides)",      tr ? "E-spor Bicak Raundu baslatir — kazanan taraf secer!" : "Start an esports Knife Round — winner picks side!" );
	liveMatchBtn.SetNameAndStatus(     tr ? "LIVE! Maci Baslat (MR15)"     : "LIVE! Start Match (MR15)",      tr ? "Skoru sifirlar, $16,000 para ve limitsiz takim!" : "Reset scores, $16,000 start money & unlocked teams!" );
	lanAnnounceChk.SetNameAndStatus(   tr ? "LAN Sohbet Duyurulari"        : "LAN Chat Broadcasts",           tr ? "Bicak kill, ACE, Bas Dusman ve Intikam sohbete yazilir." : "Announce Knife kills, ACE, Nemesis & Revenge in chat!" );

	// Tab 3
	lowPcModeChk.SetNameAndStatus(   tr ? "Eski PC Ultra FPS Modu" : "Low-PC Ultra FPS Mode",      tr ? "Eski PC icin maksimum FPS optimizasyonu." : "Extreme FPS boost for older PCs." );
	perfOverlayChk.SetNameAndStatus( tr ? "Canli FPS / ms / Ping"  : "Live Perf Overlay (FPS/ms)", "cl_perf_overlay" );
	kdOverlayChk.SetNameAndStatus(   tr ? "Canli K/D & HS% Sayaci" : "Live K/D & HS% Counter",     "cl_kd_overlay" );
	killBannerChk.SetNameAndStatus(  tr ? "Kill Banner & Seri HUD" : "Kill Banner & Streak HUD",   "cl_killstreak_hud" );
	damageRecapChk.SetNameAndStatus( tr ? "Catisma & Hasar Ozeti"  : "Combat & Damage Recap",      "cl_damage_log" );
	clutchModeChk.SetNameAndStatus(  tr ? "Clutch Odak Modu"       : "Clutch Focus Mode",          tr ? "Telsiz ve muzigi sustur, sadece ayak sesi duy." : "Mute radio & music so you only hear footsteps." );
	mvpKitSpin.SetNameAndStatus(     tr ? "MVP Raund Sesi"         : "MVP Round-Win Sound",        "cl_mvp_sound" );
	recDemoBtn.SetNameAndStatus(     tr ? "Demo Kaydini Baslat"    : "Start Demo Recording",       tr ? "0 FPS kaybi ile maci kaydet." : "Record match with 0 FPS loss." );
	stopDemoBtn.SetNameAndStatus(    tr ? "Demo Kaydini Durdur"    : "Stop Demo Recording",        "stop" );

	// Footer
	skinsBtn.SetNameAndStatus( tr ? "Skin & Ajan Degistirici" : "Open Skin Changer",          tr ? "Silah, bicak, eldiven, kol ve ajan sec." : "Weapon skins, knives, gloves, sleeves & agents." );
	xhairBtn.SetNameAndStatus( tr ? "Crosshair Studyosu"      : "Open Crosshair Studio",      tr ? "Nisangah ayarlari ve canli onizleme." : "Customize crosshair presets and live preview." );
	closeBtn.SetNameAndStatus( tr ? "Menuyu Kapat  [H / ESC]" : "Close Menu  [H / INS / ESC]", tr ? "Oyuna geri don." : "Return to the game." );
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
	friendlyFireChk.bChecked = ( EngFuncs::GetCvarFloat( "mp_friendlyfire" ) != 0.0f );
	allTalkChk.bChecked     = ( EngFuncs::GetCvarFloat( "sv_alltalk" ) != 0.0f );

	infAmmoChk.bChecked        = ( EngFuncs::GetCvarFloat( "mp_infinite_ammo" ) != 0.0f || EngFuncs::GetCvarFloat( "sv_infinite_ammo" ) != 0.0f );
	infNadesChk.bChecked       = ( EngFuncs::GetCvarFloat( "mp_infinite_grenades" ) != 0.0f );
	instantRespawnChk.bChecked = ( EngFuncs::GetCvarFloat( "mp_forcerespawn" ) != 0.0f );
	bhopSurfChk.bChecked       = ( EngFuncs::GetCvarFloat( "sv_autobunnyhopping" ) != 0.0f );
	lowGravChk.bChecked        = ( EngFuncs::GetCvarFloat( "sv_gravity" ) < 400.0f );
	ffaDmChk.bChecked          = ( EngFuncs::GetCvarFloat( "mp_freeforall" ) != 0.0f );
	chaosModeChk.bChecked      = ( EngFuncs::GetCvarFloat( "cl_chaos_mode" ) != 0.0f );
	rouletteChk.bChecked       = ( EngFuncs::GetCvarFloat( "cl_weapon_roulette" ) != 0.0f );

	lanAnnounceChk.bChecked = ( EngFuncs::GetCvarFloat( "cl_lan_announce" ) != 0.0f );
	gunGameChk.bChecked     = ( EngFuncs::GetCvarFloat( "cl_gungame" ) != 0.0f );

	lowPcModeChk.bChecked   = ( EngFuncs::GetCvarFloat( "r_decals" ) <= 0.0f && EngFuncs::GetCvarFloat( "gl_anisotropy" ) <= 0.0f );
	perfOverlayChk.bChecked = ( EngFuncs::GetCvarFloat( "cl_perf_overlay" ) != 0.0f );
	kdOverlayChk.bChecked   = ( EngFuncs::GetCvarFloat( "cl_kd_overlay" ) != 0.0f );
	killBannerChk.bChecked  = ( EngFuncs::GetCvarFloat( "cl_killstreak_hud" ) != 0.0f );
	damageRecapChk.bChecked = ( EngFuncs::GetCvarFloat( "cl_damage_log" ) != 0.0f );
	clutchModeChk.bChecked  = ( EngFuncs::GetCvarFloat( "cl_clutch_mode" ) != 0.0f );
	mvpKitSpin.UpdateEditable();

	ApplyLanguage();
	SwitchTab( curTab );
}

ADD_MENU( menu_cmdpanel, CMenuCommandPanel, UI_CommandPanel_Menu );
