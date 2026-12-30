/*
Clean 3-Tab Gameplay & HUD Menu (by rushVORTEX)
Tab 0: WEAPON & ANIMS   (viewmodel offsets, bob, inspect/knife spin, smooth anims, strafe tilt)
Tab 1: HUD & VISUALS    (Pro HUD, scoreboard, dark flash, tracers, sounds, damage log, presets)
Tab 2: PRACTICE & BUY   (Aim warmup preset, normal match reset, bots, F1/F2/F3 fast buy binds)
*/

#include "Framework.h"
#include "PicButton.h"
#include "CheckBox.h"
#include "Slider.h"

class CMenuGameplay : public CMenuFramework
{
public:
	CMenuGameplay() : CMenuFramework( "CMenuGameplay" ), curTab( 0 ) { }

private:
	void _Init() override;
	void _VidInit() override;
	void SaveAndPopMenu() override;
	void SwitchTab( int tab );
	void ResetViewmodel();
	void BindKeys();
	void ApplyVisualPreset( int preset );
	void ExecCmdFeedback( const char *cmd );

	int curTab;

	// Tab strip
	CMenuPicButton tabBtns[3];

	// Tab 0: Weapon & Anims
	CMenuSlider    vmOffsetX;
	CMenuSlider    vmOffsetY;
	CMenuSlider    vmOffsetZ;
	CMenuSlider    vmBobScale;
	CMenuSlider    fovSlider;
	CMenuCheckBox  rightHand;
	CMenuCheckBox  inspectEnable;
	CMenuCheckBox  smoothAnims;
	CMenuCheckBox  strafeTilt;
	CMenuPicButton bindBtn;
	CMenuPicButton resetVmBtn;

	// Tab 1: HUD & Visuals
	CMenuCheckBox  modernHud;
	CMenuCheckBox  modernScoreboard;
	CMenuCheckBox  hitmarker;
	CMenuCheckBox  killFlash;
	CMenuCheckBox  killStreak;
	CMenuCheckBox  damageLog;
	CMenuCheckBox  instantConsole;
	CMenuCheckBox  modernKillfeed;
	CMenuCheckBox  modernDamage;

	CMenuCheckBox  proSounds;
	CMenuCheckBox  darkFlash;
	CMenuCheckBox  tracers;
	CMenuCheckBox  modernScope;
	CMenuCheckBox  scopeDot;
	CMenuCheckBox  speedometer;
	CMenuCheckBox  keystrokes;
	CMenuCheckBox  hudStats;
	CMenuCheckBox  c4Timer;

	CMenuPicButton visClassicBtn;
	CMenuPicButton visVividBtn;
	CMenuPicButton visDarkBtn;

	// Tab 2: Practice & Fast Buy
	CMenuPicButton practiceBtn;
	CMenuPicButton normalMatchBtn;
	CMenuPicButton addBotsBtn;
	CMenuPicButton kickBotsBtn;

	CMenuPicButton buyF1Btn;
	CMenuPicButton buyF2Btn;
	CMenuPicButton buyF3Btn;
	CMenuPicButton buyAllBtn;

	CMenuPicButton doneBtn;
};

