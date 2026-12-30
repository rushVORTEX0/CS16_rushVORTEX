#include "hud.h"
#include "cl_util.h"
#include "com_model.h"
#include "triangleapi.h"
#include "draw_util.h"
#include "kbutton.h"
#include "screenfade.h"
#include "tactical_hud.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
extern "C" __declspec(dllimport) short __stdcall GetAsyncKeyState( int vKey );
#endif

extern float g_flPlayerSpeed;
extern kbutton_t in_forward;
extern kbutton_t in_back;
extern kbutton_t in_moveleft;
extern kbutton_t in_moveright;
extern kbutton_t in_jump;
extern kbutton_t in_duck;

extern team_info_t g_TeamInfo[MAX_TEAMS + 1];
extern hud_player_info_t g_PlayerInfoList[MAX_PLAYERS + 1];
extern extra_player_info_t g_PlayerExtraInfo[MAX_PLAYERS + 1];

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static cvar_t *cl_hitmarker = NULL;
static cvar_t *cl_kill_flash = NULL;
static cvar_t *cl_killstreak_hud = NULL;
static cvar_t *cl_speedometer = NULL;
static cvar_t *cl_keystrokes = NULL;
static cvar_t *cl_hud_stats = NULL;
static cvar_t *cl_perf_overlay = NULL;
static cvar_t *cl_clutch_mode = NULL;
static cvar_t *cl_chaos_mode = NULL;
static cvar_t *cl_quick_mode = NULL;
static cvar_t *cl_gungame = NULL;
static cvar_t *cl_weapon_roulette = NULL;
static cvar_t *cl_lan_announce = NULL;
static cvar_t *cl_lang = NULL;
static cvar_t *cl_mvp_sound = NULL;

static inline bool HUD_IsTR( void )
{
	return ( cl_lang && cl_lang->value >= 0.5f );
}
#define HTR( en, tr ) ( HUD_IsTR() ? (tr) : (en) )
static cvar_t *cl_kd_overlay = NULL;
static cvar_t *cl_c4_timer = NULL;
static cvar_t *cl_c4_duration = NULL;
static cvar_t *cl_modern_hud = NULL;
static cvar_t *cl_instant_console = NULL;
static cvar_t *cl_dark_flash = NULL;
static cvar_t *cl_tracers = NULL;
static cvar_t *cl_pro_sounds = NULL;
static cvar_t *cl_damage_log = NULL;
static cvar_t *cl_modern_damage = NULL;
static cvar_t *cl_clutch_hud = NULL;
static cvar_t *cl_custom_sky = NULL;
static float   g_flLastInstantCon = -1.0f;
static char    g_szMapDefaultSky[64] = "";
static char    g_szAppliedSky[64] = "";
static bool    g_bSkyMapChanged = true;

struct DamageArcEntry
{
	float origin[3];
	bool  hasOrigin;
	float endTime;
	float duration;
	float intensity;
};

static const int MAX_DMG_ARCS = 6;
static DamageArcEntry g_DmgArcs[MAX_DMG_ARCS];

static bool  g_bInClutch = false;
static int   g_iClutchEnemies = 0;
static int   g_iClutchPeakEnemies = 0;
static float g_flClutchStart = -1.0f;

// --- Trickshot Detector & In-Match Medals State ---
static bool  g_bRoundFirstBloodDone = false;
static int   g_iPrevFOV = 90;
static float g_flLastScopeTime = -100.0f;
static float g_flLastJumpTime = -100.0f;

static char  g_szMedalTitle[64] = "";
static char  g_szMedalSub[96] = "";
static int   g_iMedalR = 250, g_iMedalG = 204, g_iMedalB = 21;
static float g_flMedalStart = -100.0f;
static float g_flMedalEnd = -1.0f;

// --- Weapon Roulette Mode State ---
struct RouletteWeapon
{
	const char *displayName;
	const char *cvarWeapon;
	const char *giveCmd;
	const char *modelSubstr;
	bool        isSecondary;
	int         r, g, b;
};

static const RouletteWeapon g_RouletteWeapons[] = {
	{ "AK-47",              "ak47",    "weapon_ak47",    "ak47",    false, 245, 166,  35 },
	{ "M4A1 CARBINE",       "m4a1",    "weapon_m4a1",    "m4a1",    false,  56, 189, 248 },
	{ "AWP SNIPER",         "awp",     "weapon_awp",     "awp",     false, 250, 204,  21 },
	{ "SCOUT SNIPER",       "scout",   "weapon_scout",   "scout",   false,  96, 165, 250 },
	{ "M249 MACHINE GUN",   "m249",    "weapon_m249",    "m249",    false, 239,  68,  68 },
	{ "XM1014 SHOTGUN",     "xm1014",  "weapon_xm1014",  "xm1014",  false, 251, 146,  60 },
	{ "P90 RUSH",           "p90",     "weapon_p90",     "p90",     false, 192, 132, 252 },
	{ "MP5 NAVY",           "mp5navy", "weapon_mp5navy", "mp5",     false,  52, 211, 153 },
	{ "AUG SCOPE",          "aug",     "weapon_aug",     "aug",     false, 163, 230,  53 },
	{ "SG-552 COMMANDO",    "sg552",   "weapon_sg552",   "sg552",   false, 248, 113, 113 },
	{ "DESERT EAGLE",       "deagle",  "weapon_deagle",  "deagle",  true,  245, 186,  45 },
	{ "DUAL ELITES",        "elite",   "weapon_elite",   "elite",   true,  232,  78, 182 },
};
static const int NUM_ROULETTE_WEAPONS = (int)( sizeof( g_RouletteWeapons ) / sizeof( g_RouletteWeapons[0] ) );
static bool  g_bRouletteWasEnabled = false;
static int   g_iRouletteWeapon = -1;
static float g_flRouletteBannerEnd = -1.0f;
static float g_flRouletteEnforceNext = -1.0f;
static float g_flLastRouletteRollTime = -100.0f;

static int  g_iRoundKills = 0;
static int  g_iRoundHeadshots = 0;
static int  g_iRoundDmgTaken = 0;
static int  g_iRoundArmorDmgTaken = 0;
static int  g_iRoundHitsTaken = 0;
static bool g_bShowDeathSummary = false;
static float g_flRoundEndRecapEnd = -1.0f;
static char g_szLastKiller[64] = "";
static char g_szLastWeapon[32] = "";
static bool g_bLastDeathHS = false;

struct RoundKillEntry
{
	char victim[48];
	char weapon[24];
	bool headshot;
	bool isKnife;
};
static const int MAX_ROUND_KILL_LOG = 12;
static RoundKillEntry g_RoundKillLog[MAX_ROUND_KILL_LOG];
static int g_iRoundKillLogCount = 0;

// Snapshot of previous round's combat recap kept visible through the 3s freeze time
static int  g_iPrevRecapKills = 0;
static int  g_iPrevRecapHS = 0;
static int  g_iPrevRecapDmg = 0;
static int  g_iPrevRecapArmor = 0;
static int  g_iPrevRecapHits = 0;
static bool g_bPrevRecapDead = false;
static char g_szPrevRecapKiller[64] = "";
static char g_szPrevRecapWeapon[32] = "";
static bool g_bPrevRecapDeathHS = false;
static RoundKillEntry g_PrevRecapLog[MAX_ROUND_KILL_LOG];
static int  g_iPrevRecapLogCount = 0;
static float g_flPrevRecapStart = -100.0f;
static float g_flPrevRecapEnd = -1.0f;

static float g_flHitmarkerEnd = -1.0f;
static bool  g_bHitmarkerHS = false;
static float g_flKillFlashEnd = -1.0f;

static int   g_iKillStreak = 0;
static float g_flKillStreakStart = -1.0f;
static float g_flKillStreakEnd = -1.0f;
static char  g_szKillBannerVictim[48] = "";
static char  g_szKillBannerWeapon[24] = "";
static bool  g_bKillBannerHS = false;
static bool  g_bKillBannerKnife = false;

static bool  g_bBombPlanted = false;
static float g_flBombPlantTime = 0.0f;
static float g_flBombTotalDuration = 45.0f;

static float g_flSmoothFPS = 60.0f;
static float g_flSmoothFrameMs = 16.6f;
static int   g_iPrevTScore = -1;
static int   g_iPrevCTScore = -1;
static float g_flMvpBannerEnd = -1.0f;
static int   g_iTotalKills = 0;
static int   g_iTotalHeadshots = 0;

// --- Nemesis (Bas Dusman) & Revenge (Intikam) System ---
struct NemesisEntry
{
	char name[64];
	int  deathsTo;
	bool isNemesis;
};

static const int MAX_NEMESIS_TRACK = 32;
static NemesisEntry g_NemesisList[MAX_NEMESIS_TRACK];
static int   g_iNemesisCount = 0;
static char  g_szNemesisBannerName[64] = "";
static int   g_iNemesisBannerCount = 0;
static float g_flNemesisBannerEnd = -1.0f;
static bool  g_bNemesisBannerIsRevenge = false;

static NemesisEntry *FindOrAddNemesis( const char *name )
{
	if ( !name || !name[0] || !stricmp( name, "World" ) )
		return NULL;
	for ( int i = 0; i < g_iNemesisCount; i++ )
	{
		if ( !stricmp( g_NemesisList[i].name, name ) )
			return &g_NemesisList[i];
	}
	if ( g_iNemesisCount >= MAX_NEMESIS_TRACK )
		return NULL;
	NemesisEntry &e = g_NemesisList[g_iNemesisCount++];
	strncpy( e.name, name, sizeof( e.name ) - 1 );
	e.name[sizeof( e.name ) - 1] = '\0';
	e.deathsTo = 0;
	e.isNemesis = false;
	return &e;
}

// --- Chaos Round Mode State ---
enum ChaosWeaponLock
{
	CHAOS_WEAP_ANY = 0,
	CHAOS_WEAP_KNIFE_ONLY,
	CHAOS_WEAP_SNIPER_ONLY,
	CHAOS_WEAP_PISTOL_ONLY,
};

struct ChaosRule
{
	const char     *titleEN;
	const char     *subEN;
	const char     *titleTR;
	const char     *subTR;
	const char     *cmd;
	ChaosWeaponLock weapLock;
	int             r, g, b;
};

static const ChaosRule g_ChaosRules[] = {
	{ "MOON GRAVITY",    "Low Gravity Jump Battles (200)!",             "AY YERCEKIMI",      "Dusuk yercekimi (200) + havada ziplama!",        "mp_buytime 0.5; sv_gravity 200; sv_airaccelerate 100",                                                                                  CHAOS_WEAP_ANY,         56, 189, 248 },
	{ "ICE FLOOR",       "Ultra-Slippery Ice Physics!",                 "BUZ ZEMIN",         "Super kaygan buz uzerinde catisma!",             "mp_buytime 0.5; sv_friction 0.1; sv_stopspeed 10; sv_accelerate 2; sv_maxspeed 450",                                                     CHAOS_WEAP_ANY,        125, 211, 252 },
	{ "TURBO NINJA",     "1.5x Speed + Knives Only! (Buying Disabled)", "TURBO NINJA",       "1.5x Hiz + Sadece Bicak! (Satin alma kapali)",   "sv_cheats 1; sys_timescale 1.5; mp_buytime 0; mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"; sv_autobunnyhopping 1; sv_enablebunnyhopping 1; sv_airaccelerate 120; bot_knives_only; bot_allow_rogues 0; weapon_knife", CHAOS_WEAP_KNIFE_ONLY,  192, 132, 252 },
	{ "SNIPER DUEL",     "Pure AWP Only + Light Gravity!",              "KESKIN NISANCI",    "Sadece AWP + Hafif Yercekimi!",                  "sv_cheats 1; mp_buytime 0; mp_ct_default_weapons_primary \"awp\"; mp_t_default_weapons_primary \"awp\"; mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"; sv_gravity 480; bot_snipers_only; bot_allow_rogues 0; bot_allow_pistols 0; give weapon_awp; weapon_awp", CHAOS_WEAP_SNIPER_ONLY, 245, 166, 35 },
	{ "PISTOL RUSH",     "Pure Deagle Only + 1.25x Speed!",             "TABANCA DUELLOSU",  "Sadece Deagle + 1.25x Hiz!",                     "sv_cheats 1; sys_timescale 1.25; mp_buytime 0; mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"; mp_ct_default_weapons_secondary \"deagle\"; mp_t_default_weapons_secondary \"deagle\"; bot_pistols_only; bot_allow_rogues 0; give weapon_deagle; weapon_deagle", CHAOS_WEAP_PISTOL_ONLY,  52, 211, 153 },
	{ "BHOP MADNESS",    "Auto-Bhop + Hyper AirAccel (150)!",           "BHOP CILGINLIGI",   "Auto-Bhop + Hiper Hizlanma (AA 150)!",           "mp_buytime 0.5; sv_autobunnyhopping 1; sv_enablebunnyhopping 1; sv_airaccelerate 150; sv_maxspeed 500",                                  CHAOS_WEAP_ANY,        163, 230, 53 },
	{ "HEAVY TANK",      "2x Heavy Gravity + Free Full Armor!",         "AGIR TANK",         "2x Agir Yercekimi + Ucretsiz Tam Zirh!",         "mp_buytime 0.5; sv_gravity 1600; mp_free_armor 2; sv_maxspeed 260",                                                                      CHAOS_WEAP_ANY,        248, 113, 113 },
	{ "FLASH SPEED 2X",  "Full Game at 1.8x TURBO SPEED!",              "ISIK HIZI (2X)",    "Tum oyun 1.8x TURBO HIZDA!",                     "sv_cheats 1; sys_timescale 1.8; mp_buytime 0.5; sv_maxspeed 600; sv_accelerate 18",                                                     CHAOS_WEAP_ANY,        250, 204, 21 },
	{ "MATRIX SLOW-MO",  "Cinematic 55% Slow-Motion Round!",            "MATRIX AGIR CEKIM", "Sinematik %55 Yavas Cekim Raundu!",              "sv_cheats 1; sys_timescale 0.55; mp_buytime 0.5; sv_gravity 450",                                                                       CHAOS_WEAP_ANY,         96, 165, 250 },
};

static const int NUM_CHAOS_RULES = (int)( sizeof( g_ChaosRules ) / sizeof( g_ChaosRules[0] ) );
static int   g_iChaosRule = -1;
static float g_flChaosBannerEnd = -1.0f;
static float g_flChaosEnforceNext = -1.0f;
static float g_flLastChaosRollTime = -100.0f;
static bool  g_bChaosWasEnabled = false;
static unsigned int g_uChaosSeed = 133791u;

static bool StrContainsCI( const char *haystack, const char *needle )
{
	if ( !haystack || !needle || !needle[0] )
		return false;
	size_t nlen = strlen( needle );
	for ( const char *p = haystack; *p; p++ )
	{
		if ( !strnicmp( p, needle, nlen ) )
			return true;
	}
	return false;
}

static void Chaos_ResetPhysics( void )
{
	gEngfuncs.pfnClientCmd( "sys_timescale 1\n" );
	gEngfuncs.pfnClientCmd( "mp_buytime 0.5\n" );
	gEngfuncs.pfnClientCmd( "mp_ct_default_weapons_primary \"\"\n" );
	gEngfuncs.pfnClientCmd( "mp_t_default_weapons_primary \"\"\n" );
	gEngfuncs.pfnClientCmd( "mp_ct_default_weapons_secondary \"usp\"\n" );
	gEngfuncs.pfnClientCmd( "mp_t_default_weapons_secondary \"glock18\"\n" );
	gEngfuncs.pfnClientCmd( "sv_gravity 800; sv_friction 4; sv_stopspeed 75; sv_accelerate 5; sv_maxspeed 320; sv_airaccelerate 10\n" );
	gEngfuncs.pfnClientCmd( "sv_autobunnyhopping 0; sv_enablebunnyhopping 0; mp_free_armor 0\n" );
	gEngfuncs.pfnClientCmd( "bot_allow_rogues 1; bot_all_weapons\n" );
}

static void Chaos_EnforceWeaponLockMode( float flTime, ChaosWeaponLock lock )
{
	if ( lock == CHAOS_WEAP_ANY )
		return;
	if ( flTime < g_flChaosEnforceNext )
		return;

	cl_entity_t *vm = gEngfuncs.GetViewModel();
	if ( !vm || !vm->model || !vm->model->name || !vm->model->name[0] )
		return;

	const char *vn = vm->model->name;
	if ( StrContainsCI( vn, "knife" ) || StrContainsCI( vn, "c4" ) )
		return;

	if ( lock == CHAOS_WEAP_KNIFE_ONLY )
	{
		gEngfuncs.pfnClientCmd( "weapon_knife\n" );
		g_flChaosEnforceNext = flTime + 0.35f;
	}
	else if ( lock == CHAOS_WEAP_SNIPER_ONLY )
	{
		if ( !StrContainsCI( vn, "awp" ) && !StrContainsCI( vn, "scout" ) && !StrContainsCI( vn, "g3sg1" ) && !StrContainsCI( vn, "sg550" ) )
		{
			gEngfuncs.pfnClientCmd( "weapon_awp; weapon_scout; weapon_knife\n" );
			g_flChaosEnforceNext = flTime + 0.35f;
		}
	}
	else if ( lock == CHAOS_WEAP_PISTOL_ONLY )
	{
		if ( !StrContainsCI( vn, "deagle" ) && !StrContainsCI( vn, "usp" ) && !StrContainsCI( vn, "glock" ) &&
		     !StrContainsCI( vn, "fiveseven" ) && !StrContainsCI( vn, "p228" ) && !StrContainsCI( vn, "elite" ) )
		{
			gEngfuncs.pfnClientCmd( "weapon_deagle; weapon_usp; weapon_glock18; weapon_knife\n" );
			g_flChaosEnforceNext = flTime + 0.35f;
		}
	}
}

static void Chaos_EnforceWeaponLock( float flTime )
{
	if ( g_iChaosRule < 0 || g_iChaosRule >= NUM_CHAOS_RULES )
		return;
	Chaos_EnforceWeaponLockMode( flTime, g_ChaosRules[g_iChaosRule].weapLock );
}

static void Vortex_ChatAnnounce( const char *msg )
{
	if ( !msg || !msg[0] )
		return;
	char colored[224];
	_snprintf( colored, sizeof( colored ) - 1, "\x04>> [rushVORTEX]\x01 %s\n", msg );
	colored[sizeof( colored ) - 1] = '\0';
	gHUD.m_SayText.SayTextPrint( colored, (int)strlen( colored ), 0 );
}

// Clean, single, eye-catching framed chat shoutout (fits CS 1.6 chat width, zero duplicates!)
static void Vortex_ChatShout( const char *tag, const char *detail, bool broadcastLan = false )
{
	(void)broadcastLan;
	if ( !tag || !tag[0] )
		return;
	const char *sep = "\x04----------------------------------\n";
	gHUD.m_SayText.SayTextPrint( sep, (int)strlen( sep ), 0 );

	char line[96];
	if ( detail && detail[0] )
		_snprintf( line, sizeof( line ) - 1, "\x04>> [VORTEX] \x03%s \x01%s\n", tag, detail );
	else
		_snprintf( line, sizeof( line ) - 1, "\x04>> [VORTEX] \x03%s\n", tag );
	line[sizeof( line ) - 1] = '\0';
	gHUD.m_SayText.SayTextPrint( line, (int)strlen( line ), 0 );
	gHUD.m_SayText.SayTextPrint( sep, (int)strlen( sep ), 0 );
}

static void TriggerMedalBanner( const char *title, const char *sub, int r, int g, int b, const char *wavPath )
{
	strncpy( g_szMedalTitle, title ? title : "", sizeof( g_szMedalTitle ) - 1 );
	g_szMedalTitle[sizeof( g_szMedalTitle ) - 1] = '\0';
	strncpy( g_szMedalSub, sub ? sub : "", sizeof( g_szMedalSub ) - 1 );
	g_szMedalSub[sizeof( g_szMedalSub ) - 1] = '\0';
	g_iMedalR = r; g_iMedalG = g; g_iMedalB = b;
	g_flMedalStart = gHUD.m_flTime;
	g_flMedalEnd = gHUD.m_flTime + 3.8f;
	if ( wavPath && wavPath[0] && cl_pro_sounds && cl_pro_sounds->value != 0.0f )
		PlaySound( wavPath, 0.85f );
}

static void Chaos_RollNextRule( float flTime )
{
	g_uChaosSeed = g_uChaosSeed * 1664525u + 1013904223u + (unsigned int)( flTime * 1000.0f );
	int next = (int)( ( g_uChaosSeed >> 8 ) % (unsigned int)NUM_CHAOS_RULES );
	if ( next == g_iChaosRule && NUM_CHAOS_RULES > 1 )
		next = ( next + 1 ) % NUM_CHAOS_RULES;

	g_iChaosRule = next;
	g_flChaosBannerEnd = flTime + 5.0f;
	g_flChaosEnforceNext = flTime + 0.45f;
	g_flLastChaosRollTime = flTime;

	// Reset physics cleanly in short, safe lines (never exceed engine command line limit!)
	Chaos_ResetPhysics();

	// Apply chosen rule
	const ChaosRule &cr = g_ChaosRules[g_iChaosRule];
	char ruleCmd[384];
	_snprintf( ruleCmd, sizeof( ruleCmd ) - 1, "%s\n", cr.cmd );
	ruleCmd[sizeof( ruleCmd ) - 1] = '\0';
	gEngfuncs.pfnClientCmd( ruleCmd );

	// Colored chat announcement + LAN server broadcast
	const char *bTitle = HUD_IsTR() ? cr.titleTR : cr.titleEN;
	const char *bSub   = HUD_IsTR() ? cr.subTR   : cr.subEN;
	char chatMsg[160];
	_snprintf( chatMsg, sizeof( chatMsg ) - 1, "%s: %s - %s",
		HTR( "CHAOS ROUND", "KAOS RAUNDU" ), bTitle, bSub );
	chatMsg[sizeof( chatMsg ) - 1] = '\0';
	Vortex_ChatAnnounce( chatMsg );

	if ( cl_pro_sounds && cl_pro_sounds->value != 0.0f )
		PlaySound( "rushvortex/kill_tick.wav", 0.55f );
}

static void __CmdFunc_ChaosRoll( void )
{
	if ( cl_chaos_mode && cl_chaos_mode->value == 0.0f )
		gEngfuncs.Cvar_Set( "cl_chaos_mode", "1" );
	g_bChaosWasEnabled = true;
	Chaos_RollNextRule( gHUD.m_flTime );
}

static void __CmdFunc_ChaosOff( void )
{
	if ( cl_chaos_mode )
		gEngfuncs.Cvar_Set( "cl_chaos_mode", "0" );
	g_bChaosWasEnabled = false;
	g_iChaosRule = -1;
	g_flChaosBannerEnd = -1.0f;
	Chaos_ResetPhysics();
}

// --- Native Gun Game Mode (12-Level Weapon Ladder) ---
struct GunGameStage
{
	const char *displayName;
	const char *cvarWeapon;   // name for mp_*_default_weapons_* ("" for knife)
	const char *giveCmd;      // weapon_xxx for give & select
	const char *modelSubstr;  // substring in viewmodel name
	bool        isSecondary;  // true for pistols
	bool        isKnife;
	int         killsNeeded;  // 2 kills per gun, 1 kill for final Golden Knife!
};

static const GunGameStage g_GunGameStages[] = {
	{ "M4A1",         "m4a1",      "weapon_m4a1",      "m4a1",      false, false, 2 },
	{ "AK-47",        "ak47",      "weapon_ak47",      "ak47",      false, false, 2 },
	{ "AUG",          "aug",       "weapon_aug",       "aug",       false, false, 2 },
	{ "SG-552",       "sg552",     "weapon_sg552",     "sg552",     false, false, 2 },
	{ "FAMAS",        "famas",     "weapon_famas",     "famas",     false, false, 2 },
	{ "GALIL",        "galil",     "weapon_galil",     "galil",     false, false, 2 },
	{ "M249",         "m249",      "weapon_m249",      "m249",      false, false, 2 },
	{ "AWP",          "awp",       "weapon_awp",       "awp",       false, false, 2 },
	{ "SCOUT",        "scout",     "weapon_scout",     "scout",     false, false, 2 },
	{ "G3SG1",        "g3sg1",     "weapon_g3sg1",     "g3sg1",     false, false, 2 },
	{ "SG-550",       "sg550",     "weapon_sg550",     "sg550",     false, false, 2 },
	{ "P90",          "p90",       "weapon_p90",       "p90",       false, false, 2 },
	{ "MP5",          "mp5navy",   "weapon_mp5navy",   "mp5",       false, false, 2 },
	{ "UMP-45",       "ump45",     "weapon_ump45",     "ump45",     false, false, 2 },
	{ "MAC-10",       "mac10",     "weapon_mac10",     "mac10",     false, false, 2 },
	{ "TMP",          "tmp",       "weapon_tmp",       "tmp",       false, false, 2 },
	{ "XM1014",       "xm1014",    "weapon_xm1014",    "xm1014",    false, false, 2 },
	{ "M3 SHOTGUN",   "m3",        "weapon_m3",        "m3",        false, false, 2 },
	{ "DEAGLE",       "deagle",    "weapon_deagle",    "deagle",    true,  false, 2 },
	{ "DUAL ELITES",  "elite",     "weapon_elite",     "elite",     true,  false, 2 },
	{ "FIVE-SEVEN",   "fiveseven", "weapon_fiveseven", "fiveseven", true,  false, 2 },
	{ "P228",         "p228",      "weapon_p228",      "p228",      true,  false, 2 },
	{ "USP",          "usp",       "weapon_usp",       "usp",       true,  false, 2 },
	{ "GLOCK-18",     "glock18",   "weapon_glock18",   "glock",     true,  false, 2 },
	{ "GOLDEN KNIFE", "",          "weapon_knife",     "knife",     false, true,  1 },
};

static const int NUM_GUNGAME_STAGES = (int)( sizeof( g_GunGameStages ) / sizeof( g_GunGameStages[0] ) );
static const int GUNGAME_TOTAL_KILLS_TO_WIN = ( 24 * 2 ) + 1;
static bool  g_bGunGameWasEnabled = false;
static int   g_iGunGameLevel = 0;
static int   g_iGunGameStageKills = 0;
static int   g_GunGamePlayerKills[MAX_PLAYERS + 1];
static char  g_szGunGameWinner[64] = "";
static float g_flGunGameBannerEnd = -1.0f;
static float g_flGunGameEnforceNext = -1.0f;
static bool  g_bGunGameVictory = false;
static float g_flGunGameVictoryRestartAt = -1.0f;

static void GunGame_DeclareWinner( const char *winnerName, float flTime )
{
	if ( g_bGunGameVictory )
		return;
	const char *wName = ( winnerName && winnerName[0] ) ? winnerName : "Player";
	strncpy( g_szGunGameWinner, wName, sizeof( g_szGunGameWinner ) - 1 );
	g_szGunGameWinner[sizeof( g_szGunGameWinner ) - 1] = '\0';

	g_bGunGameVictory = true;
	g_flGunGameBannerEnd = flTime + 6.5f;
	g_flGunGameVictoryRestartAt = flTime + 6.0f;

	if ( cl_pro_sounds && cl_pro_sounds->value != 0.0f )
		PlaySound( "rushvortex/ace_chord.wav", 0.94f );

	bool tr = HUD_IsTR();
	char detail[140];
	_snprintf( detail, sizeof( detail ) - 1, "%s  (25/25 %s!)",
		g_szGunGameWinner, tr ? "ALTIN BICAK" : "GOLDEN KNIFE" );
	detail[sizeof( detail ) - 1] = '\0';
	Vortex_ChatShout( tr ? "SILAH YARISI KAZANANI" : "GUN GAME WINNER", detail, true );
}

static void GunGame_AnnounceMilestone( int clientIdx, const char *playerName, int levelNum, const char *weapName )
{
	const char *pName = ( playerName && playerName[0] ) ? playerName : "Player";
	bool tr = HUD_IsTR();
	if ( levelNum == NUM_GUNGAME_STAGES )
	{
		const char *sep = "\x04----------------------------------\n";
		gHUD.m_SayText.SayTextPrint( sep, (int)strlen( sep ), 0 );
		char line[96];
		_snprintf( line, sizeof( line ) - 1, "\x04>> [VORTEX] \x03%s \x01%s\n",
			pName, tr ? "ALTIN BICAK (25/25)!" : "GOLDEN KNIFE (25/25)!" );
		line[sizeof( line ) - 1] = '\0';
		gHUD.m_SayText.SayTextPrint( line, (int)strlen( line ), clientIdx );
		gHUD.m_SayText.SayTextPrint( sep, (int)strlen( sep ), 0 );
	}
	else
	{
		char line[96];
		_snprintf( line, sizeof( line ) - 1, "\x04>> [VORTEX] \x03%s \x01-> LVL %d/%d (%s)\n",
			pName, levelNum, NUM_GUNGAME_STAGES, weapName );
		line[sizeof( line ) - 1] = '\0';
		gHUD.m_SayText.SayTextPrint( line, (int)strlen( line ), clientIdx );
	}
}

static void GunGame_ApplyLevel( int lvl, float flTime, bool isLevelUp )
{
	if ( lvl < 0 ) lvl = 0;
	if ( lvl >= NUM_GUNGAME_STAGES ) lvl = NUM_GUNGAME_STAGES - 1;
	g_iGunGameLevel = lvl;
	g_iGunGameStageKills = 0;
	g_bGunGameVictory = false;
	g_flGunGameVictoryRestartAt = -1.0f;
	g_flGunGameBannerEnd = flTime + 3.5f;
	g_flGunGameEnforceNext = flTime + 0.55f;

	const GunGameStage &st = g_GunGameStages[lvl];
	char cmd[256];
	if ( st.isKnife )
	{
		gEngfuncs.pfnClientCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"\n" );
		gEngfuncs.pfnClientCmd( "mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"\n" );
		gEngfuncs.pfnClientCmd( "drop; weapon_knife\n" );
	}
	else if ( st.isSecondary )
	{
		gEngfuncs.pfnClientCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"\n" );
		_snprintf( cmd, sizeof( cmd ) - 1, "mp_ct_default_weapons_secondary \"%s\"; mp_t_default_weapons_secondary \"%s\"\n", st.cvarWeapon, st.cvarWeapon );
		cmd[sizeof( cmd ) - 1] = '\0';
		gEngfuncs.pfnClientCmd( cmd );
		_snprintf( cmd, sizeof( cmd ) - 1, "drop; give %s; %s\n", st.giveCmd, st.giveCmd );
		cmd[sizeof( cmd ) - 1] = '\0';
		gEngfuncs.pfnClientCmd( cmd );
	}
	else
	{
		_snprintf( cmd, sizeof( cmd ) - 1, "mp_ct_default_weapons_primary \"%s\"; mp_t_default_weapons_primary \"%s\"\n", st.cvarWeapon, st.cvarWeapon );
		cmd[sizeof( cmd ) - 1] = '\0';
		gEngfuncs.pfnClientCmd( cmd );
		gEngfuncs.pfnClientCmd( "mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"\n" );
		_snprintf( cmd, sizeof( cmd ) - 1, "drop; give %s; %s\n", st.giveCmd, st.giveCmd );
		cmd[sizeof( cmd ) - 1] = '\0';
		gEngfuncs.pfnClientCmd( cmd );
	}

	if ( isLevelUp )
	{
		if ( cl_pro_sounds && cl_pro_sounds->value != 0.0f )
			PlaySound( "rushvortex/gg_levelup.wav", 0.78f );

		int levelNum = lvl + 1;
		// Only announce key milestone levels (10, 20, 25) in chat so chat stays clean!
		if ( levelNum == 10 || levelNum == 20 || levelNum == NUM_GUNGAME_STAGES )
		{
			int myIdx = 1;
			const char *myName = "Player";
			cl_entity_t *loc = gEngfuncs.GetLocalPlayer();
			if ( loc && loc->index >= 1 && loc->index <= MAX_PLAYERS )
			{
				myIdx = loc->index;
				gEngfuncs.pfnGetPlayerInfo( myIdx, &g_PlayerInfoList[myIdx] );
				if ( g_PlayerInfoList[myIdx].name && g_PlayerInfoList[myIdx].name[0] )
					myName = g_PlayerInfoList[myIdx].name;
			}
			GunGame_AnnounceMilestone( myIdx, myName, levelNum, st.displayName );
		}
	}
}

static void GunGame_Start( float flTime )
{
	if ( cl_chaos_mode && cl_chaos_mode->value != 0.0f )
	{
		gEngfuncs.Cvar_Set( "cl_chaos_mode", "0" );
		g_bChaosWasEnabled = false;
		g_iChaosRule = -1;
	}
	g_bGunGameWasEnabled = true;
	g_bGunGameVictory = false;
	g_iGunGameStageKills = 0;
	g_szGunGameWinner[0] = '\0';
	g_flGunGameVictoryRestartAt = -1.0f;
	memset( g_GunGamePlayerKills, 0, sizeof( g_GunGamePlayerKills ) );

	// FFA + Random Spawns + Zero ground weapon drops + No C4 Bomb + 2s spawn immunity!
	gEngfuncs.pfnClientCmd( "sv_cheats 1; sys_timescale 1; mp_buytime 0; mp_freezetime 1; mp_free_armor 2; mp_give_player_c4 0\n" );
	gEngfuncs.pfnClientCmd( "mp_freeforall 1; mp_randomspawn 3; mp_forcerespawn 1; bot_deathmatch 1; bot_all_weapons\n" );
	gEngfuncs.pfnClientCmd( "mp_weapondrop 0; mp_item_staytime 0; mp_respawn_immunitytime 2; mp_respawn_immunity_effects 0; mp_respawn_immunity_force_unset 1\n" );
	gEngfuncs.pfnClientCmd( "mp_infinite_ammo 2; sv_infinite_ammo 1; mp_refill_bpammo_weapons 2\n" );
	GunGame_ApplyLevel( 0, flTime, false );
	gEngfuncs.pfnClientCmd( "sv_restart 1\n" );
	Vortex_ChatShout( HTR( "GUN GAME (25 LVL)", "SILAH YARISI (25 LVL)" ),
		HTR( "2 kills/gun, 1 knife!", "Silah basi 2, bicak 1!" ) );
}

static void GunGame_Stop( void )
{
	if ( cl_gungame )
		gEngfuncs.Cvar_Set( "cl_gungame", "0" );
	g_bGunGameWasEnabled = false;
	g_iGunGameLevel = 0;
	g_iGunGameStageKills = 0;
	g_bGunGameVictory = false;
	g_szGunGameWinner[0] = '\0';
	g_flGunGameVictoryRestartAt = -1.0f;
	g_flGunGameBannerEnd = -1.0f;
	memset( g_GunGamePlayerKills, 0, sizeof( g_GunGamePlayerKills ) );
	gEngfuncs.pfnClientCmd( "mp_freeforall 0; mp_randomspawn 0; mp_forcerespawn 0; bot_deathmatch 0; mp_give_player_c4 1\n" );
	gEngfuncs.pfnClientCmd( "mp_weapondrop 1; mp_item_staytime 300; mp_respawn_immunitytime 0; mp_respawn_immunity_effects 0; mp_refill_bpammo_weapons 0\n" );
	gEngfuncs.pfnClientCmd( "mp_infinite_ammo 0; sv_infinite_ammo 0\n" );
	Chaos_ResetPhysics();
	gEngfuncs.pfnClientCmd( "sv_restart 1\n" );
}

static void GunGame_EnforceWeapon( float flTime )
{
	if ( flTime < g_flGunGameEnforceNext || g_bGunGameVictory )
		return;
	cl_entity_t *vm = gEngfuncs.GetViewModel();
	if ( !vm || !vm->model || !vm->model->name || !vm->model->name[0] )
		return;
	const char *vn = vm->model->name;
	if ( StrContainsCI( vn, "knife" ) || StrContainsCI( vn, "c4" ) )
		return;
	const GunGameStage &st = g_GunGameStages[bound( 0, g_iGunGameLevel, NUM_GUNGAME_STAGES - 1 )];
	if ( st.isKnife )
	{
		gEngfuncs.pfnClientCmd( "weapon_knife\n" );
		g_flGunGameEnforceNext = flTime + 0.45f;
	}
	else if ( !StrContainsCI( vn, st.modelSubstr ) )
	{
		char cmd[96];
		_snprintf( cmd, sizeof( cmd ) - 1, "%s\n", st.giveCmd );
		cmd[sizeof( cmd ) - 1] = '\0';
		gEngfuncs.pfnClientCmd( cmd );
		g_flGunGameEnforceNext = flTime + 0.45f;
	}
}

static void __CmdFunc_GunGameStart( void )
{
	if ( cl_gungame )
		gEngfuncs.Cvar_Set( "cl_gungame", "1" );
	GunGame_Start( gHUD.m_flTime );
}

static void __CmdFunc_GunGameOff( void )
{
	GunGame_Stop();
}

// --- Weapon Roulette Mode (Random Weapon Every Round, Normal Physics) ---
static void Roulette_RollNext( float flTime )
{
	if ( cl_chaos_mode && cl_chaos_mode->value != 0.0f )
	{
		gEngfuncs.Cvar_Set( "cl_chaos_mode", "0" );
		g_bChaosWasEnabled = false;
		g_iChaosRule = -1;
	}
	if ( cl_gungame && cl_gungame->value != 0.0f )
	{
		gEngfuncs.Cvar_Set( "cl_gungame", "0" );
		g_bGunGameWasEnabled = false;
	}

	g_uChaosSeed = g_uChaosSeed * 1664525u + 1013904223u + (unsigned int)( flTime * 1000.0f );
	int next = (int)( ( g_uChaosSeed >> 8 ) % (unsigned int)NUM_ROULETTE_WEAPONS );
	if ( next == g_iRouletteWeapon && NUM_ROULETTE_WEAPONS > 1 )
		next = ( next + 1 ) % NUM_ROULETTE_WEAPONS;

	g_iRouletteWeapon = next;
	g_flRouletteBannerEnd = flTime + 4.5f;
	g_flRouletteEnforceNext = flTime + 0.50f;
	g_flLastRouletteRollTime = flTime;

	const RouletteWeapon &rw = g_RouletteWeapons[g_iRouletteWeapon];
	gEngfuncs.pfnClientCmd( "sv_cheats 1; sys_timescale 1; mp_buytime 0; mp_free_armor 2\n" );
	char cmd[224];
	if ( rw.isSecondary )
	{
		gEngfuncs.pfnClientCmd( "mp_ct_default_weapons_primary \"\"; mp_t_default_weapons_primary \"\"\n" );
		_snprintf( cmd, sizeof( cmd ) - 1, "mp_ct_default_weapons_secondary \"%s\"; mp_t_default_weapons_secondary \"%s\"\n", rw.cvarWeapon, rw.cvarWeapon );
		cmd[sizeof( cmd ) - 1] = '\0';
		gEngfuncs.pfnClientCmd( cmd );
	}
	else
	{
		_snprintf( cmd, sizeof( cmd ) - 1, "mp_ct_default_weapons_primary \"%s\"; mp_t_default_weapons_primary \"%s\"\n", rw.cvarWeapon, rw.cvarWeapon );
		cmd[sizeof( cmd ) - 1] = '\0';
		gEngfuncs.pfnClientCmd( cmd );
		gEngfuncs.pfnClientCmd( "mp_ct_default_weapons_secondary \"\"; mp_t_default_weapons_secondary \"\"\n" );
	}
	_snprintf( cmd, sizeof( cmd ) - 1, "drop; give %s; %s\n", rw.giveCmd, rw.giveCmd );
	cmd[sizeof( cmd ) - 1] = '\0';
	gEngfuncs.pfnClientCmd( cmd );

	Vortex_ChatShout( HTR( "WEAPON ROULETTE", "SILAH RULETI" ), rw.displayName, false );
	if ( cl_pro_sounds && cl_pro_sounds->value != 0.0f )
		PlaySound( "rushvortex/gg_levelup.wav", 0.68f );
}

static void Roulette_Stop( void )
{
	if ( cl_weapon_roulette )
		gEngfuncs.Cvar_Set( "cl_weapon_roulette", "0" );
	g_bRouletteWasEnabled = false;
	g_iRouletteWeapon = -1;
	g_flRouletteBannerEnd = -1.0f;
	Chaos_ResetPhysics();
}

static void Roulette_EnforceWeapon( float flTime )
{
	if ( g_iRouletteWeapon < 0 || g_iRouletteWeapon >= NUM_ROULETTE_WEAPONS )
		return;
	if ( flTime < g_flRouletteEnforceNext )
		return;
	cl_entity_t *vm = gEngfuncs.GetViewModel();
	if ( !vm || !vm->model || !vm->model->name || !vm->model->name[0] )
		return;
	const char *vn = vm->model->name;
	if ( StrContainsCI( vn, "knife" ) || StrContainsCI( vn, "c4" ) )
		return;
	const RouletteWeapon &rw = g_RouletteWeapons[g_iRouletteWeapon];
	if ( !StrContainsCI( vn, rw.modelSubstr ) )
	{
		char cmd[96];
		_snprintf( cmd, sizeof( cmd ) - 1, "%s\n", rw.giveCmd );
		cmd[sizeof( cmd ) - 1] = '\0';
		gEngfuncs.pfnClientCmd( cmd );
		g_flRouletteEnforceNext = flTime + 0.45f;
	}
}

static void __CmdFunc_RouletteRoll( void )
{
	if ( cl_weapon_roulette )
		gEngfuncs.Cvar_Set( "cl_weapon_roulette", "1" );
	g_bRouletteWasEnabled = true;
	Roulette_RollNext( gHUD.m_flTime );
}

static void __CmdFunc_RouletteOff( void )
{
	Roulette_Stop();
}

// Live state fed from HUD widgets when cl_modern_hud == 1
static int   g_iHudHealth = 100;
static int   g_iHudArmor = 0;
static bool  g_bHudHasHelmet = false;
static int   g_iHudClip = -1;
static int   g_iHudReserve = 0;
static bool  g_bHudHasAmmo = false;
static int   g_iHudMaxClip = 30;
static int   g_iHudMoney = 800;
static int   g_iHudMoneyDelta = 0;
static float g_flHudMoneyFade = 0.0f;
static int   g_iHudTimerMin = 0;
static int   g_iHudTimerSec = 0;
static bool  g_bHudHasTimer = false;

static void DrawAlphaRect( float x, float y, float w, float h, int r, int g, int b, int a )
{
	if ( a <= 0 || w <= 0.0f || h <= 0.0f )
		return;

	int ix = (int)( x + 0.5f );
	int iy = (int)( y + 0.5f );
	int iw = (int)( w + 0.5f );
	int ih = (int)( h + 0.5f );
	if ( iw < 1 ) iw = 1;
	if ( ih < 1 ) ih = 1;
	FillRGBABlend( ix, iy, iw, ih,
		bound( 0, r, 255 ),
		bound( 0, g, 255 ),
		bound( 0, b, 255 ),
		bound( 0, a, 255 ) );
}

static void DrawBorderRect( float x, float y, float w, float h, int r, int g, int b, int a )
{
	DrawAlphaRect( x, y, w, 1.0f, r, g, b, a );
	DrawAlphaRect( x, y + h - 1.0f, w, 1.0f, r, g, b, a );
	DrawAlphaRect( x, y, 1.0f, h, r, g, b, a );
	DrawAlphaRect( x + w - 1.0f, y, 1.0f, h, r, g, b, a );
}

static void DrawDiagSegment( float x0, float y0, float x1, float y1, float halfThick, int r, int g, int b, int a )
{
	float dx = x1 - x0;
	float dy = y1 - y0;
	float len = sqrtf( dx * dx + dy * dy );
	if ( len < 0.001f )
		return;

	float nx = -dy / len * halfThick;
	float ny =  dx / len * halfThick;

	if ( g_iXash )
	{
		gEngfuncs.pTriAPI->RenderMode( kRenderTransColor );
		gEngfuncs.pTriAPI->Brightness( 1.0f );
		gEngfuncs.pTriAPI->CullFace( TRI_NONE );
		gEngfuncs.pTriAPI->Color4ub(
			(unsigned char)bound( 0, r, 255 ),
			(unsigned char)bound( 0, g, 255 ),
			(unsigned char)bound( 0, b, 255 ),
			(unsigned char)bound( 0, a, 255 ) );
		gEngfuncs.pTriAPI->Begin( TRI_QUADS );
		gEngfuncs.pTriAPI->Vertex3f( x0 + nx, y0 + ny, 0.0f );
		gEngfuncs.pTriAPI->Vertex3f( x1 + nx, y1 + ny, 0.0f );
		gEngfuncs.pTriAPI->Vertex3f( x1 - nx, y1 - ny, 0.0f );
		gEngfuncs.pTriAPI->Vertex3f( x0 - nx, y0 - ny, 0.0f );
		gEngfuncs.pTriAPI->End();
		gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
	}
}

// --- Crisp Bold Vector Digit Renderer (CS2 esports aesthetic, zero additive blur) ---
// Segments: bit0=top, bit1=tr, bit2=br, bit3=bot, bit4=bl, bit5=tl, bit6=mid
static const unsigned char kSegMask[10] = {
	0x3F, // 0
	0x06, // 1
	0x5B, // 2
	0x4F, // 3
	0x66, // 4
	0x6D, // 5
	0x7D, // 6
	0x07, // 7
	0x7F, // 8
	0x6F, // 9
};

static void DrawSegGlyph( float x, float y, float w, float h, float t, unsigned char mask, int r, int g, int b, int a )
{
	float midY = y + ( h - t ) * 0.5f;
	float halfH = ( h - t ) * 0.5f;

	if ( mask & 0x01 ) DrawAlphaRect( x, y, w, t, r, g, b, a );                     // top
	if ( mask & 0x02 ) DrawAlphaRect( x + w - t, y, t, halfH + t, r, g, b, a );     // top-right
	if ( mask & 0x04 ) DrawAlphaRect( x + w - t, midY, t, halfH + t, r, g, b, a );  // bot-right
	if ( mask & 0x08 ) DrawAlphaRect( x, y + h - t, w, t, r, g, b, a );             // bottom
	if ( mask & 0x10 ) DrawAlphaRect( x, midY, t, halfH + t, r, g, b, a );          // bot-left
	if ( mask & 0x20 ) DrawAlphaRect( x, y, t, halfH + t, r, g, b, a );             // top-left
	if ( mask & 0x40 ) DrawAlphaRect( x, midY, w, t, r, g, b, a );                  // middle
}

static void DrawVectorDigit( float x, float y, float w, float h, float t, int d, int r, int g, int b, int a )
{
	if ( d < 0 || d > 9 )
		return;
	DrawSegGlyph( x + 1.0f, y + 1.0f, w, h, t, kSegMask[d], 0, 0, 0, (int)( a * 0.65f ) );
	DrawSegGlyph( x, y, w, h, t, kSegMask[d], r, g, b, a );
}

static float MeasureVectorInt( int val, float dw, float gap )
{
	if ( val < 0 ) val = 0;
	int digits = 1;
	int tmp = val;
	while ( tmp >= 10 ) { tmp /= 10; digits++; }
	return digits * dw + ( digits - 1 ) * gap;
}

static float DrawVectorInt( float x, float y, float dw, float dh, float t, float gap, int val, int minDigits, int r, int g, int b, int a )
{
	if ( val < 0 ) val = 0;
	char buf[16];
	_snprintf( buf, sizeof( buf ) - 1, "%0*d", minDigits, val );
	buf[sizeof( buf ) - 1] = '\0';

	float cx = x;
	for ( const char *p = buf; *p; p++ )
	{
		if ( *p >= '0' && *p <= '9' )
			DrawVectorDigit( cx, y, dw, dh, t, *p - '0', r, g, b, a );
		cx += dw + gap;
	}
	return cx;
}

static void DrawVectorColon( float x, float y, float h, float t, int r, int g, int b, int a )
{
	float dot = ( t < 2.0f ) ? 2.0f : t;
	DrawAlphaRect( x, y + h * 0.25f, dot, dot, r, g, b, a );
	DrawAlphaRect( x, y + h * 0.65f, dot, dot, r, g, b, a );
}

static void DrawVectorCrossIcon( float x, float y, float size, int r, int g, int b, int a )
{
	float thick = ( size * 0.30f );
	if ( thick < 2.0f ) thick = 2.0f;
	float off = ( size - thick ) * 0.5f;
	DrawAlphaRect( x + off, y, thick, size, r, g, b, a );
	DrawAlphaRect( x, y + off, size, thick, r, g, b, a );
}

static void DrawVectorShieldIcon( float x, float y, float size, bool hasHelmet, int r, int g, int b, int a )
{
	float w = size;
	float h = size;
	DrawBorderRect( x, y + ( hasHelmet ? 3.0f : 1.0f ), w, h - ( hasHelmet ? 4.0f : 2.0f ), r, g, b, a );
	DrawAlphaRect( x + 2.0f, y + ( hasHelmet ? 5.0f : 3.0f ), w - 4.0f, h - ( hasHelmet ? 8.0f : 6.0f ), r, g, b, (int)( a * 0.45f ) );
	if ( hasHelmet )
		DrawAlphaRect( x + 2.0f, y, w - 4.0f, 2.0f, r, g, b, a );
}

static void DrawDollarIcon( float x, float y, float w, float h, float t, int r, int g, int b, int a )
{
	DrawSegGlyph( x, y, w, h, t, 0x6D, r, g, b, a ); // 'S'
	DrawAlphaRect( x + ( w - t ) * 0.5f, y - 1.5f, t, h + 3.0f, r, g, b, a );
}

static void SyncInstantConsoleCvar( void )
{
	if ( !cl_instant_console )
		return;
	float cur = cl_instant_console->value != 0.0f ? 1.0f : 0.0f;
	if ( cur != g_flLastInstantCon )
	{
		g_flLastInstantCon = cur;
		gEngfuncs.Cvar_Set( "scr_conspeed", cur > 0.5f ? "99999" : "600" );
	}
}

static void DrawTaperedDamageArc( float cx, float cy, float radius, float centerAngleRad, float halfSweepRad, float maxThick, int r, int g, int b, int a )
{
	if ( !g_iXash || a <= 0 )
		return;

	const int segs = 10;
	gEngfuncs.pTriAPI->RenderMode( kRenderTransColor );
	gEngfuncs.pTriAPI->Brightness( 1.0f );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	gEngfuncs.pTriAPI->Color4ub(
		(unsigned char)bound( 0, r, 255 ),
		(unsigned char)bound( 0, g, 255 ),
		(unsigned char)bound( 0, b, 255 ),
		(unsigned char)bound( 0, a, 255 ) );

	gEngfuncs.pTriAPI->Begin( TRI_QUADS );
	for ( int i = 0; i < segs; i++ )
	{
		float f0 = (float)i / (float)segs * 2.0f - 1.0f;
		float f1 = (float)( i + 1 ) / (float)segs * 2.0f - 1.0f;
		float a0 = centerAngleRad + f0 * halfSweepRad;
		float a1 = centerAngleRad + f1 * halfSweepRad;

		float c0 = cosf( f0 * (float)M_PI * 0.5f );
		float c1 = cosf( f1 * (float)M_PI * 0.5f );
		if ( c0 < 0.0f ) c0 = 0.0f;
		if ( c1 < 0.0f ) c1 = 0.0f;

		float t0 = 0.6f + ( maxThick - 0.6f ) * powf( c0, 1.4f );
		float t1 = 0.6f + ( maxThick - 0.6f ) * powf( c1, 1.4f );

		float peak0 = ( i == segs / 2 ) ? ( maxThick * 0.9f ) : 0.0f;
		float peak1 = ( i + 1 == segs / 2 ) ? ( maxThick * 0.9f ) : 0.0f;

		float ux0 = cosf( a0 ), uy0 = sinf( a0 );
		float ux1 = cosf( a1 ), uy1 = sinf( a1 );

		float rIn0  = radius - t0 * 0.45f;
		float rOut0 = radius + t0 * 0.55f + peak0;
		float rIn1  = radius - t1 * 0.45f;
		float rOut1 = radius + t1 * 0.55f + peak1;

		gEngfuncs.pTriAPI->Vertex3f( cx + ux0 * rIn0,  cy + uy0 * rIn0,  0.0f );
		gEngfuncs.pTriAPI->Vertex3f( cx + ux0 * rOut0, cy + uy0 * rOut0, 0.0f );
		gEngfuncs.pTriAPI->Vertex3f( cx + ux1 * rOut1, cy + uy1 * rOut1, 0.0f );
		gEngfuncs.pTriAPI->Vertex3f( cx + ux1 * rIn1,  cy + uy1 * rIn1,  0.0f );
	}
	gEngfuncs.pTriAPI->End();
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
}

static bool IsSafeSkyName( const char *name )
{
	if ( !name || !name[0] || strlen( name ) >= 56 )
		return false;
	for ( const char *p = name; *p; p++ )
	{
		unsigned char ch = (unsigned char)*p;
		if ( !( ( ch >= 'a' && ch <= 'z' ) || ( ch >= 'A' && ch <= 'Z' ) || ( ch >= '0' && ch <= '9' ) || ch == '_' || ch == '-' ) )
			return false;
	}
	return true;
}

static void SyncCustomSkyCvar( void )
{
	if ( !g_iXash || !cl_custom_sky || !cl_custom_sky->string )
		return;

	if ( g_bSkyMapChanged )
	{
		const char *mapSky = gEngfuncs.pfnGetCvarString( "sv_skyname" );
		if ( mapSky && mapSky[0] )
			strncpy( g_szMapDefaultSky, mapSky, sizeof( g_szMapDefaultSky ) - 1 );
		else
			strncpy( g_szMapDefaultSky, "desert", sizeof( g_szMapDefaultSky ) - 1 );
		g_szMapDefaultSky[sizeof( g_szMapDefaultSky ) - 1] = '\0';
		g_bSkyMapChanged = false;
	}

	const char *desired = cl_custom_sky->string;
	if ( !stricmp( desired, g_szAppliedSky ) )
		return;

	bool isDefault = ( !desired[0] || !stricmp( desired, "default" ) || !stricmp( desired, "0" ) );
	bool hadOverride = ( g_szAppliedSky[0] != '\0' && stricmp( g_szAppliedSky, "default" ) != 0 && stricmp( g_szAppliedSky, "0" ) != 0 );

	strncpy( g_szAppliedSky, desired, sizeof( g_szAppliedSky ) - 1 );
	g_szAppliedSky[sizeof( g_szAppliedSky ) - 1] = '\0';

	if ( isDefault )
	{
		if ( hadOverride && IsSafeSkyName( g_szMapDefaultSky ) )
		{
			char cmd[96];
			_snprintf( cmd, sizeof( cmd ) - 1, "loadsky %s\n", g_szMapDefaultSky );
			cmd[sizeof( cmd ) - 1] = '\0';
			gEngfuncs.pfnClientCmd( cmd );
		}
		return;
	}

	if ( !IsSafeSkyName( desired ) )
		return;

	char cmd[96];
	_snprintf( cmd, sizeof( cmd ) - 1, "loadsky %s\n", desired );
	cmd[sizeof( cmd ) - 1] = '\0';
	gEngfuncs.pfnClientCmd( cmd );
}

void TacticalHUD_Init( void )
{
	cl_hitmarker       = CVAR_CREATE( "cl_hitmarker", "1", FCVAR_ARCHIVE );
	cl_kill_flash      = CVAR_CREATE( "cl_kill_flash", "1", FCVAR_ARCHIVE );
	cl_killstreak_hud  = CVAR_CREATE( "cl_killstreak_hud", "1", FCVAR_ARCHIVE );
	cl_speedometer     = CVAR_CREATE( "cl_speedometer", "1", FCVAR_ARCHIVE );
	cl_keystrokes      = CVAR_CREATE( "cl_keystrokes", "0", FCVAR_ARCHIVE );
	cl_hud_stats       = CVAR_CREATE( "cl_hud_stats", "1", FCVAR_ARCHIVE );
	cl_perf_overlay    = CVAR_CREATE( "cl_perf_overlay", "1", FCVAR_ARCHIVE );
	cl_clutch_mode     = CVAR_CREATE( "cl_clutch_mode", "0", FCVAR_ARCHIVE );
	cl_chaos_mode      = CVAR_CREATE( "cl_chaos_mode", "0", 0 );
	cl_quick_mode      = CVAR_CREATE( "cl_quick_mode", "0", 0 );
	cl_gungame         = CVAR_CREATE( "cl_gungame", "0", 0 );
	cl_weapon_roulette = CVAR_CREATE( "cl_weapon_roulette", "0", 0 );
	cl_lan_announce    = CVAR_CREATE( "cl_lan_announce", "1", FCVAR_ARCHIVE );
	cl_lang            = CVAR_CREATE( "cl_lang", "0", FCVAR_ARCHIVE );
	cl_mvp_sound       = CVAR_CREATE( "cl_mvp_sound", "1", FCVAR_ARCHIVE );
	cl_kd_overlay      = CVAR_CREATE( "cl_kd_overlay", "1", FCVAR_ARCHIVE );
	cl_c4_timer        = CVAR_CREATE( "cl_c4_timer", "1", FCVAR_ARCHIVE );
	cl_c4_duration     = CVAR_CREATE( "cl_c4_duration", "45", FCVAR_ARCHIVE );
	cl_modern_hud      = CVAR_CREATE( "cl_modern_hud", "1", FCVAR_ARCHIVE );
	cl_instant_console = CVAR_CREATE( "cl_instant_console", "1", FCVAR_ARCHIVE );
	cl_dark_flash      = CVAR_CREATE( "cl_dark_flash", "1", FCVAR_ARCHIVE );
	cl_tracers         = CVAR_CREATE( "cl_tracers", "1", FCVAR_ARCHIVE );
	cl_pro_sounds      = CVAR_CREATE( "cl_pro_sounds", "1", FCVAR_ARCHIVE );
	cl_damage_log      = CVAR_CREATE( "cl_damage_log", "1", FCVAR_ARCHIVE );
	cl_modern_damage   = CVAR_CREATE( "cl_modern_damage", "1", FCVAR_ARCHIVE );
	cl_clutch_hud      = CVAR_CREATE( "cl_clutch_hud", "1", FCVAR_ARCHIVE );
	cl_custom_sky      = CVAR_CREATE( "cl_custom_sky", "default", FCVAR_ARCHIVE );

	g_flLastInstantCon = -1.0f;
	g_bSkyMapChanged = true;
	g_szAppliedSky[0] = '\0';
	g_szMapDefaultSky[0] = '\0';
	memset( g_DmgArcs, 0, sizeof( g_DmgArcs ) );
	SyncInstantConsoleCvar();
	gEngfuncs.pfnAddCommand( "chaos_roll", __CmdFunc_ChaosRoll );
	gEngfuncs.pfnAddCommand( "chaos_off", __CmdFunc_ChaosOff );
	gEngfuncs.pfnAddCommand( "gungame_start", __CmdFunc_GunGameStart );
	gEngfuncs.pfnAddCommand( "gungame_off", __CmdFunc_GunGameOff );
	gEngfuncs.pfnAddCommand( "roulette_roll", __CmdFunc_RouletteRoll );
	gEngfuncs.pfnAddCommand( "roulette_off", __CmdFunc_RouletteOff );
	gEngfuncs.Cvar_Set( "con_notifytime", "0" );
}

void TacticalHUD_VidInit( void )
{
	gEngfuncs.Cvar_Set( "con_notifytime", "0" );
	g_flHitmarkerEnd = -1.0f;
	g_flKillFlashEnd = -1.0f;
	g_flKillStreakStart = -1.0f;
	g_flKillStreakEnd = -1.0f;
	g_iKillStreak = 0;
	g_iRoundKillLogCount = 0;
	g_iRoundArmorDmgTaken = 0;
	g_flRoundEndRecapEnd = -1.0f;
	g_iPrevRecapLogCount = 0;
	g_flPrevRecapStart = -100.0f;
	g_flPrevRecapEnd = -1.0f;
	g_bGunGameWasEnabled = false;
	g_iGunGameLevel = 0;
	g_bGunGameVictory = false;
	g_flGunGameVictoryRestartAt = -1.0f;
	g_flGunGameBannerEnd = -1.0f;
	g_bRouletteWasEnabled = false;
	g_iRouletteWeapon = -1;
	g_flRouletteBannerEnd = -1.0f;
	g_flLastRouletteRollTime = -100.0f;
	g_bRoundFirstBloodDone = false;
	g_iClutchPeakEnemies = 0;
	g_flMedalEnd = -1.0f;
	g_flLastScopeTime = -100.0f;
	g_flLastJumpTime = -100.0f;
	g_bBombPlanted = false;
	g_bHudHasTimer = false;
	g_bInClutch = false;
	g_iClutchEnemies = 0;
	g_flClutchStart = -1.0f;
	g_flChaosBannerEnd = -1.0f;
	g_flChaosEnforceNext = -1.0f;
	g_flLastChaosRollTime = -100.0f;
	g_iChaosRule = -1;
	g_bChaosWasEnabled = false;
	gEngfuncs.pfnClientCmd( "sys_timescale 1\n" );
	g_iNemesisCount = 0;
	g_flNemesisBannerEnd = -1.0f;
	g_szNemesisBannerName[0] = '\0';
	g_bSkyMapChanged = true;
	g_szAppliedSky[0] = '\0';
	g_szMapDefaultSky[0] = '\0';
	memset( g_DmgArcs, 0, sizeof( g_DmgArcs ) );
}

bool TacticalHUD_IsModernDamage( void )
{
	return ( cl_modern_damage && cl_modern_damage->value != 0.0f && g_iXash );
}

void TacticalHUD_OnLocalDamageDir( int damageTaken, const float *vecFrom )
{
	if ( damageTaken <= 0 )
		return;

	int slot = 0;
	float oldestEnd = g_DmgArcs[0].endTime;
	for ( int i = 0; i < MAX_DMG_ARCS; i++ )
	{
		if ( gHUD.m_flTime >= g_DmgArcs[i].endTime )
		{
			slot = i;
			break;
		}
		if ( g_DmgArcs[i].endTime < oldestEnd )
		{
			oldestEnd = g_DmgArcs[i].endTime;
			slot = i;
		}
	}

	float dur = bound( 0.75f, 0.70f + damageTaken * 0.008f, 1.25f );
	g_DmgArcs[slot].duration = dur;
	g_DmgArcs[slot].endTime = gHUD.m_flTime + dur;
	g_DmgArcs[slot].intensity = bound( 0.55f, 0.45f + damageTaken / 55.0f, 1.0f );

	if ( vecFrom && ( vecFrom[0] * vecFrom[0] + vecFrom[1] * vecFrom[1] + vecFrom[2] * vecFrom[2] ) > 0.01f )
	{
		g_DmgArcs[slot].origin[0] = vecFrom[0];
		g_DmgArcs[slot].origin[1] = vecFrom[1];
		g_DmgArcs[slot].origin[2] = vecFrom[2];
		g_DmgArcs[slot].hasOrigin = true;
	}
	else
	{
		g_DmgArcs[slot].hasOrigin = false;
	}
}

bool TacticalHUD_IsModernHud( void )
{
	return ( cl_modern_hud && cl_modern_hud->value != 0.0f );
}

void TacticalHUD_SetHealth( int hp ) { g_iHudHealth = hp; }
void TacticalHUD_SetArmor( int armor, bool hasHelmet ) { g_iHudArmor = armor; g_bHudHasHelmet = hasHelmet; }
void TacticalHUD_SetAmmo( int clip, int reserve, bool hasAmmo, int maxClipHint )
{
	g_iHudClip = clip;
	g_iHudReserve = reserve;
	g_bHudHasAmmo = hasAmmo;
	if ( maxClipHint > 0 ) g_iHudMaxClip = maxClipHint;
}
void TacticalHUD_SetMoney( int money, int delta, float fade )
{
	g_iHudMoney = money;
	g_iHudMoneyDelta = delta;
	g_flHudMoneyFade = fade;
}
void TacticalHUD_SetTimer( int minutes, int seconds )
{
	g_iHudTimerMin = minutes;
	g_iHudTimerSec = seconds;
	g_bHudHasTimer = true;
}

void TacticalHUD_OnLocalKill( bool headshot )
{
	g_flHitmarkerEnd = gHUD.m_flTime + ( headshot ? 0.26f : 0.20f );
	g_bHitmarkerHS = headshot;
	g_flKillFlashEnd = gHUD.m_flTime + 0.22f;

	g_iRoundKills++;
	g_iTotalKills++;
	if ( headshot ) { g_iRoundHeadshots++; g_iTotalHeadshots++; }

	g_iKillStreak++;
	g_flKillStreakStart = gHUD.m_flTime;
	g_flKillStreakEnd = gHUD.m_flTime + ( ( g_iKillStreak >= 2 || headshot ) ? 2.8f : 2.0f );

	if ( cl_pro_sounds && cl_pro_sounds->value != 0.0f )
	{
		if ( g_iKillStreak >= 5 )
			PlaySound( "rushvortex/ace_chord.wav", 0.88f );
		else if ( g_iKillStreak == 4 )
			PlaySound( "rushvortex/kill_quadra.wav", 0.85f );
		else if ( g_iKillStreak == 3 )
			PlaySound( "rushvortex/kill_triple.wav", 0.82f );
		else if ( g_iKillStreak == 2 )
			PlaySound( "rushvortex/kill_double.wav", 0.78f );
		else if ( headshot )
			PlaySound( "rushvortex/hs_dink.wav", 0.80f );
		else
			PlaySound( "rushvortex/kill_tick.wav", 0.65f );
	}
}

void TacticalHUD_OnLocalDamage( int damageTaken, int armorTaken )
{
	if ( damageTaken > 0 || armorTaken > 0 )
	{
		if ( damageTaken > 0 )
			g_iRoundDmgTaken += damageTaken;
		if ( armorTaken > 0 )
			g_iRoundArmorDmgTaken += armorTaken;
		g_iRoundHitsTaken++;
	}
}

void TacticalHUD_OnLocalDeath( void )
{
	g_iKillStreak = 0;
	g_flKillStreakEnd = -1.0f;
}

void TacticalHUD_OnAnyKill( int killerIdx, const char *killerName, bool isKnife )
{
	(void)isKnife;
	g_bRoundFirstBloodDone = true;

	// Track other players' Gun Game progression: announce milestones (10, 20, 25) & Winner!
	if ( cl_gungame && cl_gungame->value > 0.0f && !g_bGunGameVictory && killerIdx >= 1 && killerIdx <= MAX_PLAYERS )
	{
		int k = ++g_GunGamePlayerKills[killerIdx];
		if ( k == 18 ) // Reached Level 10
			GunGame_AnnounceMilestone( killerIdx, killerName, 10, g_GunGameStages[9].displayName );
		else if ( k == 38 ) // Reached Level 20
			GunGame_AnnounceMilestone( killerIdx, killerName, 20, g_GunGameStages[19].displayName );
		else if ( k == 48 ) // Reached Level 25 (Golden Knife!)
			GunGame_AnnounceMilestone( killerIdx, killerName, NUM_GUNGAME_STAGES, g_GunGameStages[NUM_GUNGAME_STAGES - 1].displayName );
		else if ( k >= GUNGAME_TOTAL_KILLS_TO_WIN )
			GunGame_DeclareWinner( killerName, gHUD.m_flTime );
	}
}

void TacticalHUD_OnLocalKillEx( const char *victimName, bool headshot, bool isKnife, const char *weaponName )
{
	TacticalHUD_OnLocalKill( headshot );
	bool canSay = ( cl_lan_announce && cl_lan_announce->value > 0.0f );
	bool tr = HUD_IsTR();
	float flTime = gHUD.m_flTime;

	// Record kill banner metadata
	strncpy( g_szKillBannerVictim, ( victimName && victimName[0] ) ? victimName : "Enemy", sizeof( g_szKillBannerVictim ) - 1 );
	g_szKillBannerVictim[sizeof( g_szKillBannerVictim ) - 1] = '\0';
	strncpy( g_szKillBannerWeapon, ( weaponName && weaponName[0] ) ? weaponName : ( isKnife ? "knife" : "" ), sizeof( g_szKillBannerWeapon ) - 1 );
	g_szKillBannerWeapon[sizeof( g_szKillBannerWeapon ) - 1] = '\0';
	g_bKillBannerHS = headshot;
	g_bKillBannerKnife = isKnife;

	if ( isKnife && g_iKillStreak == 1 && cl_pro_sounds && cl_pro_sounds->value != 0.0f )
		PlaySound( "rushvortex/kill_knife.wav", 0.84f );

	// --- Trickshot Detector (NO-SCOPE / QUICK-SCOPE / JUMP SHOT) ---
	bool isSniper = ( StrContainsCI( g_szKillBannerWeapon, "awp" ) || StrContainsCI( g_szKillBannerWeapon, "scout" ) );
	bool isJumpShot = ( ( flTime - g_flLastJumpTime ) <= 0.65f );
	bool isNoScope = ( isSniper && gHUD.m_iFOV >= 80 );
	bool isQuickScope = ( isSniper && !isNoScope && ( flTime - g_flLastScopeTime ) <= 0.35f );

	if ( isNoScope )
	{
		char sub[96];
		_snprintf( sub, sizeof( sub ) - 1, "%s [%s]%s", g_szKillBannerVictim, g_szKillBannerWeapon, isJumpShot ? " + JUMP!" : "" );
		sub[sizeof( sub ) - 1] = '\0';
		TriggerMedalBanner( isJumpShot ? "FLYING NO-SCOPE!" : "NO-SCOPE KILL!", sub, 192, 132, 252, "rushvortex/trickshot.wav" );
		if ( canSay )
			Vortex_ChatShout( isJumpShot ? "FLYING NO-SCOPE!" : "NO-SCOPE KILL!", sub, true );
	}
	else if ( isQuickScope )
	{
		char sub[96];
		_snprintf( sub, sizeof( sub ) - 1, "%s [%s]", g_szKillBannerVictim, g_szKillBannerWeapon );
		sub[sizeof( sub ) - 1] = '\0';
		TriggerMedalBanner( "QUICK-SCOPE!", sub, 56, 189, 248, "rushvortex/trickshot.wav" );
		if ( canSay )
			Vortex_ChatShout( "QUICK-SCOPE!", sub, true );
	}
	else if ( isJumpShot )
	{
		char sub[96];
		_snprintf( sub, sizeof( sub ) - 1, "%s [%s]", g_szKillBannerVictim, g_szKillBannerWeapon[0] ? g_szKillBannerWeapon : "gun" );
		sub[sizeof( sub ) - 1] = '\0';
		TriggerMedalBanner( tr ? "HAVADA VURUS! (JUMP SHOT)" : "JUMP SHOT!", sub, 251, 146, 60, "rushvortex/trickshot.wav" );
		if ( canSay )
			Vortex_ChatShout( tr ? "HAVADA VURUS!" : "JUMP SHOT!", sub, true );
	}

	// --- First Blood Medal (True First Kill of the Round) ---
	if ( !g_bRoundFirstBloodDone )
	{
		g_bRoundFirstBloodDone = true;
		if ( !isNoScope && !isQuickScope && !isJumpShot )
		{
			char fbSub[96];
			_snprintf( fbSub, sizeof( fbSub ) - 1, "%s -> %s", tr ? "Ilk Kan" : "Opening Kill", g_szKillBannerVictim );
			fbSub[sizeof( fbSub ) - 1] = '\0';
			TriggerMedalBanner( tr ? "ILK KAN! (FIRST BLOOD)" : "FIRST BLOOD!", fbSub, 239, 68, 68, "rushvortex/medal_unlock.wav" );
		}
		if ( canSay )
		{
			char fbDet[96];
			_snprintf( fbDet, sizeof( fbDet ) - 1, "-> %s [%s]", g_szKillBannerVictim, g_szKillBannerWeapon[0] ? g_szKillBannerWeapon : "gun" );
			fbDet[sizeof( fbDet ) - 1] = '\0';
			Vortex_ChatShout( tr ? "ILK KAN! (FIRST BLOOD)" : "FIRST BLOOD!", fbDet, true );
		}
	}

	// Record into Round Combat Recap kill log
	if ( g_iRoundKillLogCount < MAX_ROUND_KILL_LOG )
	{
		RoundKillEntry &ke = g_RoundKillLog[g_iRoundKillLogCount++];
		strncpy( ke.victim, g_szKillBannerVictim, sizeof( ke.victim ) - 1 );
		ke.victim[sizeof( ke.victim ) - 1] = '\0';
		strncpy( ke.weapon, g_szKillBannerWeapon, sizeof( ke.weapon ) - 1 );
		ke.weapon[sizeof( ke.weapon ) - 1] = '\0';
		ke.headshot = headshot;
		ke.isKnife = isKnife;
	}

	// Gun Game Level Progression (2 kills per gun, 1 kill for final Golden Knife!)
	if ( cl_gungame && cl_gungame->value > 0.0f && !g_bGunGameVictory )
	{
		int lvl = bound( 0, g_iGunGameLevel, NUM_GUNGAME_STAGES - 1 );
		const GunGameStage &curSt = g_GunGameStages[lvl];
		g_iGunGameStageKills++;
		if ( g_iGunGameStageKills >= curSt.killsNeeded )
		{
			if ( lvl >= NUM_GUNGAME_STAGES - 1 )
			{
				const char *myName = "Player";
				cl_entity_t *loc = gEngfuncs.GetLocalPlayer();
				if ( loc && loc->index >= 1 && loc->index <= MAX_PLAYERS )
				{
					gEngfuncs.pfnGetPlayerInfo( loc->index, &g_PlayerInfoList[loc->index] );
					if ( g_PlayerInfoList[loc->index].name && g_PlayerInfoList[loc->index].name[0] )
						myName = g_PlayerInfoList[loc->index].name;
				}
				GunGame_DeclareWinner( myName, gHUD.m_flTime );
			}
			else
			{
				GunGame_ApplyLevel( lvl + 1, gHUD.m_flTime, true );
			}
		}
	}

	if ( canSay && isKnife && victimName && victimName[0] )
	{
		char kMsg[140];
		_snprintf( kMsg, sizeof( kMsg ) - 1, "%s %s",
			victimName, tr ? "BICAKLANDI!" : "got KNIFED!" );
		kMsg[sizeof( kMsg ) - 1] = '\0';
		Vortex_ChatShout( tr ? "BICAK KILL!" : "KNIFE KILL!", kMsg, true );
	}

	if ( canSay && g_iKillStreak == 5 )
	{
		Vortex_ChatShout( "ACE! (5K)", tr ? "DURDURULAMAZ!" : "UNSTOPPABLE!", true );
	}

	if ( victimName && victimName[0] )
	{
		for ( int i = 0; i < g_iNemesisCount; i++ )
		{
			if ( !stricmp( g_NemesisList[i].name, victimName ) )
			{
				if ( g_NemesisList[i].isNemesis )
				{
					strncpy( g_szNemesisBannerName, g_NemesisList[i].name, sizeof( g_szNemesisBannerName ) - 1 );
					g_szNemesisBannerName[sizeof( g_szNemesisBannerName ) - 1] = '\0';
					g_iNemesisBannerCount = g_NemesisList[i].deathsTo;
					g_bNemesisBannerIsRevenge = true;
					g_flNemesisBannerEnd = gHUD.m_flTime + 4.5f;
					if ( cl_pro_sounds && cl_pro_sounds->value != 0.0f )
						PlaySound( "rushvortex/mvp_cyber.wav", 0.62f );
					if ( canSay )
					{
						char rMsg[140];
						_snprintf( rMsg, sizeof( rMsg ) - 1, "%s %s!",
							tr ? "INTIKAM ALINDI ->" : "REVENGE ON", g_szNemesisBannerName );
						rMsg[sizeof( rMsg ) - 1] = '\0';
						Vortex_ChatAnnounce( rMsg );
					}
				}
				g_NemesisList[i].deathsTo = 0;
				g_NemesisList[i].isNemesis = false;
				break;
			}
		}
	}
}

void TacticalHUD_OnLocalDeathEx( const char *killerName, const char *weaponName, bool headshot )
{
	TacticalHUD_OnLocalDeath();
	strncpy( g_szLastKiller, ( killerName && killerName[0] ) ? killerName : "World", sizeof( g_szLastKiller ) - 1 );
	g_szLastKiller[sizeof( g_szLastKiller ) - 1] = '\0';
	strncpy( g_szLastWeapon, ( weaponName && weaponName[0] ) ? weaponName : "unknown", sizeof( g_szLastWeapon ) - 1 );
	g_szLastWeapon[sizeof( g_szLastWeapon ) - 1] = '\0';
	g_bLastDeathHS = headshot;
	g_bShowDeathSummary = true;

	NemesisEntry *ne = FindOrAddNemesis( g_szLastKiller );
	if ( ne )
	{
		ne->deathsTo++;
		if ( ne->deathsTo >= 3 )
		{
			ne->isNemesis = true;
			strncpy( g_szNemesisBannerName, ne->name, sizeof( g_szNemesisBannerName ) - 1 );
			g_szNemesisBannerName[sizeof( g_szNemesisBannerName ) - 1] = '\0';
			g_iNemesisBannerCount = ne->deathsTo;
			g_bNemesisBannerIsRevenge = false;
			g_flNemesisBannerEnd = gHUD.m_flTime + 4.5f;
			if ( cl_lan_announce && cl_lan_announce->value > 0.0f )
			{
				char nMsg[140];
				_snprintf( nMsg, sizeof( nMsg ) - 1, "%s: %s (%d-0)!",
					HUD_IsTR() ? "BAS DUSMAN" : "NEMESIS", ne->name, ne->deathsTo );
				nMsg[sizeof( nMsg ) - 1] = '\0';
				Vortex_ChatAnnounce( nMsg );
			}
		}
	}
}

void TacticalHUD_OnRoundReset( void )
{
	// Keep previous round's Combat Recap visible throughout freeze time (e.g. 3s)
	// until the new round actually starts!
	bool hasCombatData = ( g_iRoundKillLogCount > 0 || g_iRoundDmgTaken > 0 || g_iRoundArmorDmgTaken > 0 || g_bShowDeathSummary );
	if ( hasCombatData )
	{
		g_iPrevRecapKills = g_iRoundKills;
		g_iPrevRecapHS = g_iRoundHeadshots;
		g_iPrevRecapDmg = g_iRoundDmgTaken;
		g_iPrevRecapArmor = g_iRoundArmorDmgTaken;
		g_iPrevRecapHits = g_iRoundHitsTaken;
		g_bPrevRecapDead = g_bShowDeathSummary;
		strncpy( g_szPrevRecapKiller, g_szLastKiller, sizeof( g_szPrevRecapKiller ) - 1 );
		g_szPrevRecapKiller[sizeof( g_szPrevRecapKiller ) - 1] = '\0';
		strncpy( g_szPrevRecapWeapon, g_szLastWeapon, sizeof( g_szPrevRecapWeapon ) - 1 );
		g_szPrevRecapWeapon[sizeof( g_szPrevRecapWeapon ) - 1] = '\0';
		g_bPrevRecapDeathHS = g_bLastDeathHS;
		g_iPrevRecapLogCount = g_iRoundKillLogCount;
		for ( int i = 0; i < g_iRoundKillLogCount && i < MAX_ROUND_KILL_LOG; i++ )
			g_PrevRecapLog[i] = g_RoundKillLog[i];

		float ft = gEngfuncs.pfnGetCvarFloat( "mp_freezetime" );
		if ( ft < 2.5f ) ft = 3.2f;
		if ( ft > 12.0f ) ft = 12.0f;
		g_flPrevRecapStart = gHUD.m_flTime;
		g_flPrevRecapEnd = gHUD.m_flTime + ft + 0.35f;
	}
	else if ( g_flPrevRecapEnd > 0.0f && ( gHUD.m_flTime - g_flPrevRecapStart ) >= 1.8f )
	{
		// Second OnRoundReset fires when freeze time ends -> hide recap as action begins
		g_flPrevRecapEnd = -1.0f;
	}

	g_iKillStreak = 0;
	g_flKillStreakEnd = -1.0f;
	g_flHitmarkerEnd = -1.0f;
	g_flKillFlashEnd = -1.0f;
	g_bBombPlanted = false;
	g_iRoundKills = 0;
	g_iRoundHeadshots = 0;
	g_iRoundDmgTaken = 0;
	g_iRoundArmorDmgTaken = 0;
	g_iRoundHitsTaken = 0;
	g_iRoundKillLogCount = 0;
	g_bShowDeathSummary = false;
	g_flRoundEndRecapEnd = -1.0f;
	g_bInClutch = false;
	g_iClutchEnemies = 0;
	g_iClutchPeakEnemies = 0;
	g_flClutchStart = -1.0f;
	g_bRoundFirstBloodDone = false;
	memset( g_DmgArcs, 0, sizeof( g_DmgArcs ) );

	if ( cl_weapon_roulette && cl_weapon_roulette->value > 0.0f )
	{
		g_bRouletteWasEnabled = true;
		if ( g_flLastRouletteRollTime < 0.0f || ( gHUD.m_flTime - g_flLastRouletteRollTime ) > 12.0f || gHUD.m_flTime < g_flLastRouletteRollTime )
			Roulette_RollNext( gHUD.m_flTime );
	}

	if ( cl_chaos_mode && cl_chaos_mode->value > 0.0f )
	{
		g_bChaosWasEnabled = true;
		// Prevent double-roll when mp_freezetime ends (~3s after round start)
		if ( g_flLastChaosRollTime < 0.0f || ( gHUD.m_flTime - g_flLastChaosRollTime ) > 12.0f || gHUD.m_flTime < g_flLastChaosRollTime )
			Chaos_RollNextRule( gHUD.m_flTime );
	}
}

void TacticalHUD_OnBombPlanted( void )
{
	g_bBombPlanted = true;
	g_flBombPlantTime = gHUD.m_flTime;
	float mpC4 = gEngfuncs.pfnGetCvarFloat( "mp_c4timer" );
	if ( mpC4 >= 10.0f && mpC4 <= 120.0f )
		g_flBombTotalDuration = mpC4;
	else if ( cl_c4_duration && cl_c4_duration->value >= 10.0f )
		g_flBombTotalDuration = cl_c4_duration->value;
	else
		g_flBombTotalDuration = 45.0f;
}

void TacticalHUD_OnBombCleared( void )
{
	g_bBombPlanted = false;
}

int TacticalHUD_GetHudAlpha( int baseAlpha )
{
	if ( !TacticalHUD_IsModernHud() )
		return baseAlpha;
	return ( baseAlpha < 235 ) ? 235 : baseAlpha;
}

void TacticalHUD_DrawHudCard( int x, int y, int w, int h, bool alert )
{
	if ( !TacticalHUD_IsModernHud() || w <= 0 || h <= 0 )
		return;
	int ar = alert ? 255 : 245;
	int ag = alert ? 68  : 166;
	int ab = alert ? 82  : 35;
	DrawAlphaRect( (float)x, (float)y, (float)w, (float)h, 11, 14, 20, 210 );
	DrawBorderRect( (float)x, (float)y, (float)w, (float)h, 48, 60, 78, 185 );
	DrawAlphaRect( (float)x, (float)y, (float)w, 2.0f, ar, ag, ab, 240 );
}

void TacticalHUD_DrawBackPanels( float flTime )
{
	(void)flTime;
}

static void GetTeamScores( int &tScore, int &ctScore )
{
	tScore = 0;
	ctScore = 0;
	for ( int i = 1; i <= MAX_TEAMS; i++ )
	{
		if ( !g_TeamInfo[i].name[0] )
			continue;
		if ( !stricmp( g_TeamInfo[i].name, "TERRORIST" ) )
			tScore = g_TeamInfo[i].frags;
		else if ( !stricmp( g_TeamInfo[i].name, "CT" ) )
			ctScore = g_TeamInfo[i].frags;
	}
}

void TacticalHUD_DrawOverlays( float flTime )
{
	SyncInstantConsoleCvar();
	SyncCustomSkyCvar();

	// Track scope-in timestamp & jump timestamp for Trickshot Detector
	if ( gHUD.m_iFOV < 65 && g_iPrevFOV >= 65 )
		g_flLastScopeTime = flTime;
	g_iPrevFOV = gHUD.m_iFOV;
	if ( ( in_jump.state & 1 ) != 0 )
		g_flLastJumpTime = flTime;

	// Live toggle detection for Weapon Roulette Mode
	bool rouletteNow = ( cl_weapon_roulette && cl_weapon_roulette->value > 0.0f );
	if ( rouletteNow && !g_bRouletteWasEnabled )
	{
		g_bRouletteWasEnabled = true;
		Roulette_RollNext( flTime );
	}
	else if ( !rouletteNow && g_bRouletteWasEnabled )
	{
		Roulette_Stop();
	}
	if ( rouletteNow && g_iRouletteWeapon >= 0 && !g_iUser1 && gHUD.m_Health.m_iHealth > 0 )
	{
		Roulette_EnforceWeapon( flTime );
	}

	// Live toggle detection for Gun Game Mode
	bool ggNow = ( cl_gungame && cl_gungame->value > 0.0f );
	if ( ggNow && !g_bGunGameWasEnabled )
	{
		GunGame_Start( flTime );
	}
	else if ( !ggNow && g_bGunGameWasEnabled )
	{
		GunGame_Stop();
	}
	if ( ggNow && g_bGunGameVictory && g_flGunGameVictoryRestartAt > 0.0f && flTime >= g_flGunGameVictoryRestartAt )
	{
		GunGame_Start( flTime );
	}
	if ( ggNow && !g_bGunGameVictory && !g_iUser1 && gHUD.m_Health.m_iHealth > 0 )
	{
		GunGame_EnforceWeapon( flTime );
	}

	// Live toggle detection for Chaos Round Mode
	bool chaosNow = ( cl_chaos_mode && cl_chaos_mode->value > 0.0f );
	if ( chaosNow && !g_bChaosWasEnabled )
	{
		g_bChaosWasEnabled = true;
		Chaos_RollNextRule( flTime );
	}
	else if ( !chaosNow && g_bChaosWasEnabled )
	{
		g_bChaosWasEnabled = false;
		g_iChaosRule = -1;
		g_flChaosBannerEnd = -1.0f;
		Chaos_ResetPhysics();
	}
	if ( chaosNow && g_iChaosRule >= 0 && !g_iUser1 && gHUD.m_Health.m_iHealth > 0 )
		Chaos_EnforceWeaponLock( flTime );
	else if ( !chaosNow && cl_quick_mode && !g_iUser1 && gHUD.m_Health.m_iHealth > 0 )
	{
		int qm = (int)cl_quick_mode->value;
		if ( qm == 1 )
			Chaos_EnforceWeaponLockMode( flTime, CHAOS_WEAP_SNIPER_ONLY );
		else if ( qm == 2 )
			Chaos_EnforceWeaponLockMode( flTime, CHAOS_WEAP_KNIFE_ONLY );
	}

	// Eye-friendly dark flashbang replacement
	if ( cl_dark_flash && cl_dark_flash->value != 0.0f )
	{
		screenfade_t sf;
		gEngfuncs.pfnGetScreenFade( &sf );
		if ( sf.fadealpha > 0 && sf.fader >= 225 && sf.fadeg >= 225 && sf.fadeb >= 225 )
		{
			sf.fader = 14;
			sf.fadeg = 16;
			sf.fadeb = 22;
			gEngfuncs.pfnSetScreenFade( &sf );
		}
	}

	// Smooth FPS & Frame Time (ms) tracking
	if ( gHUD.m_flTimeDelta > 0.0001f && gHUD.m_flTimeDelta < 1.0f )
	{
		float inst = 1.0f / (float)gHUD.m_flTimeDelta;
		g_flSmoothFPS = g_flSmoothFPS * 0.92f + inst * 0.08f;
		g_flSmoothFrameMs = g_flSmoothFrameMs * 0.90f + ( (float)gHUD.m_flTimeDelta * 1000.0f ) * 0.10f;
	}

	const bool isModern = TacticalHUD_IsModernHud();
	const bool isPlaying = ( !g_iUser1 && ( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT ) ) );

	// --- UNIFIED PRO CS2-STYLE VECTOR HUD ---
	if ( isModern )
	{
		// 1. Top-Center Pro Match Header: [ T ]  [ MM:SS or C4 ]  [ CT ]
		int tScore = 0, ctScore = 0;
		GetTeamScores( tScore, ctScore );

		// Detect round win for MVP stinger sound & Round-End Combat Recap
		if ( g_iPrevTScore >= 0 && g_iPrevCTScore >= 0 )
		{
			bool tWon  = ( tScore > g_iPrevTScore );
			bool ctWon = ( ctScore > g_iPrevCTScore );
			if ( tWon || ctWon )
			{
				if ( g_iRoundKillLogCount > 0 || g_iRoundDmgTaken > 0 )
					g_flRoundEndRecapEnd = flTime + 5.5f;

				cl_entity_t *loc = gEngfuncs.GetLocalPlayer();
				int myTeam = ( loc && loc->index >= 1 && loc->index <= MAX_PLAYERS ) ? g_PlayerExtraInfo[loc->index].teamnumber : 0;
				bool ourWin = ( tWon && myTeam == 1 ) || ( ctWon && myTeam == 2 );
				if ( ourWin )
				{
					// Award CLUTCH KING or FLAWLESS medals on round win!
					bool tr = HUD_IsTR();
					bool canSay = ( cl_lan_announce && cl_lan_announce->value > 0.0f );
					if ( g_bInClutch && gHUD.m_Health.m_iHealth > 0 && g_iClutchPeakEnemies >= 1 )
					{
						char cSub[80];
						_snprintf( cSub, sizeof( cSub ) - 1, "1v%d %s", g_iClutchPeakEnemies, tr ? "CLUTCH KAZANILDI!" : "CLUTCH VICTORY!" );
						cSub[sizeof( cSub ) - 1] = '\0';
						TriggerMedalBanner( "CLUTCH KING!", cSub, 250, 204, 21, "rushvortex/medal_unlock.wav" );
						if ( canSay )
							Vortex_ChatShout( "CLUTCH KING!", cSub, true );
					}
					else if ( gHUD.m_Health.m_iHealth > 0 && g_iRoundDmgTaken == 0 && g_iRoundKills >= 2 )
					{
						char fSub[80];
						_snprintf( fSub, sizeof( fSub ) - 1, "%d Kill  |  0 %s", g_iRoundKills, tr ? "Hasar Alindi!" : "Damage Taken!" );
						fSub[sizeof( fSub ) - 1] = '\0';
						TriggerMedalBanner( tr ? "KUSURSUZ! (FLAWLESS)" : "FLAWLESS!", fSub, 52, 211, 153, "rushvortex/medal_unlock.wav" );
						if ( canSay )
							Vortex_ChatShout( "FLAWLESS!", fSub, true );
					}

					if ( cl_mvp_sound && cl_mvp_sound->value > 0.0f && !( cl_clutch_mode && cl_clutch_mode->value > 0.0f ) )
					{
						int kit = (int)cl_mvp_sound->value;
						PlaySound( ( kit == 2 ) ? "rushvortex/mvp_tactical.wav" : "rushvortex/mvp_cyber.wav", 0.72f );
						g_flMvpBannerEnd = flTime + 2.8f;
					}
				}
			}
		}
		g_iPrevTScore = tScore;
		g_iPrevCTScore = ctScore;

		float hy = 8.0f;
		float hh = 30.0f;
		float sideW = 46.0f;
		bool showC4 = ( cl_c4_timer && cl_c4_timer->value && g_bBombPlanted );
		float midW = showC4 ? 156.0f : 86.0f;
		float totalW = sideW + 2.0f + midW + 2.0f + sideW;
		float hx = ( ScreenWidth - totalW ) * 0.5f;

		// Left pill: T Score (Amber)
		DrawAlphaRect( hx, hy, sideW, hh, 11, 14, 20, 215 );
		DrawBorderRect( hx, hy, sideW, hh, 48, 60, 78, 185 );
		DrawAlphaRect( hx, hy, sideW, 2.0f, 245, 166, 35, 255 );
		float twT = MeasureVectorInt( tScore, 9.0f, 2.5f );
		DrawVectorInt( hx + ( sideW - twT ) * 0.5f, hy + 8.0f, 9.0f, 15.0f, 2.5f, 2.5f, tScore, 1, 245, 178, 60, 255 );

		// Center pill: Timer or C4 Countdown
		float mx = hx + sideW + 2.0f;
		DrawAlphaRect( mx, hy, midW, hh, 11, 14, 20, 225 );
		DrawBorderRect( mx, hy, midW, hh, 48, 60, 78, 195 );

		if ( showC4 )
		{
			float rem = g_flBombTotalDuration - ( flTime - g_flBombPlantTime );
			if ( rem <= 0.0f )
			{
				g_bBombPlanted = false;
			}
			else
			{
				float frac = bound( 0.0f, rem / g_flBombTotalDuration, 1.0f );
				int br = 245, bg = 166, bb = 35;
				if ( rem < 5.0f )
				{
					bool pulse = ( (int)( flTime * 8.0f ) & 1 ) != 0;
					br = 255; bg = pulse ? 40 : 120; bb = pulse ? 55 : 85;
				}
				else if ( rem < 10.0f )
				{
					br = 255; bg = 110; bb = 30;
				}
				DrawAlphaRect( mx, hy, midW, 2.0f, br, bg, bb, 255 );
				DrawAlphaRect( mx + 2.0f, hy + hh - 4.0f, ( midW - 4.0f ) * frac, 2.5f, br, bg, bb, 255 );

				char c4Buf[32];
				_snprintf( c4Buf, sizeof( c4Buf ) - 1, "C4  %.1fs", rem );
				c4Buf[sizeof( c4Buf ) - 1] = '\0';
				int cw = DrawUtils::ConsoleStringLen( c4Buf );
				DrawUtils::SetConsoleTextColor( br / 255.0f, bg / 255.0f, bb / 255.0f );
				DrawUtils::DrawConsoleString( (int)( mx + ( midW - cw ) * 0.5f ), (int)( hy + 7.0f ), c4Buf );
			}
		}
		else if ( g_bHudHasTimer )
		{
			bool urgent = ( g_iHudTimerMin == 0 && g_iHudTimerSec <= 10 );
			int tr = urgent ? 255 : 242;
			int tg = urgent ? 68  : 246;
			int tb = urgent ? 82  : 252;
			DrawAlphaRect( mx, hy, midW, 2.0f, urgent ? 255 : 142, urgent ? 68 : 158, urgent ? 82 : 180, 220 );

			float clockW = 9.0f * 4 + 2.0f * 2 + 7.0f; // MM:SS
			float cx0 = mx + ( midW - clockW ) * 0.5f;
			DrawVectorInt( cx0, hy + 8.0f, 9.0f, 15.0f, 2.4f, 2.0f, g_iHudTimerMin, 2, tr, tg, tb, 255 );
			DrawVectorColon( cx0 + 22.0f, hy + 8.0f, 15.0f, 2.5f, tr, tg, tb, 255 );
			DrawVectorInt( cx0 + 27.0f, hy + 8.0f, 9.0f, 15.0f, 2.4f, 2.0f, g_iHudTimerSec, 2, tr, tg, tb, 255 );
		}

		// Right pill: CT Score (Blue)
		float rx = mx + midW + 2.0f;
		DrawAlphaRect( rx, hy, sideW, hh, 11, 14, 20, 215 );
		DrawBorderRect( rx, hy, sideW, hh, 48, 60, 78, 185 );
		DrawAlphaRect( rx, hy, sideW, 2.0f, 74, 158, 255, 255 );
		float twCT = MeasureVectorInt( ctScore, 9.0f, 2.5f );
		DrawVectorInt( rx + ( sideW - twCT ) * 0.5f, hy + 8.0f, 9.0f, 15.0f, 2.5f, 2.5f, ctScore, 1, 95, 175, 255, 255 );

		// 2. Bottom-Left Unified Pro Vitals Card (HP | Armor)
		if ( isPlaying && !( gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH ) )
		{
			float vx = 18.0f;
			float vy = (float)( ScreenHeight - 66 );
			float vw = 266.0f;
			float vh = 48.0f;

			int hp = bound( 0, g_iHudHealth, 999 );
			int ap = bound( 0, g_iHudArmor, 999 );
			bool lowHp = ( hp > 0 && hp <= 25 );
			bool pulse = lowHp && ( ( (int)( flTime * 6.0f ) & 1 ) != 0 );

			DrawAlphaRect( vx, vy, vw, vh, 11, 14, 20, 215 );
			DrawBorderRect( vx, vy, vw, vh, lowHp ? 255 : 48, lowHp ? 68 : 60, lowHp ? 82 : 78, 195 );
			DrawAlphaRect( vx, vy, vw, 2.0f, lowHp ? 255 : 245, lowHp ? 68 : 166, lowHp ? 82 : 35, 235 );

			// HP Section
			int hpR = lowHp ? 255 : ( hp <= 50 ? 245 : 242 );
			int hpG = lowHp ? ( pulse ? 120 : 68 ) : ( hp <= 50 ? 185 : 246 );
			int hpB = lowHp ? ( pulse ? 120 : 82 ) : ( hp <= 50 ? 55  : 252 );
			int icR = lowHp ? 255 : ( hp <= 50 ? 245 : 74 );
			int icG = lowHp ? 68  : ( hp <= 50 ? 185 : 222 );
			int icB = lowHp ? 82  : ( hp <= 50 ? 55  : 128 );

			DrawVectorCrossIcon( vx + 14.0f, vy + 15.0f, 16.0f, icR, icG, icB, 255 );
			float hpW = MeasureVectorInt( hp, 13.0f, 3.0f );
			DrawVectorInt( vx + 118.0f - hpW, vy + 11.0f, 13.0f, 22.0f, 3.2f, 3.0f, hp, 1, hpR, hpG, hpB, 255 );

			// HP Progress bar
			float hpFrac = bound( 0.0f, hp / 100.0f, 1.0f );
			DrawAlphaRect( vx + 10.0f, vy + vh - 7.0f, 112.0f, 3.0f, 28, 36, 48, 220 );
			DrawAlphaRect( vx + 10.0f, vy + vh - 7.0f, 112.0f * hpFrac, 3.0f, icR, icG, icB, 255 );

			// Vertical divider
			DrawAlphaRect( vx + 132.0f, vy + 9.0f, 1.0f, vh - 18.0f, 52, 65, 84, 180 );

			// Armor Section
			int apR = ap > 0 ? 242 : 110;
			int apG = ap > 0 ? 246 : 122;
			int apB = ap > 0 ? 252 : 140;
			int shR = ap > 0 ? 74  : 90;
			int shG = ap > 0 ? 158 : 102;
			int shB = ap > 0 ? 255 : 120;

			DrawVectorShieldIcon( vx + 148.0f, vy + 14.0f, 17.0f, g_bHudHasHelmet && ap > 0, shR, shG, shB, 255 );
			float apW = MeasureVectorInt( ap, 13.0f, 3.0f );
			DrawVectorInt( vx + 252.0f - apW, vy + 11.0f, 13.0f, 22.0f, 3.2f, 3.0f, ap, 1, apR, apG, apB, 255 );

			// Armor Progress bar
			float apFrac = bound( 0.0f, ap / 100.0f, 1.0f );
			DrawAlphaRect( vx + 144.0f, vy + vh - 7.0f, 112.0f, 3.0f, 28, 36, 48, 220 );
			DrawAlphaRect( vx + 144.0f, vy + vh - 7.0f, 112.0f * apFrac, 3.0f, 74, 158, 255, 255 );
		}

		// 3. Bottom-Right Unified Pro Economy & Ammo Cluster
		if ( isPlaying && !( gHUD.m_iHideHUDDisplay & HIDEHUD_MONEY ) )
		{
			float mw = 136.0f;
			float mh = 26.0f;
			float mxPos = (float)( ScreenWidth - 18 ) - mw;
			float myPos = (float)( ScreenHeight - 98 );

			DrawAlphaRect( mxPos, myPos, mw, mh, 11, 14, 20, 210 );
			DrawBorderRect( mxPos, myPos, mw, mh, 48, 60, 78, 185 );
			DrawAlphaRect( mxPos, myPos, mw, 2.0f, 74, 222, 128, 235 );

			DrawDollarIcon( mxPos + 12.0f, myPos + 7.0f, 8.0f, 13.0f, 2.0f, 74, 222, 128, 255 );
			float monW = MeasureVectorInt( g_iHudMoney, 9.0f, 2.5f );
			DrawVectorInt( mxPos + mw - 12.0f - monW, myPos + 7.0f, 9.0f, 13.0f, 2.2f, 2.5f, g_iHudMoney, 1, 115, 235, 155, 255 );

			if ( g_iHudMoneyDelta != 0 && g_flHudMoneyFade > 0.0f )
			{
				char dBuf[24];
				_snprintf( dBuf, sizeof( dBuf ) - 1, "%s$%d", g_iHudMoneyDelta > 0 ? "+" : "-", g_iHudMoneyDelta > 0 ? g_iHudMoneyDelta : -g_iHudMoneyDelta );
				dBuf[sizeof( dBuf ) - 1] = '\0';
				int dw = DrawUtils::ConsoleStringLen( dBuf );
				if ( g_iHudMoneyDelta > 0 )
					DrawUtils::SetConsoleTextColor( 0.29f, 0.87f, 0.50f );
				else
					DrawUtils::SetConsoleTextColor( 1.0f, 0.30f, 0.34f );
				DrawUtils::DrawConsoleString( (int)( mxPos - dw - 8.0f ), (int)( myPos + 6.0f ), dBuf );
			}
		}

		if ( isPlaying && !( gHUD.m_iHideHUDDisplay & HIDEHUD_WEAPONS ) )
		{
			float aw = 220.0f;
			float ah = 48.0f;
			float ax = (float)( ScreenWidth - 18 ) - aw;
			float ay = (float)( ScreenHeight - 66 );

			bool lowAmmo = ( g_bHudHasAmmo && g_iHudClip >= 0 && g_iHudClip <= 3 );

			DrawAlphaRect( ax, ay, aw, ah, 11, 14, 20, 215 );
			DrawBorderRect( ax, ay, aw, ah, lowAmmo ? 255 : 48, lowAmmo ? 68 : 60, lowAmmo ? 82 : 78, 195 );
			DrawAlphaRect( ax, ay, aw, 2.0f, lowAmmo ? 255 : 245, lowAmmo ? 68 : 166, lowAmmo ? 82 : 35, 235 );

			if ( g_bHudHasAmmo && g_iHudClip >= 0 )
			{
				int cr = lowAmmo ? 255 : 242;
				int cg = lowAmmo ? 68  : 246;
				int cb = lowAmmo ? 82  : 252;

				float clipW = MeasureVectorInt( g_iHudClip, 14.0f, 3.0f );
				float resW  = MeasureVectorInt( g_iHudReserve, 10.0f, 2.5f );
				float rightEdge = ax + aw - 16.0f;
				float resX = rightEdge - resW;
				float divX = resX - 14.0f;
				float clipX = divX - 12.0f - clipW;

				DrawVectorInt( clipX, ay + 10.0f, 14.0f, 24.0f, 3.4f, 3.0f, g_iHudClip, 1, cr, cg, cb, 255 );
				DrawAlphaRect( divX, ay + 14.0f, 2.0f, 18.0f, 92, 108, 130, 200 );
				DrawVectorInt( resX, ay + 14.0f, 10.0f, 17.0f, 2.4f, 2.5f, g_iHudReserve, 1, 165, 180, 200, 255 );

				float maxC = ( g_iHudMaxClip > 0 ) ? (float)g_iHudMaxClip : 30.0f;
				float amFrac = bound( 0.0f, g_iHudClip / maxC, 1.0f );
				DrawAlphaRect( ax + 12.0f, ay + ah - 7.0f, aw - 24.0f, 3.0f, 28, 36, 48, 220 );
				DrawAlphaRect( ax + 12.0f, ay + ah - 7.0f, ( aw - 24.0f ) * amFrac, 3.0f,
					lowAmmo ? 255 : 245, lowAmmo ? 68 : 166, lowAmmo ? 82 : 35, 255 );
			}
			else if ( g_bHudHasAmmo )
			{
				float resW = MeasureVectorInt( g_iHudReserve, 14.0f, 3.0f );
				DrawVectorInt( ax + ( aw - resW ) * 0.5f, ay + 10.0f, 14.0f, 24.0f, 3.4f, 3.0f, g_iHudReserve, 1, 242, 246, 252, 255 );
			}
			else
			{
				const char *tag = HTR( "MELEE / EQUIP", "BICAK / EKIPMAN" );
				int tw = DrawUtils::ConsoleStringLen( tag );
				DrawUtils::SetConsoleTextColor( 0.62f, 0.70f, 0.80f );
				DrawUtils::DrawConsoleString( (int)( ax + ( aw - tw ) * 0.5f ), (int)( ay + 16.0f ), tag );
			}
		}
	}

	// --- Top-Left Unified Info Stack (below radar, zero duplicate FPS boxes) ---
	int topLeftY = isModern ? 150 : 12;
	const bool showPerf = ( cl_perf_overlay && cl_perf_overlay->value != 0.0f );
	const bool showBrand = ( cl_hud_stats && cl_hud_stats->value != 0.0f );

	if ( showPerf )
	{
		int pingMs = 0;
		cl_entity_t *localEnt = gEngfuncs.GetLocalPlayer();
		if ( localEnt && localEnt->index >= 1 && localEnt->index <= MAX_PLAYERS )
		{
			gEngfuncs.pfnGetPlayerInfo( localEnt->index, &g_PlayerInfoList[localEnt->index] );
			pingMs = g_PlayerInfoList[localEnt->index].ping;
		}
		if ( pingMs < 0 ) pingMs = 0;

		int fpsInt = (int)( g_flSmoothFPS + 0.5f );
		char perfBuf[112];
		if ( showBrand )
			_snprintf( perfBuf, sizeof( perfBuf ) - 1, "%d FPS  |  %.1f ms  |  %d PING  |  rushVORTEX", fpsInt, g_flSmoothFrameMs, pingMs );
		else
			_snprintf( perfBuf, sizeof( perfBuf ) - 1, "%d FPS  |  %.1f ms  |  %d PING", fpsInt, g_flSmoothFrameMs, pingMs );
		perfBuf[sizeof( perfBuf ) - 1] = '\0';

		int tw = DrawUtils::ConsoleStringLen( perfBuf );
		int boxW = tw + 20;
		int boxH = 20;
		int bx = 12;
		int by = topLeftY;

		int ar = 34, ag = 197, ab = 94; // Emerald (>= 120 FPS)
		if ( fpsInt < 60 )       { ar = 239; ag = 68;  ab = 68;  } // Red
		else if ( fpsInt < 120 ) { ar = 245; ag = 166; ab = 35;  } // Amber

		DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 11, 14, 20, 195 );
		DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, 48, 60, 78, 165 );
		DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)boxH, ar, ag, ab, 255 );

		DrawUtils::SetConsoleTextColor( 0.88f, 0.94f, 0.98f );
		DrawUtils::DrawConsoleString( bx + 10, by + 3, perfBuf );
		topLeftY += 24;
	}
	else if ( showBrand )
	{
		char statsBuf[64];
		_snprintf( statsBuf, sizeof( statsBuf ) - 1, "%d FPS  |  rushVORTEX", (int)( g_flSmoothFPS + 0.5f ) );
		statsBuf[sizeof( statsBuf ) - 1] = '\0';

		int tw = DrawUtils::ConsoleStringLen( statsBuf );
		int boxW = tw + 20;
		int boxH = 20;
		int bx = 12;
		int by = topLeftY;

		DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 11, 14, 20, 195 );
		DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, 48, 60, 78, 165 );
		DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)boxH, 245, 166, 35, 255 );

		DrawUtils::SetConsoleTextColor( 0.90f, 0.93f, 0.97f );
		DrawUtils::DrawConsoleString( bx + 10, by + 3, statsBuf );
		topLeftY += 24;
	}

	// --- Clutch Focus Mode Indicator Pill ---
	if ( cl_clutch_mode && cl_clutch_mode->value > 0.0f )
	{
		const char *cTxt = HTR( "CLUTCH FOCUS ON", "CLUTCH ODAK ACIK" );
		int tw = DrawUtils::ConsoleStringLen( cTxt );
		int boxW = tw + 20;
		int boxH = 20;
		int bx = 12;
		int by = topLeftY;

		DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 32, 22, 10, 195 );
		DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, 245, 166, 35, 210 );
		DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)boxH, 245, 166, 35, 255 );
		DrawUtils::SetConsoleTextColor( 1.0f, 0.82f, 0.35f );
		DrawUtils::DrawConsoleString( bx + 10, by + 3, cTxt );
		topLeftY += 24;
	}

	// --- Toggleable Live K/D & HS% Counter ---
	if ( cl_kd_overlay && cl_kd_overlay->value > 0.0f )
	{
		int frags = g_iTotalKills;
		int deaths = 0;
		cl_entity_t *loc = gEngfuncs.GetLocalPlayer();
		if ( loc && loc->index >= 1 && loc->index <= MAX_PLAYERS )
		{
			frags  = g_PlayerExtraInfo[loc->index].frags;
			deaths = g_PlayerExtraInfo[loc->index].deaths;
			if ( frags == 0 && deaths == 0 )
			{
				g_iTotalKills = 0;
				g_iTotalHeadshots = 0;
			}
		}
		if ( frags < 0 ) frags = 0;
		if ( deaths < 0 ) deaths = 0;
		float kd = ( deaths > 0 ) ? ( (float)frags / (float)deaths ) : (float)frags;
		int hsPct = ( g_iTotalKills > 0 ) ? ( ( g_iTotalHeadshots * 100 ) / g_iTotalKills ) : 0;
		if ( hsPct > 100 ) hsPct = 100;

		char kdBuf[96];
		_snprintf( kdBuf, sizeof( kdBuf ) - 1, "K/D %d/%d (%.2f)  |  HS %d%%", frags, deaths, kd, hsPct );
		kdBuf[sizeof( kdBuf ) - 1] = '\0';

		int tw = DrawUtils::ConsoleStringLen( kdBuf );
		int boxW = tw + 20;
		int boxH = 20;
		int bx = 12;
		int by = topLeftY;

		DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 11, 14, 20, 195 );
		DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, 48, 60, 78, 165 );
		DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)boxH, 56, 189, 248, 255 );
		DrawUtils::SetConsoleTextColor( 0.85f, 0.94f, 1.0f );
		DrawUtils::DrawConsoleString( bx + 10, by + 3, kdBuf );
		topLeftY += 24;
	}

	// --- Active Weapon Roulette Pill & Banner ---
	if ( rouletteNow && g_iRouletteWeapon >= 0 && g_iRouletteWeapon < NUM_ROULETTE_WEAPONS )
	{
		const RouletteWeapon &rw = g_RouletteWeapons[g_iRouletteWeapon];
		char rPill[96];
		_snprintf( rPill, sizeof( rPill ) - 1, "%s: %s", HTR( "ROULETTE", "RULET" ), rw.displayName );
		rPill[sizeof( rPill ) - 1] = '\0';

		int tw = DrawUtils::ConsoleStringLen( rPill );
		int boxW = tw + 20;
		int boxH = 20;
		int bx = 12;
		int by = topLeftY;

		DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 14, 14, 24, 205 );
		DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, rw.r, rw.g, rw.b, 215 );
		DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)boxH, rw.r, rw.g, rw.b, 255 );
		DrawUtils::SetConsoleTextColor( rw.r / 255.0f, rw.g / 255.0f, rw.b / 255.0f );
		DrawUtils::DrawConsoleString( bx + 10, by + 3, rPill );
		topLeftY += 24;

		if ( flTime < g_flRouletteBannerEnd )
		{
			char rTitle[80], rSub[80];
			_snprintf( rTitle, sizeof( rTitle ) - 1, "%s  |  %s", HTR( "WEAPON ROULETTE", "SILAH RULETI" ), rw.displayName );
			_snprintf( rSub, sizeof( rSub ) - 1, "%s", HTR( "Random weapon locked for this round! (Buying Disabled)", "Bu raund sansina bu silah cikti! (Satin alma kapali)" ) );
			rTitle[sizeof( rTitle ) - 1] = '\0';
			rSub[sizeof( rSub ) - 1] = '\0';

			int tw1 = DrawUtils::ConsoleStringLen( rTitle );
			int tw2 = DrawUtils::ConsoleStringLen( rSub );
			int bw = ( ( tw1 > tw2 ) ? tw1 : tw2 ) + 48;
			int bh = 46;
			int bbx = ( ScreenWidth - bw ) / 2;
			int bby = 104;
			float rem = g_flRouletteBannerEnd - flTime;
			float fade = ( rem < 0.6f ) ? bound( 0.0f, rem / 0.6f, 1.0f ) : 1.0f;

			DrawAlphaRect( (float)bbx, (float)bby, (float)bw, (float)bh, 12, 14, 24, (int)( 218.0f * fade ) );
			DrawBorderRect( (float)bbx, (float)bby, (float)bw, (float)bh, rw.r, rw.g, rw.b, (int)( 240.0f * fade ) );
			DrawAlphaRect( (float)bbx, (float)bby, (float)bw, 2.0f, rw.r, rw.g, rw.b, (int)( 255.0f * fade ) );
			DrawAlphaRect( (float)bbx, (float)( bby + bh - 2 ), (float)bw, 2.0f, rw.r, rw.g, rw.b, (int)( 255.0f * fade ) );

			DrawUtils::SetConsoleTextColor( rw.r / 255.0f, rw.g / 255.0f, rw.b / 255.0f );
			DrawUtils::DrawConsoleString( bbx + ( bw - tw1 ) / 2, bby + 8, rTitle );
			DrawUtils::SetConsoleTextColor( 0.90f, 0.93f, 0.98f );
			DrawUtils::DrawConsoleString( bbx + ( bw - tw2 ) / 2, bby + 26, rSub );
		}
	}

	// --- Trickshot & Medal Unlocked Neon Banner ---
	if ( flTime < g_flMedalEnd && g_szMedalTitle[0] )
	{
		float age = flTime - g_flMedalStart;
		float rem = g_flMedalEnd - flTime;
		float enterT = bound( 0.0f, age / 0.16f, 1.0f );
		float easeOut = 1.0f - ( 1.0f - enterT ) * ( 1.0f - enterT );
		float fade = ( rem < 0.55f ) ? bound( 0.0f, rem / 0.55f, 1.0f ) : 1.0f;

		int tw1 = DrawUtils::ConsoleStringLen( g_szMedalTitle );
		int tw2 = DrawUtils::ConsoleStringLen( g_szMedalSub );
		int bw = ( ( tw1 > tw2 ) ? tw1 : tw2 ) + 56;
		if ( bw < 220 ) bw = 220;
		int bh = 48;
		int bx = ( ScreenWidth - bw ) / 2;
		int by = 160 - (int)( ( 1.0f - easeOut ) * 16.0f );

		DrawAlphaRect( (float)bx, (float)by, (float)bw, (float)bh, 12, 14, 22, (int)( 224.0f * fade ) );
		DrawBorderRect( (float)bx, (float)by, (float)bw, (float)bh, g_iMedalR, g_iMedalG, g_iMedalB, (int)( 245.0f * fade ) );
		DrawAlphaRect( (float)bx, (float)by, (float)bw, 2.5f, g_iMedalR, g_iMedalG, g_iMedalB, (int)( 255.0f * fade ) );
		DrawAlphaRect( (float)bx, (float)by, 4.0f, (float)bh, g_iMedalR, g_iMedalG, g_iMedalB, (int)( 255.0f * fade ) );
		DrawAlphaRect( (float)( bx + bw - 4 ), (float)by, 4.0f, (float)bh, g_iMedalR, g_iMedalG, g_iMedalB, (int)( 255.0f * fade ) );

		DrawUtils::SetConsoleTextColor( g_iMedalR / 255.0f, g_iMedalG / 255.0f, g_iMedalB / 255.0f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw1 ) / 2, by + 8, g_szMedalTitle );
		DrawUtils::SetConsoleTextColor( 0.92f, 0.95f, 0.99f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw2 ) / 2, by + 27, g_szMedalSub );
	}

	// --- Active Gun Game Level & Progress Pill (Top-Left) ---
	if ( ggNow )
	{
		int lvl = bound( 0, g_iGunGameLevel, NUM_GUNGAME_STAGES - 1 );
		const GunGameStage &st = g_GunGameStages[lvl];
		char ggPill[112];
		if ( g_bGunGameVictory )
		{
			_snprintf( ggPill, sizeof( ggPill ) - 1, "%s", HTR( "GUN GAME: VICTORY!", "SILAH YARISI: ZAFER!" ) );
		}
		else if ( lvl + 1 < NUM_GUNGAME_STAGES )
		{
			_snprintf( ggPill, sizeof( ggPill ) - 1, "%s %d/%d  |  %s (%d/%d)  ->  %s",
				HTR( "GUN GAME", "SILAH YARISI" ), lvl + 1, NUM_GUNGAME_STAGES,
				st.displayName, g_iGunGameStageKills, st.killsNeeded, g_GunGameStages[lvl + 1].displayName );
		}
		else
		{
			_snprintf( ggPill, sizeof( ggPill ) - 1, "%s %d/%d  |  %s (1 KILL = WIN!)",
				HTR( "GUN GAME", "SILAH YARISI" ), NUM_GUNGAME_STAGES, NUM_GUNGAME_STAGES, st.displayName );
		}
		ggPill[sizeof( ggPill ) - 1] = '\0';

		int tw = DrawUtils::ConsoleStringLen( ggPill );
		int boxW = tw + 20;
		int boxH = 24;
		int bx = 12;
		int by = topLeftY;

		DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 16, 18, 28, 212 );
		DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, 245, 166, 35, 220 );
		DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)boxH, 245, 166, 35, 255 );
		float ggFrac = g_bGunGameVictory ? 1.0f : ( (float)( lvl + 1 ) / (float)NUM_GUNGAME_STAGES );
		DrawAlphaRect( (float)( bx + 4 ), (float)( by + boxH - 4 ), (float)( ( boxW - 8 ) * ggFrac ), 2.5f, 74, 222, 128, 245 );
		DrawUtils::SetConsoleTextColor( 1.0f, 0.84f, 0.35f );
		DrawUtils::DrawConsoleString( bx + 10, by + 3, ggPill );
		topLeftY += 28;
	}

	// --- Gun Game Level Up / Victory Center Banner ---
	if ( ggNow && flTime < g_flGunGameBannerEnd )
	{
		int lvl = bound( 0, g_iGunGameLevel, NUM_GUNGAME_STAGES - 1 );
		const GunGameStage &st = g_GunGameStages[lvl];
		char gTitle[96], gSub[96];
		int gr = 245, gg = 166, gb = 35;
		if ( g_bGunGameVictory )
		{
			gr = 250; gg = 204; gb = 21;
			_snprintf( gTitle, sizeof( gTitle ) - 1, "*** %s: %s ***",
				HTR( "GUN GAME WINNER", "SILAH YARISI KAZANANI" ),
				g_szGunGameWinner[0] ? g_szGunGameWinner : "Player" );
			_snprintf( gSub, sizeof( gSub ) - 1, "%s",
				HTR( "Finished all 25 levels (GOLDEN KNIFE)! New match in 6s...", "25 seviyenin tamamini bitirdi (ALTIN BICAK)! Yeni mac 6sn sonra..." ) );
		}
		else
		{
			gr = 56; gg = 189; gb = 248;
			_snprintf( gTitle, sizeof( gTitle ) - 1, "%s  [%d/%d]  |  %s",
				HTR( "GUN GAME LEVEL", "SILAH SEVIYESI" ), lvl + 1, NUM_GUNGAME_STAGES, st.displayName );
			if ( lvl + 1 < NUM_GUNGAME_STAGES )
				_snprintf( gSub, sizeof( gSub ) - 1, "%s: %s", HTR( "Next Weapon", "Sonraki Silah" ), g_GunGameStages[lvl + 1].displayName );
			else
				_snprintf( gSub, sizeof( gSub ) - 1, "%s", HTR( "FINAL LEVEL! Get a Knife Kill to WIN!", "SON SEVIYE! Kazanmak icin Bicakla Oldur!" ) );
		}
		gTitle[sizeof( gTitle ) - 1] = '\0';
		gSub[sizeof( gSub ) - 1] = '\0';

		int tw1 = DrawUtils::ConsoleStringLen( gTitle );
		int tw2 = DrawUtils::ConsoleStringLen( gSub );
		int bw = ( ( tw1 > tw2 ) ? tw1 : tw2 ) + 48;
		int bh = 46;
		int bx = ( ScreenWidth - bw ) / 2;
		int by = 104;
		float rem = g_flGunGameBannerEnd - flTime;
		float fade = ( rem < 0.6f ) ? bound( 0.0f, rem / 0.6f, 1.0f ) : 1.0f;

		DrawAlphaRect( (float)bx, (float)by, (float)bw, (float)bh, 11, 16, 26, (int)( 220.0f * fade ) );
		DrawBorderRect( (float)bx, (float)by, (float)bw, (float)bh, gr, gg, gb, (int)( 240.0f * fade ) );
		DrawAlphaRect( (float)bx, (float)by, (float)bw, 2.0f, gr, gg, gb, (int)( 255.0f * fade ) );
		DrawAlphaRect( (float)bx, (float)( by + bh - 2 ), (float)bw, 2.0f, gr, gg, gb, (int)( 255.0f * fade ) );

		DrawUtils::SetConsoleTextColor( gr / 255.0f, gg / 255.0f, gb / 255.0f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw1 ) / 2, by + 8, gTitle );
		DrawUtils::SetConsoleTextColor( 0.90f, 0.94f, 0.98f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw2 ) / 2, by + 26, gSub );
	}

	// --- Active Quick Mode Pill (AWP Arena / Knife + Bhop) ---
	if ( !chaosNow && cl_quick_mode && cl_quick_mode->value > 0.5f )
	{
		int qm = (int)cl_quick_mode->value;
		const char *qTxt = ( qm == 1 ) ? HTR( "MODE: AWP ARENA", "MOD: AWP ARENA" )
			: ( qm == 2 ? HTR( "MODE: KNIFE + BHOP", "MOD: BICAK + BHOP" ) : HTR( "MODE: 1v5 CLUTCH", "MOD: 1v5 CLUTCH" ) );
		int qr = ( qm == 1 ) ? 245 : ( qm == 2 ? 56 : 239 );
		int qg = ( qm == 1 ) ? 166 : ( qm == 2 ? 189 : 68 );
		int qb = ( qm == 1 ) ? 35  : ( qm == 2 ? 248 : 68 );

		int tw = DrawUtils::ConsoleStringLen( qTxt );
		int boxW = tw + 20;
		int boxH = 20;
		int bx = 12;
		int by = topLeftY;

		DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 14, 16, 24, 200 );
		DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, qr, qg, qb, 210 );
		DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)boxH, qr, qg, qb, 255 );
		DrawUtils::SetConsoleTextColor( qr / 255.0f, qg / 255.0f, qb / 255.0f );
		DrawUtils::DrawConsoleString( bx + 10, by + 3, qTxt );
		topLeftY += 24;
	}

	// --- Active Chaos Round Rule Pill (Top-Left) ---
	if ( chaosNow && g_iChaosRule >= 0 && g_iChaosRule < NUM_CHAOS_RULES )
	{
		const ChaosRule &cr = g_ChaosRules[g_iChaosRule];
		const char *cTitle = HUD_IsTR() ? cr.titleTR : cr.titleEN;
		char cPill[64];
		_snprintf( cPill, sizeof( cPill ) - 1, "%s: %s", HTR( "CHAOS", "KAOS" ), cTitle );
		cPill[sizeof( cPill ) - 1] = '\0';

		int tw = DrawUtils::ConsoleStringLen( cPill );
		int boxW = tw + 20;
		int boxH = 20;
		int bx = 12;
		int by = topLeftY;

		DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 16, 12, 26, 200 );
		DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, cr.r, cr.g, cr.b, 205 );
		DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)boxH, cr.r, cr.g, cr.b, 255 );
		DrawUtils::SetConsoleTextColor( cr.r / 255.0f, cr.g / 255.0f, cr.b / 255.0f );
		DrawUtils::DrawConsoleString( bx + 10, by + 3, cPill );
		topLeftY += 24;
	}

	// --- Active Nemesis Pill (Top-Left, if someone is dominating you 3+ in a row) ---
	{
		const NemesisEntry *topNem = NULL;
		for ( int i = 0; i < g_iNemesisCount; i++ )
		{
			if ( g_NemesisList[i].isNemesis && ( !topNem || g_NemesisList[i].deathsTo > topNem->deathsTo ) )
				topNem = &g_NemesisList[i];
		}
		if ( topNem )
		{
			char nPill[96];
			_snprintf( nPill, sizeof( nPill ) - 1, "%s: %s (%d)", HTR( "NEMESIS", "BAS DUSMAN" ), topNem->name, topNem->deathsTo );
			nPill[sizeof( nPill ) - 1] = '\0';
			int tw = DrawUtils::ConsoleStringLen( nPill );
			int boxW = tw + 20;
			int boxH = 20;
			int bx = 12;
			int by = topLeftY;

			DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 32, 10, 14, 205 );
			DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, 239, 68, 68, 220 );
			DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)boxH, 239, 68, 68, 255 );
			DrawUtils::SetConsoleTextColor( 1.0f, 0.42f, 0.45f );
			DrawUtils::DrawConsoleString( bx + 10, by + 3, nPill );
			topLeftY += 24;
		}
	}

	// --- Nemesis / Revenge Dramatic Banner ---
	if ( flTime < g_flNemesisBannerEnd && g_szNemesisBannerName[0] )
	{
		bool tr = HUD_IsTR();
		char nTitle[96], nSub[96];
		int nr, ng, nb;
		if ( g_bNemesisBannerIsRevenge )
		{
			nr = 245; ng = 186; nb = 45; // Gold
			_snprintf( nTitle, sizeof( nTitle ) - 1, "%s  |  %s", tr ? "INTIKAM ALINDI!" : "REVENGE!", g_szNemesisBannerName );
			_snprintf( nSub,   sizeof( nSub ) - 1,   "%s", tr ? "Bas dusman serisi sona erdi! Hesap kapandi!" : "Nemesis streak ended! Payback complete!" );
		}
		else
		{
			nr = 239; ng = 68; nb = 68; // Crimson
			_snprintf( nTitle, sizeof( nTitle ) - 1, "%s  |  %s (%d-0)", tr ? "BAS DUSMAN" : "NEMESIS", g_szNemesisBannerName, g_iNemesisBannerCount );
			_snprintf( nSub,   sizeof( nSub ) - 1,   "%s", tr ? "Seni ust uste vurdu! Intikamini al!" : "Dominating you! Eliminate them for REVENGE!" );
		}
		nTitle[sizeof( nTitle ) - 1] = '\0';
		nSub[sizeof( nSub ) - 1] = '\0';

		int tw1 = DrawUtils::ConsoleStringLen( nTitle );
		int tw2 = DrawUtils::ConsoleStringLen( nSub );
		int bw = ( ( tw1 > tw2 ) ? tw1 : tw2 ) + 48;
		int bh = 46;
		int bx = ( ScreenWidth - bw ) / 2;
		int by = ( chaosNow && flTime < g_flChaosBannerEnd ) ? 156 : 104;

		float rem = g_flNemesisBannerEnd - flTime;
		float fade = ( rem < 0.7f ) ? bound( 0.0f, rem / 0.7f, 1.0f ) : 1.0f;
		DrawAlphaRect( (float)bx, (float)by, (float)bw, (float)bh, g_bNemesisBannerIsRevenge ? 22 : 28, 12, 14, (int)( 218.0f * fade ) );
		DrawBorderRect( (float)bx, (float)by, (float)bw, (float)bh, nr, ng, nb, (int)( 240.0f * fade ) );
		DrawAlphaRect( (float)bx, (float)by, (float)bw, 2.0f, nr, ng, nb, (int)( 255.0f * fade ) );
		DrawAlphaRect( (float)bx, (float)( by + bh - 2 ), (float)bw, 2.0f, nr, ng, nb, (int)( 255.0f * fade ) );

		DrawUtils::SetConsoleTextColor( nr / 255.0f, ng / 255.0f, nb / 255.0f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw1 ) / 2, by + 8, nTitle );
		DrawUtils::SetConsoleTextColor( 0.92f, 0.94f, 0.98f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw2 ) / 2, by + 26, nSub );
	}

	// --- Chaos Round Start Neon Announcement Banner (Center-Top) ---
	if ( chaosNow && g_iChaosRule >= 0 && g_iChaosRule < NUM_CHAOS_RULES && flTime < g_flChaosBannerEnd )
	{
		const ChaosRule &cr = g_ChaosRules[g_iChaosRule];
		const char *cTitle = HUD_IsTR() ? cr.titleTR : cr.titleEN;
		const char *cSub   = HUD_IsTR() ? cr.subTR   : cr.subEN;
		char titleBuf[80];
		_snprintf( titleBuf, sizeof( titleBuf ) - 1, "%s  |  %s", HTR( "CHAOS ROUND", "KAOS RAUNDU" ), cTitle );
		titleBuf[sizeof( titleBuf ) - 1] = '\0';

		int tw1 = DrawUtils::ConsoleStringLen( titleBuf );
		int tw2 = DrawUtils::ConsoleStringLen( cSub );
		int maxTw = ( tw1 > tw2 ) ? tw1 : tw2;
		int bw = maxTw + 48;
		int bh = 46;
		int bx = ( ScreenWidth - bw ) / 2;
		int by = 104;

		float rem = g_flChaosBannerEnd - flTime;
		float fade = ( rem < 0.7f ) ? bound( 0.0f, rem / 0.7f, 1.0f ) : 1.0f;
		int bgA = (int)( 215.0f * fade );
		int brA = (int)( 245.0f * fade );

		DrawAlphaRect( (float)bx, (float)by, (float)bw, (float)bh, 12, 10, 22, bgA );
		DrawBorderRect( (float)bx, (float)by, (float)bw, (float)bh, cr.r, cr.g, cr.b, brA );
		DrawAlphaRect( (float)bx, (float)by, (float)bw, 2.0f, cr.r, cr.g, cr.b, brA );
		DrawAlphaRect( (float)bx, (float)( by + bh - 2 ), (float)bw, 2.0f, cr.r, cr.g, cr.b, brA );

		DrawUtils::SetConsoleTextColor( cr.r / 255.0f, cr.g / 255.0f, cr.b / 255.0f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw1 ) / 2, by + 8, titleBuf );
		DrawUtils::SetConsoleTextColor( 0.90f, 0.93f, 0.98f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw2 ) / 2, by + 26, cSub );
	}

	// --- Hold ALT: Live Round & Chaos Info Card (Bilingual EN/TR) ---