void CMenuGameplay::ExecCmdFeedback( const char *cmd )
{
	EngFuncs::ClientCmd( false, cmd );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuGameplay::ApplyVisualPreset( int preset )
{
	if( preset == 0 )
	{
		EngFuncs::CvarSetValue( "gamma", 2.5f );
		EngFuncs::CvarSetValue( "brightness", 1.0f );
	}
	else if( preset == 1 )
	{
		EngFuncs::CvarSetValue( "gamma", 3.0f );
		EngFuncs::CvarSetValue( "brightness", 2.0f );
	}
	else
	{
		EngFuncs::CvarSetValue( "gamma", 2.1f );
		EngFuncs::CvarSetValue( "brightness", 0.5f );
	}
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuGameplay::ResetViewmodel()
{
	EngFuncs::CvarSetValue( "viewmodel_offset_x", 0.0f );
	EngFuncs::CvarSetValue( "viewmodel_offset_y", 0.0f );
	EngFuncs::CvarSetValue( "viewmodel_offset_z", 0.0f );
	EngFuncs::CvarSetValue( "viewmodel_bob_scale", 1.0f );
	vmOffsetX.UpdateCvar( true );
	vmOffsetY.UpdateCvar( true );
	vmOffsetZ.UpdateCvar( true );
	vmBobScale.UpdateCvar( true );
	fovSlider.UpdateCvar( true );
	EngFuncs::ClientCmd( false, "host_writeconfig\n" );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuGameplay::BindKeys()
{
	ExecCmdFeedback( "bind f inspect_weapon; bind v toggle_hand\n" );
}

void CMenuGameplay::SwitchTab( int tab )
{
	curTab = tab;
	bool t0 = ( tab == 0 );
	bool t1 = ( tab == 1 );
	bool t2 = ( tab == 2 );

	for( int i = 0; i < 3; i++ )
		tabBtns[i].bSelected = ( i == tab );

	vmOffsetX.SetVisibility( t0 );
	vmOffsetY.SetVisibility( t0 );
	vmOffsetZ.SetVisibility( t0 );
	vmBobScale.SetVisibility( t0 );
	fovSlider.SetVisibility( t0 );
	rightHand.SetVisibility( t0 );
	inspectEnable.SetVisibility( t0 );
	smoothAnims.SetVisibility( t0 );
	strafeTilt.SetVisibility( t0 );
	bindBtn.SetVisibility( t0 );
	resetVmBtn.SetVisibility( t0 );

	modernHud.SetVisibility( t1 );
	modernScoreboard.SetVisibility( t1 );
	hitmarker.SetVisibility( t1 );
	killFlash.SetVisibility( t1 );
	killStreak.SetVisibility( t1 );
	damageLog.SetVisibility( t1 );
	instantConsole.SetVisibility( t1 );
	modernKillfeed.SetVisibility( t1 );
	modernDamage.SetVisibility( t1 );
	proSounds.SetVisibility( t1 );
	darkFlash.SetVisibility( t1 );
	tracers.SetVisibility( t1 );
	modernScope.SetVisibility( t1 );
	scopeDot.SetVisibility( t1 );
	speedometer.SetVisibility( t1 );
	keystrokes.SetVisibility( t1 );
	hudStats.SetVisibility( t1 );
	c4Timer.SetVisibility( t1 );
	visClassicBtn.SetVisibility( t1 );
	visVividBtn.SetVisibility( t1 );
	visDarkBtn.SetVisibility( t1 );

	practiceBtn.SetVisibility( t2 );
	normalMatchBtn.SetVisibility( t2 );
	addBotsBtn.SetVisibility( t2 );
	kickBotsBtn.SetVisibility( t2 );
	buyF1Btn.SetVisibility( t2 );
	buyF2Btn.SetVisibility( t2 );
	buyF3Btn.SetVisibility( t2 );
	buyAllBtn.SetVisibility( t2 );
}

void CMenuGameplay::SaveAndPopMenu()
{
	vmOffsetX.WriteCvar();
	vmOffsetY.WriteCvar();
	vmOffsetZ.WriteCvar();
	vmBobScale.WriteCvar();
	fovSlider.WriteCvar();
	rightHand.WriteCvar();
	inspectEnable.WriteCvar();
	smoothAnims.WriteCvar();
	strafeTilt.WriteCvar();

	modernHud.WriteCvar();
	modernScoreboard.WriteCvar();
	hitmarker.WriteCvar();
	killFlash.WriteCvar();
	killStreak.WriteCvar();
	damageLog.WriteCvar();
	instantConsole.WriteCvar();
	modernKillfeed.WriteCvar();
	modernDamage.WriteCvar();
	EngFuncs::CvarSetString( "cl_clutch_hud", modernDamage.bChecked ? "1" : "0" );
	EngFuncs::CvarSetString( "scr_conspeed", instantConsole.bChecked ? "99999" : "600" );

	proSounds.WriteCvar();
	darkFlash.WriteCvar();
	tracers.WriteCvar();
	modernScope.WriteCvar();
	scopeDot.WriteCvar();
	speedometer.WriteCvar();
	keystrokes.WriteCvar();
	hudStats.WriteCvar();
	c4Timer.WriteCvar();

	CMenuFramework::SaveAndPopMenu();
}

void CMenuGameplay::_Init()
{
	banner.szName = "GAMEPLAY & HUD";
	banner.SetRect( 56, 28, 700, 56 );
	AddItem( banner );

	// Clean 3-tab strip
	tabBtns[0].SetNameAndStatus( "WEAPON & ANIMS", "Viewmodel position, knife spin, smooth equip & strafe tilt." );
	tabBtns[0].SetRect( 56, 96, 240, 36 );
	tabBtns[0].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[0].onReleased, { ((CMenuGameplay*)pExtra)->SwitchTab( 0 ); } );
	AddItem( tabBtns[0] );

	tabBtns[1].SetNameAndStatus( "HUD & VISUALS", "Pro HUD, scoreboard, dark flash, tracers, sounds & brightness." );
	tabBtns[1].SetRect( 308, 96, 240, 36 );
	tabBtns[1].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[1].onReleased, { ((CMenuGameplay*)pExtra)->SwitchTab( 1 ); } );
	AddItem( tabBtns[1] );

	tabBtns[2].SetNameAndStatus( "PRACTICE & BUY", "Aim warmup mode, bots and F1/F2/F3 fast buy loadouts." );
	tabBtns[2].SetRect( 560, 96, 240, 36 );
	tabBtns[2].onReleased.pExtra = this;
	SET_EVENT_MULTI( tabBtns[2].onReleased, { ((CMenuGameplay*)pExtra)->SwitchTab( 2 ); } );
	AddItem( tabBtns[2] );

	// --- TAB 0: WEAPON & ANIMS ---
	int c1 = 56, y = 180;
	const int sw = 350;

	vmOffsetX.szName = "Offset X (Left / Right)";
	vmOffsetX.Setup( -3.0f, 3.0f, 0.25f );
	vmOffsetX.LinkCvar( "viewmodel_offset_x" );
	vmOffsetX.bUpdateImmediately = true;
	vmOffsetX.SetRect( c1, y, sw, 22 ); y += 72;

	vmOffsetY.szName = "Offset Y (Back / Fwd)";
	vmOffsetY.Setup( -3.0f, 3.0f, 0.25f );
	vmOffsetY.LinkCvar( "viewmodel_offset_y" );
	vmOffsetY.bUpdateImmediately = true;
	vmOffsetY.SetRect( c1, y, sw, 22 ); y += 72;

	vmOffsetZ.szName = "Offset Z (Down / Up)";
	vmOffsetZ.Setup( -3.0f, 3.0f, 0.25f );
	vmOffsetZ.LinkCvar( "viewmodel_offset_z" );
	vmOffsetZ.bUpdateImmediately = true;
	vmOffsetZ.SetRect( c1, y, sw, 22 ); y += 72;

	vmBobScale.szName = "Viewmodel Bob Scale";
	vmBobScale.Setup( 0.0f, 1.5f, 0.1f );
	vmBobScale.LinkCvar( "viewmodel_bob_scale" );
	vmBobScale.bUpdateImmediately = true;
	vmBobScale.SetRect( c1, y, sw, 22 ); y += 72;

	fovSlider.SetNameAndStatus( "Field of View (FOV)", "Wider camera FOV between 90 and 110 degrees (default_fov)." );
	fovSlider.Setup( 90.0f, 110.0f, 1.0f );
	fovSlider.LinkCvar( "default_fov" );
	fovSlider.bUpdateImmediately = true;
	fovSlider.SetRect( c1, y, sw, 22 );

	int r0 = 460, ry = 172;
	rightHand.SetNameAndStatus( "Right-Handed Weapons", "Toggle right or left hand (cl_righthand)." );
	rightHand.LinkCvar( "cl_righthand" );
	rightHand.SetRect( r0, ry, 24, 24 ); ry += 46;

	inspectEnable.SetNameAndStatus( "Inspect / 360 Knife Spin (F)", "Inspect weapons or spin knife with F." );
	inspectEnable.LinkCvar( "cl_inspect_enable" );
	inspectEnable.SetRect( r0, ry, 24, 24 ); ry += 46;

	smoothAnims.SetNameAndStatus( "Smooth Equip & Landing Anims", "Fluid draw settle and jump landing dip." );
	smoothAnims.LinkCvar( "cl_smooth_anims" );
	smoothAnims.SetRect( r0, ry, 24, 24 ); ry += 46;

	strafeTilt.SetNameAndStatus( "Weapon Strafe Tilt", "Subtle inertia roll when strafing A/D." );
	strafeTilt.LinkCvar( "cl_strafe_tilt" );
	strafeTilt.SetRect( r0, ry, 24, 24 ); ry += 62;

	bindBtn.SetNameAndStatus( "Bind F=Inspect / V=Hand", "Assign F to inspect/spin and V to hand swap." );
	bindBtn.SetRect( r0, ry, 340, 40 );
	bindBtn.onReleased = VoidCb( &CMenuGameplay::BindKeys ); ry += 52;

	resetVmBtn.SetNameAndStatus( "Reset Viewmodel", "Restore default offsets and bob scale." );
	resetVmBtn.SetRect( r0, ry, 340, 40 );
	resetVmBtn.onReleased = VoidCb( &CMenuGameplay::ResetViewmodel );

	// --- TAB 1: HUD & VISUALS ---
	int h1 = 56, hy = 158;
	const int hStep = 38;

	modernHud.SetNameAndStatus( "Pro Vector HUD (CS2 Style)", "Modern Vitals, Ammo, Money & Match Header." );
	modernHud.LinkCvar( "cl_modern_hud" );
	modernHud.SetRect( h1, hy, 24, 24 ); hy += hStep;

	modernScoreboard.SetNameAndStatus( "Modern TAB Scoreboard", "Obsidian glass scoreboard with team bars." );
	modernScoreboard.LinkCvar( "cl_modern_scoreboard" );
	modernScoreboard.SetRect( h1, hy, 24, 24 ); hy += hStep;

	hitmarker.SetNameAndStatus( "Kill / Headshot Hitmarker", "Crisp X hitmarker around crosshair on kills." );
	hitmarker.LinkCvar( "cl_hitmarker" );
	hitmarker.SetRect( h1, hy, 24, 24 ); hy += hStep;

	killFlash.SetNameAndStatus( "Kill Edge Flash", "Subtle gold/red edge glow on kills." );
	killFlash.LinkCvar( "cl_kill_flash" );
	killFlash.SetRect( h1, hy, 24, 24 ); hy += hStep;

	killStreak.SetNameAndStatus( "Kill Streak Banner", "DOUBLE, TRIPLE, QUADRA and ACE banners." );
	killStreak.LinkCvar( "cl_killstreak_hud" );
	killStreak.SetRect( h1, hy, 24, 24 ); hy += hStep;

	damageLog.SetNameAndStatus( "Damage Summary on Death", "Round kills, HS and damage taken card." );
	damageLog.LinkCvar( "cl_damage_log" );
	damageLog.SetRect( h1, hy, 24, 24 ); hy += hStep;

	instantConsole.SetNameAndStatus( "Instant Console (No Slide)", "Open & close console immediately." );
	instantConsole.LinkCvar( "cl_instant_console" );
	instantConsole.SetRect( h1, hy, 24, 24 ); hy += hStep;

	modernKillfeed.SetNameAndStatus( "Modern CS2 Killfeed", "Sleek dark glass killfeed with HS highlight." );
	modernKillfeed.LinkCvar( "cl_modern_killfeed" );
	modernKillfeed.SetRect( h1, hy, 24, 24 ); hy += hStep;

	modernDamage.SetNameAndStatus( "Damage Arc & 1vX Clutch", "360 directional hit arc and 1vX clutch pill." );
	modernDamage.LinkCvar( "cl_modern_damage" );
	modernDamage.SetRect( h1, hy, 24, 24 );

	int h2 = 460, hy2 = 158;
	proSounds.SetNameAndStatus( "Pro HS / Kill / ACE Sounds", "Metallic dink, kill tick and ACE chord." );
	proSounds.LinkCvar( "cl_pro_sounds" );
	proSounds.SetRect( h2, hy2, 24, 24 ); hy2 += hStep;

	darkFlash.SetNameAndStatus( "Dark Flashbang (Eye-Friendly)", "Soft obsidian dark fade instead of bright white." );
	darkFlash.LinkCvar( "cl_dark_flash" );
	darkFlash.SetRect( h2, hy2, 24, 24 ); hy2 += hStep;

	tracers.SetNameAndStatus( "Bullet Tracers", "Show crisp bullet tracer streaks." );
	tracers.LinkCvar( "cl_tracers" );
	tracers.SetRect( h2, hy2, 24, 24 ); hy2 += hStep;

	modernScope.SetNameAndStatus( "Modern Sniper Scope", "Thin 1px lines with rangefinder ticks." );
	modernScope.LinkCvar( "cl_modern_scope" );
	modernScope.SetRect( h2, hy2, 24, 24 ); hy2 += hStep;

	scopeDot.SetNameAndStatus( "Scope Center Red Dot", "Glowing red dot inside AWP/Scout scope." );
	scopeDot.LinkCvar( "cl_scope_dot" );
	scopeDot.SetRect( h2, hy2, 24, 24 ); hy2 += hStep;

	speedometer.SetNameAndStatus( "Bhop Speedometer (u/s)", "Live color-graded speed bar." );
	speedometer.LinkCvar( "cl_speedometer" );
	speedometer.SetRect( h2, hy2, 24, 24 ); hy2 += hStep;

	keystrokes.SetNameAndStatus( "Keystrokes (WASD + JMP)", "Live movement key overlay." );
	keystrokes.LinkCvar( "cl_keystrokes" );
	keystrokes.SetRect( h2, hy2, 24, 24 ); hy2 += hStep;

	hudStats.SetNameAndStatus( "Top FPS & Signature Bar", "Compact FPS counter below radar." );
	hudStats.LinkCvar( "cl_hud_stats" );
	hudStats.SetRect( h2, hy2, 24, 24 ); hy2 += hStep;

	c4Timer.SetNameAndStatus( "C4 Countdown Bar", "Animated bomb timer inside top header." );
	c4Timer.LinkCvar( "cl_c4_timer" );
	c4Timer.SetRect( h2, hy2, 24, 24 );

	// Visual gamma/brightness presets at bottom-left of Tab 1
	visClassicBtn.SetNameAndStatus( "Visual: Classic", "Balanced CS 1.6 brightness & gamma." );
	visClassicBtn.SetRect( 56, 524, 148, 36 );
	visClassicBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( visClassicBtn.onReleased, { ((CMenuGameplay*)pExtra)->ApplyVisualPreset( 0 ); } );

	visVividBtn.SetNameAndStatus( "Visual: Vivid", "Bright competitive visibility boost." );
	visVividBtn.SetRect( 214, 524, 148, 36 );
	visVividBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( visVividBtn.onReleased, { ((CMenuGameplay*)pExtra)->ApplyVisualPreset( 1 ); } );

	visDarkBtn.SetNameAndStatus( "Visual: Crisp Dark", "Higher contrast, deeper dark tones." );
	visDarkBtn.SetRect( 372, 524, 148, 36 );
	visDarkBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( visDarkBtn.onReleased, { ((CMenuGameplay*)pExtra)->ApplyVisualPreset( 2 ); } );

	// --- TAB 2: PRACTICE & FAST BUY ---
	int p1 = 56, py = 180;
	practiceBtn.SetNameAndStatus( "Start Aim Practice Warmup", "Infinite ammo, $16000, 9 min round, 0s freeze." );
	practiceBtn.SetRect( p1, py, 340, 44 );
	practiceBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( practiceBtn.onReleased, {
		((CMenuGameplay*)pExtra)->ExecCmdFeedback( "sv_cheats 1; mp_roundtime 9; mp_freezetime 0; mp_startmoney 16000; mp_buytime 99; sv_infinite_ammo 1; impulse 101; sv_restart 1\n" );
	});
	py += 58;

	normalMatchBtn.SetNameAndStatus( "Restore Standard Match", "Back to 1.75m round, $800, normal ammo & cheats off." );
	normalMatchBtn.SetRect( p1, py, 340, 44 );
	normalMatchBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( normalMatchBtn.onReleased, {
		((CMenuGameplay*)pExtra)->ExecCmdFeedback( "mp_roundtime 1.75; mp_freezetime 3; mp_startmoney 800; sv_infinite_ammo 0; sv_cheats 0; sv_restart 1\n" );
	});
	py += 72;

	addBotsBtn.SetNameAndStatus( "Add Bots (+4)", "Add 4 bots to the active local server." );
	addBotsBtn.SetRect( p1, py, 165, 40 );
	addBotsBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( addBotsBtn.onReleased, {
		((CMenuGameplay*)pExtra)->ExecCmdFeedback( "bot_add; bot_add; bot_add; bot_add\n" );
	});

	kickBotsBtn.SetNameAndStatus( "Kick All Bots", "Remove all bots from the server." );
	kickBotsBtn.SetRect( p1 + 175, py, 165, 40 );
	kickBotsBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( kickBotsBtn.onReleased, {
		((CMenuGameplay*)pExtra)->ExecCmdFeedback( "bot_kick\n" );
	});

	int p2 = 460, py2 = 180;
	buyF1Btn.SetNameAndStatus( "Bind F1 = Full Rifle Loadout", "AK47/M4A1 + Ammo + VestHelm + Defuser + Nades." );
	buyF1Btn.SetRect( p2, py2, 340, 44 );
	buyF1Btn.onReleased.pExtra = this;
	SET_EVENT_MULTI( buyF1Btn.onReleased, {
		((CMenuGameplay*)pExtra)->ExecCmdFeedback( "bind F1 \"ak47; m4a1; primammo; vesthelm; defuser; flash; hegren; sgren\"\n" );
	});
	py2 += 56;

	buyF2Btn.SetNameAndStatus( "Bind F2 = AWP + Deagle", "AWP + Deagle + Full Ammo + VestHelm + Flash." );
	buyF2Btn.SetRect( p2, py2, 340, 44 );
	buyF2Btn.onReleased.pExtra = this;
	SET_EVENT_MULTI( buyF2Btn.onReleased, {
		((CMenuGameplay*)pExtra)->ExecCmdFeedback( "bind F2 \"awp; primammo; deagle; secammo; vesthelm; defuser; flash\"\n" );
	});
	py2 += 56;

	buyF3Btn.SetNameAndStatus( "Bind F3 = Eco / Force Buy", "Deagle + Ammo + Vest + Flash." );
	buyF3Btn.SetRect( p2, py2, 340, 44 );
	buyF3Btn.onReleased.pExtra = this;
	SET_EVENT_MULTI( buyF3Btn.onReleased, {
		((CMenuGameplay*)pExtra)->ExecCmdFeedback( "bind F3 \"deagle; secammo; vest; flash\"\n" );
	});
	py2 += 68;

	buyAllBtn.SetNameAndStatus( "Bind All Fast Buy (F1-F3)", "Apply all three fast buy loadouts at once." );
	buyAllBtn.SetRect( p2, py2, 340, 44 );
	buyAllBtn.onReleased.pExtra = this;
	SET_EVENT_MULTI( buyAllBtn.onReleased, {
		((CMenuGameplay*)pExtra)->ExecCmdFeedback( "bind F1 \"ak47; m4a1; primammo; vesthelm; defuser; flash; hegren; sgren\"; bind F2 \"awp; primammo; deagle; secammo; vesthelm; defuser; flash\"; bind F3 \"deagle; secammo; vest; flash\"\n" );
	});

	doneBtn.SetNameAndStatus( "Save & Close", "Save all settings and return." );
	doneBtn.SetRect( 560, 616, 240, 44 );
	doneBtn.onReleased = VoidCb( &CMenuGameplay::SaveAndPopMenu );

	AddItem( vmOffsetX ); AddItem( vmOffsetY ); AddItem( vmOffsetZ ); AddItem( vmBobScale ); AddItem( fovSlider );
	AddItem( rightHand ); AddItem( inspectEnable ); AddItem( smoothAnims ); AddItem( strafeTilt );
	AddItem( bindBtn ); AddItem( resetVmBtn );

	AddItem( modernHud ); AddItem( modernScoreboard ); AddItem( hitmarker ); AddItem( killFlash );
	AddItem( killStreak ); AddItem( damageLog ); AddItem( instantConsole );
	AddItem( modernKillfeed ); AddItem( modernDamage );
	AddItem( proSounds ); AddItem( darkFlash ); AddItem( tracers ); AddItem( modernScope );
	AddItem( scopeDot ); AddItem( speedometer ); AddItem( keystrokes ); AddItem( hudStats ); AddItem( c4Timer );
	AddItem( visClassicBtn ); AddItem( visVividBtn ); AddItem( visDarkBtn );

	AddItem( practiceBtn ); AddItem( normalMatchBtn ); AddItem( addBotsBtn ); AddItem( kickBotsBtn );
	AddItem( buyF1Btn ); AddItem( buyF2Btn ); AddItem( buyF3Btn ); AddItem( buyAllBtn );

	AddItem( doneBtn );
	SwitchTab( 0 );
}

void CMenuGameplay::_VidInit()
{
	vmOffsetX.UpdateCvar( true );
	vmOffsetY.UpdateCvar( true );
	vmOffsetZ.UpdateCvar( true );
	vmBobScale.UpdateCvar( true );
	fovSlider.UpdateCvar( true );
	rightHand.UpdateEditable();
	inspectEnable.UpdateEditable();
	smoothAnims.UpdateEditable();
	strafeTilt.UpdateEditable();

	modernHud.UpdateEditable();
	modernScoreboard.UpdateEditable();
	hitmarker.UpdateEditable();
	killFlash.UpdateEditable();
	killStreak.UpdateEditable();
	damageLog.UpdateEditable();
	instantConsole.UpdateEditable();
	modernKillfeed.UpdateEditable();
	modernDamage.UpdateEditable();
	proSounds.UpdateEditable();
	darkFlash.UpdateEditable();
	tracers.UpdateEditable();
	modernScope.UpdateEditable();
	scopeDot.UpdateEditable();
	speedometer.UpdateEditable();
	keystrokes.UpdateEditable();
	hudStats.UpdateEditable();
	c4Timer.UpdateEditable();

	SwitchTab( curTab );
}

ADD_MENU( menu_gameplay, CMenuGameplay, UI_Gameplay_Menu );