#ifdef _WIN32
	if ( ( GetAsyncKeyState( 0x12 ) & 0x8000 ) != 0 )
	{
		int aliveT = 0, aliveCT = 0;
		gHUD.m_Scoreboard.GetAllPlayersInfo();
		for ( int i = 1; i <= MAX_PLAYERS; i++ )
		{
			if ( !g_PlayerInfoList[i].name || !g_PlayerInfoList[i].name[0] )
				continue;
			if ( g_PlayerExtraInfo[i].dead )
				continue;
			if ( g_PlayerExtraInfo[i].teamnumber == TEAM_TERRORIST ) aliveT++;
			else if ( g_PlayerExtraInfo[i].teamnumber == TEAM_CT )   aliveCT++;
		}

		float grav = gEngfuncs.pfnGetCvarFloat( "sv_gravity" );
		float tscale = gEngfuncs.pfnGetCvarFloat( "sys_timescale" );
		if ( tscale <= 0.0f ) tscale = 1.0f;
		float fric = gEngfuncs.pfnGetCvarFloat( "sv_friction" );
		bool bhopOn = ( gEngfuncs.pfnGetCvarFloat( "sv_autobunnyhopping" ) != 0.0f );
		bool tr = HUD_IsTR();

		char hTitle[80], lRule[96], lDesc[96], lLock[80], lPhys[96], lTeams[96], lCombat[96];
		int ar = 245, ag = 166, ab = 35;

		if ( chaosNow && g_iChaosRule >= 0 && g_iChaosRule < NUM_CHAOS_RULES )
		{
			const ChaosRule &cr = g_ChaosRules[g_iChaosRule];
			ar = cr.r; ag = cr.g; ab = cr.b;
			_snprintf( hTitle, sizeof( hTitle ) - 1, "%s", tr ? "RAUND BILGISI  [ALT]  -  KAOS MODU AKTIF" : "ROUND INFO  [ALT]  -  CHAOS MODE ACTIVE" );
			_snprintf( lRule,  sizeof( lRule ) - 1,  "%s  %s", tr ? "Kural:" : "Rule: ", tr ? cr.titleTR : cr.titleEN );
			_snprintf( lDesc,  sizeof( lDesc ) - 1,  "%s  %s", tr ? "Detay:" : "Info: ", tr ? cr.subTR : cr.subEN );
			const char *lockStr = tr ? "Serbest (Tum Silahlar)" : "Free (All Weapons)";
			if ( cr.weapLock == CHAOS_WEAP_KNIFE_ONLY )
				lockStr = tr ? "Sadece Bicak (Satin Alma Kapali)" : "Knives Only (Buying Disabled)";
			else if ( cr.weapLock == CHAOS_WEAP_SNIPER_ONLY )
				lockStr = tr ? "Sadece Sniper / AWP (Satin Alma Kapali)" : "Snipers / AWP Only (Buying Disabled)";
			else if ( cr.weapLock == CHAOS_WEAP_PISTOL_ONLY )
				lockStr = tr ? "Sadece Tabanca / Deagle (Satin Alma Kapali)" : "Pistols / Deagle Only (Buying Disabled)";
			_snprintf( lLock,  sizeof( lLock ) - 1,  "%s  %s", tr ? "Silah:" : "Guns: ", lockStr );
		}
		else
		{
			_snprintf( hTitle, sizeof( hTitle ) - 1, "%s", tr ? "RAUND BILGISI  [ALT]  -  NORMAL RAUND" : "ROUND INFO  [ALT]  -  STANDARD ROUND" );
			_snprintf( lRule,  sizeof( lRule ) - 1,  "%s", tr ? "Mod:    Standart CS 1.6 Kurallari" : "Mode:   Standard CS 1.6 Rules" );
			_snprintf( lDesc,  sizeof( lDesc ) - 1,  "%s", tr ? "Ipucu:  H tusundan Kaos Raundu Modunu acabilirsin!" : "Tip:    Enable Chaos Round Mode from [H] menu!" );
			_snprintf( lLock,  sizeof( lLock ) - 1,  "%s", tr ? "Silah:  Serbest (Tum Silahlar)" : "Guns:   Free (All Weapons)" );
		}

		if ( tr )
		{
			_snprintf( lPhys, sizeof( lPhys ) - 1, "Fizik:  Hiz %.2fx  |  Yercekimi %.0f  |  Surtunme %.1f  |  Bhop %s",
				tscale, grav, fric, bhopOn ? "ACIK" : "KAPALI" );
			_snprintf( lTeams, sizeof( lTeams ) - 1, "Hayatta:  T %d Canli   vs   CT %d Canli   |   Sure %02d:%02d",
				aliveT, aliveCT, g_iHudTimerMin, g_iHudTimerSec );
			_snprintf( lCombat, sizeof( lCombat ) - 1, "Bu Raund:  %d Kill (%d HS)   |   Alinan Hasar: %d HP",
				g_iRoundKills, g_iRoundHeadshots, g_iRoundDmgTaken );
		}
		else
		{
			_snprintf( lPhys, sizeof( lPhys ) - 1, "Physics:  Speed %.2fx  |  Gravity %.0f  |  Friction %.1f  |  Bhop %s",
				tscale, grav, fric, bhopOn ? "ON" : "OFF" );
			_snprintf( lTeams, sizeof( lTeams ) - 1, "Alive:    T %d Alive   vs   CT %d Alive   |   Time %02d:%02d",
				aliveT, aliveCT, g_iHudTimerMin, g_iHudTimerSec );
			_snprintf( lCombat, sizeof( lCombat ) - 1, "This Round:  %d Kills (%d HS)   |   Damage Taken: %d HP",
				g_iRoundKills, g_iRoundHeadshots, g_iRoundDmgTaken );
		}

		hTitle[sizeof( hTitle ) - 1] = '\0';
		lRule[sizeof( lRule ) - 1] = '\0';
		lDesc[sizeof( lDesc ) - 1] = '\0';
		lLock[sizeof( lLock ) - 1] = '\0';
		lPhys[sizeof( lPhys ) - 1] = '\0';
		lTeams[sizeof( lTeams ) - 1] = '\0';
		lCombat[sizeof( lCombat ) - 1] = '\0';

		int cw = 430;
		int ch = 148;
		int cx = ( ScreenWidth - cw ) / 2;
		int cy = 158;

		DrawAlphaRect( (float)cx, (float)cy, (float)cw, (float)ch, 10, 14, 22, 222 );
		DrawBorderRect( (float)cx, (float)cy, (float)cw, (float)ch, ar, ag, ab, 215 );
		DrawAlphaRect( (float)cx, (float)cy, (float)cw, 2.0f, ar, ag, ab, 255 );
		DrawAlphaRect( (float)( cx + 1 ), (float)( cy + 25 ), (float)( cw - 2 ), 1.0f, 52, 66, 86, 175 );

		DrawUtils::SetConsoleTextColor( ar / 255.0f, ag / 255.0f, ab / 255.0f );
		DrawUtils::DrawConsoleString( cx + 14, cy + 7, hTitle );

		DrawUtils::SetConsoleTextColor( 0.96f, 0.98f, 1.0f );
		DrawUtils::DrawConsoleString( cx + 14, cy + 33, lRule );

		DrawUtils::SetConsoleTextColor( 0.80f, 0.88f, 0.96f );
		DrawUtils::DrawConsoleString( cx + 14, cy + 51, lDesc );

		DrawUtils::SetConsoleTextColor( 1.0f, 0.82f, 0.36f );
		DrawUtils::DrawConsoleString( cx + 14, cy + 69, lLock );

		DrawUtils::SetConsoleTextColor( 0.56f, 0.86f, 1.0f );
		DrawUtils::DrawConsoleString( cx + 14, cy + 87, lPhys );

		DrawUtils::SetConsoleTextColor( 0.50f, 0.92f, 0.65f );
		DrawUtils::DrawConsoleString( cx + 14, cy + 105, lTeams );

		DrawUtils::SetConsoleTextColor( 0.88f, 0.91f, 0.96f );
		DrawUtils::DrawConsoleString( cx + 14, cy + 123, lCombat );
	}
#endif

	// --- Round Win MVP Banner ---
	const bool showMvpBanner = ( g_flMvpBannerEnd > flTime );
	if ( showMvpBanner )
	{
		const char *mTxt = HTR( "ROUND WON  |  MVP", "RAUND KAZANILDI  |  MVP" );
		int tw = DrawUtils::ConsoleStringLen( mTxt );
		int boxW = tw + 36;
		int boxH = 24;
		int bx = ( ScreenWidth - boxW ) / 2;
		int by = 66;

		DrawAlphaRect( (float)bx, (float)by, (float)boxW, (float)boxH, 11, 18, 28, 210 );
		DrawBorderRect( (float)bx, (float)by, (float)boxW, (float)boxH, 245, 166, 35, 225 );
		DrawAlphaRect( (float)bx, (float)by, (float)boxW, 2.0f, 245, 166, 35, 255 );
		DrawUtils::SetConsoleTextColor( 1.0f, 0.84f, 0.38f );
		DrawUtils::DrawConsoleString( bx + 18, by + 5, mTxt );
	}

	// --- Bhop Speedometer (u/s) + Optional Keystrokes ---
	if ( cl_speedometer && cl_speedometer->value && isPlaying )
	{
		float speed = g_flPlayerSpeed;
		char spdBuf[32];
		_snprintf( spdBuf, sizeof( spdBuf ) - 1, "%d u/s", (int)( speed + 0.5f ) );
		spdBuf[sizeof( spdBuf ) - 1] = '\0';

		int sr = 232, sg = 238, sb = 246;
		if ( speed >= 320.0f )      { sr = 74;  sg = 240; sb = 140; }
		else if ( speed >= 285.0f ) { sr = 245; sg = 186; sb = 45;  }
		else if ( speed >= 255.0f ) { sr = 74;  sg = 195; sb = 255; }

		int sw = 96;
		int sh = 24;
		int sx = ( ScreenWidth - sw ) / 2;
		int sy = isModern ? ( ScreenHeight - 44 ) : ( ScreenHeight - (int)( gHUD.m_iFontHeight * 1.5f ) - 42 );

		DrawAlphaRect( (float)sx, (float)sy, (float)sw, (float)sh, 11, 14, 20, 195 );
		float spFrac = bound( 0.0f, speed / 360.0f, 1.0f );
		DrawAlphaRect( (float)( sx + 1 ), (float)( sy + sh - 3 ), (float)( ( sw - 2 ) * spFrac ), 2.0f, sr, sg, sb, 250 );
		DrawBorderRect( (float)sx, (float)sy, (float)sw, (float)sh, 48, 60, 78, 185 );

		int tw = DrawUtils::ConsoleStringLen( spdBuf );
		DrawUtils::SetConsoleTextColor( sr / 255.0f, sg / 255.0f, sb / 255.0f );
		DrawUtils::DrawConsoleString( sx + ( sw - tw ) / 2, sy + 4, spdBuf );

		if ( cl_keystrokes && cl_keystrokes->value )
		{
			struct KeyTile { const char *label; bool down; int dx; int dy; int w; };
			KeyTile tiles[6] = {
				{ "W",   ( in_forward.state & 1 ) != 0,   24,  0, 22 },
				{ "A",   ( in_moveleft.state & 1 ) != 0,   0, 22, 22 },
				{ "S",   ( in_back.state & 1 ) != 0,      24, 22, 22 },
				{ "D",   ( in_moveright.state & 1 ) != 0, 48, 22, 22 },
				{ "JMP", ( in_jump.state & 1 ) != 0,       0, 44, 34 },
				{ "DK",  ( in_duck.state & 1 ) != 0,      36, 44, 34 },
			};
			int kx = sx + sw + 14;
			int ky = sy - 40;
			for ( int i = 0; i < 6; i++ )
			{
				int tx = kx + tiles[i].dx;
				int ty = ky + tiles[i].dy;
				int tw2 = tiles[i].w;
				int th2 = 20;
				if ( tiles[i].down )
				{
					DrawAlphaRect( (float)tx, (float)ty, (float)tw2, (float)th2, 245, 166, 35, 235 );
					DrawBorderRect( (float)tx, (float)ty, (float)tw2, (float)th2, 255, 225, 130, 255 );
					DrawUtils::SetConsoleTextColor( 0.05f, 0.06f, 0.08f );
				}
				else
				{
					DrawAlphaRect( (float)tx, (float)ty, (float)tw2, (float)th2, 11, 14, 20, 190 );
					DrawBorderRect( (float)tx, (float)ty, (float)tw2, (float)th2, 48, 60, 78, 175 );
					DrawUtils::SetConsoleTextColor( 0.78f, 0.84f, 0.92f );
				}
				int lw = DrawUtils::ConsoleStringLen( tiles[i].label );
				DrawUtils::DrawConsoleString( tx + ( tw2 - lw ) / 2, ty + 3, tiles[i].label );
			}
		}
	}

	// --- Kill Edge Vignette Flash (Subtle Hairline Pulse) ---
	if ( cl_kill_flash && cl_kill_flash->value && flTime < g_flKillFlashEnd )
	{
		float alphaFrac = bound( 0.0f, ( g_flKillFlashEnd - flTime ) / 0.22f, 1.0f );
		float eased = alphaFrac * alphaFrac;
		int a = (int)( eased * ( g_bHitmarkerHS ? 30.0f : 22.0f ) );
		int fr = g_bHitmarkerHS ? 255 : 245;
		int fg = g_bHitmarkerHS ? 72  : 175;
		int fb = g_bHitmarkerHS ? 82  : 55;
		float edge = 6.0f;
		DrawAlphaRect( 0.0f, 0.0f, (float)ScreenWidth, edge, fr, fg, fb, a );
		DrawAlphaRect( 0.0f, (float)ScreenHeight - edge, (float)ScreenWidth, edge, fr, fg, fb, a );
		DrawAlphaRect( 0.0f, 0.0f, edge, (float)ScreenHeight, fr, fg, fb, a );
		DrawAlphaRect( (float)ScreenWidth - edge, 0.0f, edge, (float)ScreenHeight, fr, fg, fb, a );
	}

	// --- Kill / Headshot Hitmarker (Sleek Razor-Thin Esports Style) ---
	if ( cl_hitmarker && cl_hitmarker->value && flTime < g_flHitmarkerEnd )
	{
		float dur = g_bHitmarkerHS ? 0.26f : 0.20f;
		float frac = bound( 0.0f, ( g_flHitmarkerEnd - flTime ) / dur, 1.0f );
		float t = 1.0f - frac;
		float ease = 1.0f - ( 1.0f - t ) * ( 1.0f - t );
		float fade = frac * frac;
		int a = (int)( fade * ( g_bHitmarkerHS ? 230.0f : 205.0f ) );

		float s = ( gHUD.m_flScale > 0.0f ) ? gHUD.m_flScale : 1.0f;
		float cx = (float)( ScreenWidth / 2 ) * s;
		float cy = (float)( ScreenHeight / 2 ) * s;

		if ( g_bHitmarkerHS )
		{
			float inner = 4.0f + ease * 2.0f;
			float outer = inner + 5.8f;
			float halfT = 0.68f;
			DrawDiagSegment( cx - outer, cy - outer, cx - inner, cy - inner, halfT, 255, 68, 78, a );
			DrawDiagSegment( cx + inner, cy - inner, cx + outer, cy - outer, halfT, 255, 68, 78, a );
			DrawDiagSegment( cx - outer, cy + outer, cx - inner, cy + inner, halfT, 255, 68, 78, a );
			DrawDiagSegment( cx + inner, cy + inner, cx + outer, cy + outer, halfT, 255, 68, 78, a );

			float tipIn = outer + 1.8f;
			float tipOut = outer + 3.6f;
			int tipA = (int)( a * 0.65f );
			DrawDiagSegment( cx - tipOut, cy - tipOut, cx - tipIn, cy - tipIn, 0.50f, 255, 225, 170, tipA );
			DrawDiagSegment( cx + tipIn, cy - tipIn, cx + tipOut, cy - tipOut, 0.50f, 255, 225, 170, tipA );
			DrawDiagSegment( cx - tipOut, cy + tipOut, cx - tipIn, cy + tipIn, 0.50f, 255, 225, 170, tipA );
			DrawDiagSegment( cx + tipIn, cy + tipIn, cx + tipOut, cy + tipOut, 0.50f, 255, 225, 170, tipA );
		}
		else
		{
			float inner = 3.5f + ease * 1.6f;
			float outer = inner + 4.4f;
			float halfT = 0.55f;
			DrawDiagSegment( cx - outer, cy - outer, cx - inner, cy - inner, halfT, 244, 247, 252, a );
			DrawDiagSegment( cx + inner, cy - inner, cx + outer, cy - outer, halfT, 244, 247, 252, a );
			DrawDiagSegment( cx - outer, cy + outer, cx - inner, cy + inner, halfT, 244, 247, 252, a );
			DrawDiagSegment( cx + inner, cy + inner, cx + outer, cy + outer, halfT, 244, 247, 252, a );
		}
	}

	// --- Modern 360 Directional Damage Arcs ---
	if ( TacticalHUD_IsModernDamage() && isPlaying )
	{
		float s = ( gHUD.m_flScale > 0.0f ) ? gHUD.m_flScale : 1.0f;
		float cx = (float)( ScreenWidth / 2 ) * s;
		float cy = (float)( ScreenHeight / 2 ) * s;
		float radius = 64.0f * s;
		vec3_t forward, right, up;
		AngleVectors( gHUD.m_vecAngles, forward, right, up );

		for ( int i = 0; i < MAX_DMG_ARCS; i++ )
		{
			if ( flTime >= g_DmgArcs[i].endTime || g_DmgArcs[i].duration <= 0.0f )
				continue;

			float frac = bound( 0.0f, ( g_DmgArcs[i].endTime - flTime ) / g_DmgArcs[i].duration, 1.0f );
			int a = (int)( frac * frac * g_DmgArcs[i].intensity * 215.0f );

			if ( g_DmgArcs[i].hasOrigin )
			{
				vec3_t delta;
				delta.x = g_DmgArcs[i].origin[0] - gHUD.m_vecOrigin.x;
				delta.y = g_DmgArcs[i].origin[1] - gHUD.m_vecOrigin.y;
				delta.z = g_DmgArcs[i].origin[2] - gHUD.m_vecOrigin.z;
				float len = delta.Length();
				if ( len > 0.01f )
				{
					delta = delta * ( 1.0f / len );
					float front = DotProduct( delta, forward );
					float side  = DotProduct( delta, right );
					float screenAng = atan2f( -front, side );
					DrawTaperedDamageArc( cx, cy, radius, screenAng, 0.34f, 3.4f * s, 255, 58, 70, a );
				}
			}
			else
			{
				DrawTaperedDamageArc( cx, cy, radius, (float)M_PI * 0.5f, 0.42f, 2.8f * s, 255, 58, 70, a / 2 );
			}
		}
	}

	// --- 1vX CLUTCH Live Banner ---
	if ( cl_clutch_hud && cl_clutch_hud->value != 0.0f && isPlaying && gHUD.m_Teamplay && gHUD.m_Health.m_iHealth > 0 )
	{
		cl_entity_t *lp = gEngfuncs.GetLocalPlayer();
		int localIdx = lp ? lp->index : 0;
		int myTeam = ( localIdx >= 1 && localIdx <= MAX_PLAYERS ) ? g_PlayerExtraInfo[localIdx].teamnumber : 0;
		if ( ( myTeam == TEAM_TERRORIST || myTeam == TEAM_CT ) && !g_PlayerExtraInfo[localIdx].dead )
		{
			gHUD.m_Scoreboard.GetAllPlayersInfo();
			int totalAllies = 0, aliveAllies = 0, aliveEnemies = 0;
			int enemyTeam = ( myTeam == TEAM_TERRORIST ) ? TEAM_CT : TEAM_TERRORIST;
			for ( int i = 1; i <= MAX_PLAYERS; i++ )
			{
				if ( i == localIdx || !g_PlayerInfoList[i].name || !g_PlayerInfoList[i].name[0] )
					continue;
				int t = g_PlayerExtraInfo[i].teamnumber;
				if ( t == myTeam )
				{
					totalAllies++;
					if ( !g_PlayerExtraInfo[i].dead )
						aliveAllies++;
				}
				else if ( t == enemyTeam && !g_PlayerExtraInfo[i].dead )
				{
					aliveEnemies++;
				}
			}

			if ( totalAllies >= 1 && aliveAllies == 0 && aliveEnemies >= 1 )
			{
				if ( !g_bInClutch )
				{
					g_bInClutch = true;
					g_flClutchStart = flTime;
					if ( cl_pro_sounds && cl_pro_sounds->value != 0.0f )
						PlaySound( "rushvortex/kill_tick.wav", 0.40f );
				}
				g_iClutchEnemies = aliveEnemies;
				if ( aliveEnemies > g_iClutchPeakEnemies )
					g_iClutchPeakEnemies = aliveEnemies;

				float age = flTime - g_flClutchStart;
				float pulse = ( age < 2.0f ) ? ( 0.65f + 0.35f * sinf( age * 8.0f ) ) : 1.0f;
				int ba = (int)( 235.0f * pulse );

				float pw = 128.0f, ph = 22.0f;
				float px = ( ScreenWidth - pw ) * 0.5f;
				float py = isModern ? 42.0f : 12.0f;

				DrawAlphaRect( px, py, pw, ph, 10, 14, 21, 212 );
				DrawBorderRect( px, py, pw, ph, 255, 76, 86, ba );
				DrawAlphaRect( px, py, pw, 2.0f, 255, 68, 82, 255 );

				char cBuf[32];
				_snprintf( cBuf, sizeof( cBuf ) - 1, "1v%d CLUTCH", g_iClutchEnemies );
				cBuf[sizeof( cBuf ) - 1] = '\0';
				int tw = DrawUtils::ConsoleStringLen( cBuf );
				DrawUtils::SetConsoleTextColor( 1.0f, 0.72f, 0.28f );
				DrawUtils::DrawConsoleString( (int)( px + ( pw - tw ) * 0.5f ), (int)( py + 4.0f ), cBuf );
			}
			else
			{
				g_bInClutch = false;
				g_iClutchEnemies = 0;
			}
		}
		else
		{
			g_bInClutch = false;
			g_iClutchEnemies = 0;
		}
	}
	else
	{
		g_bInClutch = false;
		g_iClutchEnemies = 0;
	}

	// --- Animated Valorant / CS2-Style Kill Banner (Bottom-Center, above Speedometer) ---
	if ( cl_killstreak_hud && cl_killstreak_hud->value && g_iKillStreak >= 1 && flTime < g_flKillStreakEnd )
	{
		float age = flTime - g_flKillStreakStart;
		float rem = g_flKillStreakEnd - flTime;
		float enterT = bound( 0.0f, age / 0.16f, 1.0f );
		float easeOut = 1.0f - ( 1.0f - enterT ) * ( 1.0f - enterT );
		float fade = ( rem < 0.45f ) ? bound( 0.0f, rem / 0.45f, 1.0f ) : 1.0f;

		const char *label = HTR( "ELIMINATION", "KILL" );
		int ar = 56, ag = 189, ab = 248; // Cyan (1K)
		if ( g_iKillStreak == 1 )
		{
			if ( g_bKillBannerKnife )     { label = HTR( "KNIFE KILL!", "BICAK KILL!" ); ar = 192; ag = 132; ab = 252; }
			else if ( g_bKillBannerHS )   { label = "HEADSHOT!";                         ar = 255; ag = 72;  ab = 82;  }
		}
		else if ( g_iKillStreak == 2 )    { label = "DOUBLE KILL";   ar = 245; ag = 186; ab = 45;  }
		else if ( g_iKillStreak == 3 )    { label = "TRIPLE KILL";   ar = 251; ag = 146; ab = 60;  }
		else if ( g_iKillStreak == 4 )    { label = "QUADRA KILL";   ar = 232; ag = 78;  ab = 182; }
		else if ( g_iKillStreak == 5 )    { label = "ACE!  (5K)";    ar = 250; ag = 204; ab = 21;  }
		else                              { label = "UNSTOPPABLE!";  ar = 250; ag = 204; ab = 21;  }

		char subBuf[80];
		if ( g_szKillBannerWeapon[0] )
			_snprintf( subBuf, sizeof( subBuf ) - 1, "%s  [%s]%s", g_szKillBannerVictim, g_szKillBannerWeapon, g_bKillBannerHS ? "  HS" : "" );
		else
			_snprintf( subBuf, sizeof( subBuf ) - 1, "%s%s", g_szKillBannerVictim, g_bKillBannerHS ? "  [HS]" : "" );
		subBuf[sizeof( subBuf ) - 1] = '\0';

		int tw1 = DrawUtils::ConsoleStringLen( label );
		int tw2 = DrawUtils::ConsoleStringLen( subBuf );
		int bw = ( ( tw1 > tw2 ) ? tw1 : tw2 ) + 56;
		if ( bw < 196 ) bw = 196;
		int bh = 54;
		int bx = ( ScreenWidth - bw ) / 2;
		int slideOff = (int)( ( 1.0f - easeOut ) * 18.0f );
		int by = ( ScreenHeight - 134 ) + slideOff;

		int bgA = (int)( 215.0f * fade );
		int brA = (int)( 245.0f * fade );

		DrawAlphaRect( (float)bx, (float)by, (float)bw, (float)bh, 11, 14, 22, bgA );
		DrawBorderRect( (float)bx, (float)by, (float)bw, (float)bh, ar, ag, ab, (int)( 195.0f * fade ) );
		DrawAlphaRect( (float)bx, (float)by, (float)bw, 2.0f, ar, ag, ab, brA );
		DrawAlphaRect( (float)bx, (float)by, 3.0f, (float)bh, ar, ag, ab, brA );
		DrawAlphaRect( (float)( bx + bw - 3 ), (float)by, 3.0f, (float)bh, ar, ag, ab, brA );

		DrawUtils::SetConsoleTextColor( ar / 255.0f, ag / 255.0f, ab / 255.0f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw1 ) / 2, by + 6, label );

		DrawUtils::SetConsoleTextColor( 0.86f, 0.90f, 0.96f );
		DrawUtils::DrawConsoleString( bx + ( bw - tw2 ) / 2, by + 23, subBuf );

		// 5-pip killstreak progress bar at bottom of banner
		int pipW = 24, pipH = 4, pipGap = 6;
		int totalPipW = 5 * pipW + 4 * pipGap;
		int px0 = bx + ( bw - totalPipW ) / 2;
		int py0 = by + bh - 10;
		int filledPips = ( g_iKillStreak > 5 ) ? 5 : g_iKillStreak;
		for ( int p = 0; p < 5; p++ )
		{
			int px = px0 + p * ( pipW + pipGap );
			if ( p < filledPips )
				DrawAlphaRect( (float)px, (float)py0, (float)pipW, (float)pipH, ar, ag, ab, brA );
			else
				DrawAlphaRect( (float)px, (float)py0, (float)pipW, (float)pipH, 42, 52, 68, (int)( 165.0f * fade ) );
		}
	}

	// --- CS2 / Valorant-Style Combat & Damage Recap Card (on Death, Round End & through Freeze Time) ---
	bool isDeadNow = ( g_bShowDeathSummary && gHUD.m_Health.m_iHealth <= 0 );
	bool showEndRecap = ( !isDeadNow && flTime < g_flRoundEndRecapEnd && ( g_iRoundKillLogCount > 0 || g_iRoundDmgTaken > 0 ) );
	bool showFreezeRecap = ( !isDeadNow && !showEndRecap && flTime < g_flPrevRecapEnd );
	if ( showFreezeRecap && ( flTime - g_flPrevRecapStart ) > 1.2f && g_flPlayerSpeed > 45.0f )
	{
		// Player started running -> freeze time is over
		g_flPrevRecapEnd = -1.0f;
		showFreezeRecap = false;
	}

	if ( cl_damage_log && cl_damage_log->value != 0.0f && ( isDeadNow || showEndRecap || showFreezeRecap ) )
	{
		bool usePrev = showFreezeRecap;
		int rKills   = usePrev ? g_iPrevRecapKills : g_iRoundKills;
		int rHS      = usePrev ? g_iPrevRecapHS    : g_iRoundHeadshots;
		int rDmg     = usePrev ? g_iPrevRecapDmg   : g_iRoundDmgTaken;
		int rArmor   = usePrev ? g_iPrevRecapArmor : g_iRoundArmorDmgTaken;
		int rHits    = usePrev ? g_iPrevRecapHits  : g_iRoundHitsTaken;
		bool rDead   = usePrev ? g_bPrevRecapDead  : isDeadNow;
		const char *rKiller = usePrev ? g_szPrevRecapKiller : g_szLastKiller;
		const char *rWeap   = usePrev ? g_szPrevRecapWeapon : g_szLastWeapon;
		bool rDeathHS = usePrev ? g_bPrevRecapDeathHS : g_bLastDeathHS;
		const RoundKillEntry *rLog = usePrev ? g_PrevRecapLog : g_RoundKillLog;
		int rLogCount = usePrev ? g_iPrevRecapLogCount : g_iRoundKillLogCount;

		int shownKills = ( rLogCount > 5 ) ? 5 : rLogCount;
		int rows = 1 + ( rDead ? 2 : ( rDmg > 0 ? 1 : 0 ) ) + ( shownKills > 0 ? ( 1 + shownKills ) : 1 );
		float cw = 314.0f;
		float ch = 30.0f + rows * 18.0f + 8.0f;
		float cx = (float)( ScreenWidth - 18 ) - cw;
		float cy = (float)( ScreenHeight - 114 ) - ch;

		int ar = rDead ? 239 : 34;
		int ag = rDead ? 68  : 197;
		int ab = rDead ? 68  : 94;

		DrawAlphaRect( cx, cy, cw, ch, 10, 14, 21, 224 );
		DrawBorderRect( cx, cy, cw, ch, ar, ag, ab, 200 );
		DrawAlphaRect( cx, cy, cw, 2.0f, ar, ag, ab, 255 );
		DrawAlphaRect( cx + 1.0f, cy + 24.0f, cw - 2.0f, 1.0f, 48, 60, 78, 185 );

		int hsPct = ( rKills > 0 ) ? ( ( rHS * 100 ) / rKills ) : 0;
		char hdr[80];
		_snprintf( hdr, sizeof( hdr ) - 1, "%s  |  %dK (%d%% HS)",
			HTR( "COMBAT RECAP", "CATISMA OZETI" ), rKills, hsPct );
		hdr[sizeof( hdr ) - 1] = '\0';
		DrawUtils::SetConsoleTextColor( ar / 255.0f, ag / 255.0f, ab / 255.0f );
		DrawUtils::DrawConsoleString( (int)( cx + 10 ), (int)( cy + 6 ), hdr );

		int ry = (int)( cy + 30 );
		if ( rDead )
		{
			char lKiller[96], lTaken[96];
			_snprintf( lKiller, sizeof( lKiller ) - 1, "%s: %s [%s]%s",
				HTR( "KILLED BY", "OLDUREN" ), rKiller, rWeap, rDeathHS ? " HS" : "" );
			lKiller[sizeof( lKiller ) - 1] = '\0';
			_snprintf( lTaken, sizeof( lTaken ) - 1, "%s: %d HP + %d AP (%d %s)",
				HTR( "TAKEN", "ALINAN" ), rDmg, rArmor, rHits, HTR( "hits", "isabet" ) );
			lTaken[sizeof( lTaken ) - 1] = '\0';

			DrawUtils::SetConsoleTextColor( 1.0f, 0.40f, 0.45f );
			DrawUtils::DrawConsoleString( (int)( cx + 10 ), ry, lKiller ); ry += 18;
			DrawUtils::SetConsoleTextColor( 0.85f, 0.89f, 0.95f );
			DrawUtils::DrawConsoleString( (int)( cx + 10 ), ry, lTaken ); ry += 20;
		}
		else if ( rDmg > 0 )
		{
			char lTaken[96];
			_snprintf( lTaken, sizeof( lTaken ) - 1, "%s: %d HP + %d AP (%d %s)",
				HTR( "TAKEN", "ALINAN" ), rDmg, rArmor, rHits, HTR( "hits", "isabet" ) );
			lTaken[sizeof( lTaken ) - 1] = '\0';
			DrawUtils::SetConsoleTextColor( 0.85f, 0.89f, 0.95f );
			DrawUtils::DrawConsoleString( (int)( cx + 10 ), ry, lTaken ); ry += 20;
		}

		if ( shownKills > 0 )
		{
			DrawUtils::SetConsoleTextColor( 0.96f, 0.72f, 0.25f );
			DrawUtils::DrawConsoleString( (int)( cx + 10 ), ry, HTR( "ELIMINATIONS THIS ROUND:", "BU RAUND VURDUKLARIN:" ) );
			ry += 18;
			for ( int k = 0; k < shownKills; k++ )
			{
				const RoundKillEntry &ke = rLog[k];
				char kLine[96];
				_snprintf( kLine, sizeof( kLine ) - 1, "  + %s  [%s]%s",
					ke.victim, ke.weapon[0] ? ke.weapon : "gun", ke.headshot ? "  HS" : ( ke.isKnife ? "  KNIFE" : "" ) );
				kLine[sizeof( kLine ) - 1] = '\0';
				if ( ke.headshot )
					DrawUtils::SetConsoleTextColor( 1.0f, 0.65f, 0.30f );
				else
					DrawUtils::SetConsoleTextColor( 0.45f, 0.92f, 0.62f );
				DrawUtils::DrawConsoleString( (int)( cx + 10 ), ry, kLine );
				ry += 18;
			}
		}
		else
		{
			DrawUtils::SetConsoleTextColor( 0.58f, 0.65f, 0.75f );
			DrawUtils::DrawConsoleString( (int)( cx + 10 ), ry, HTR( "No eliminations this round.", "Bu raund henuz kill yok." ) );
		}
	}
}
