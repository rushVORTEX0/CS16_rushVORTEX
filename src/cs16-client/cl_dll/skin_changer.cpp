#include "hud.h"
#include "cl_util.h"
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"
#include "skin_changer.h"

#include <string.h>
#include <stdio.h>
#include <ctype.h>

extern engine_studio_api_t IEngineStudio;

struct WeaponSkinSlot
{
	const char *weaponName;
	cvar_t     *cvar;
	char        cachedSkin[64];
	model_t    *cachedModel;
	bool        failedLookup;
};

static cvar_t *cl_skin_enable = NULL;
static cvar_t *cl_glove_skin = NULL;
static cvar_t *cl_knife_model = NULL;

static char g_szCachedGlove[64] = "";
static int  g_iGloveTexNum = 0;
static int  g_iFingerTexNum = 0;
static bool g_bGloveFailed = false;

static WeaponSkinSlot g_WeaponSkins[] = {
	{ "ak47",         NULL, "", NULL, false },
	{ "m4a1",         NULL, "", NULL, false },
	{ "awp",          NULL, "", NULL, false },
	{ "deagle",       NULL, "", NULL, false },
	{ "usp",          NULL, "", NULL, false },
	{ "glock18",      NULL, "", NULL, false },
	{ "knife",        NULL, "", NULL, false },
	{ "famas",        NULL, "", NULL, false },
	{ "galil",        NULL, "", NULL, false },
	{ "mp5",          NULL, "", NULL, false },
	{ "p90",          NULL, "", NULL, false },
	{ "scout",        NULL, "", NULL, false },
	{ "aug",          NULL, "", NULL, false },
	{ "sg552",        NULL, "", NULL, false },
	{ "fiveseven",    NULL, "", NULL, false },
	{ "p228",         NULL, "", NULL, false },
	{ "elite",        NULL, "", NULL, false },
	{ "m3",           NULL, "", NULL, false },
	{ "xm1014",       NULL, "", NULL, false },
	{ "ump45",        NULL, "", NULL, false },
	{ "mac10",        NULL, "", NULL, false },
	{ "tmp",          NULL, "", NULL, false },
	{ "m249",         NULL, "", NULL, false },
	{ "g3sg1",        NULL, "", NULL, false },
	{ "sg550",        NULL, "", NULL, false },
	{ "c4",           NULL, "", NULL, false },
	{ "hegrenade",    NULL, "", NULL, false },
	{ "flashbang",    NULL, "", NULL, false },
	{ "smokegrenade", NULL, "", NULL, false },
};

static const int NUM_WEAPON_SKINS = (int)( sizeof( g_WeaponSkins ) / sizeof( g_WeaponSkins[0] ) );

static bool IsSafeSkinName( const char *name )
{
	if ( !name || !name[0] )
		return false;

	if ( strlen( name ) >= 60 )
		return false;

	for ( const char *p = name; *p; p++ )
	{
		unsigned char ch = (unsigned char)*p;
		if ( !( isalnum( ch ) || ch == '_' || ch == '-' ) )
			return false;
	}
	return true;
}

static bool ExtractViewModelWeapon( const char *modelPath, char *outName, size_t outSize )
{
	if ( !modelPath || !modelPath[0] || !outName || outSize < 2 )
		return false;

	const char *base = modelPath;
	for ( const char *p = modelPath; *p; p++ )
	{
		if ( *p == '/' || *p == '\\' )
			base = p + 1;
	}

	if ( !( ( base[0] == 'v' || base[0] == 'V' ) && base[1] == '_' ) )
		return false;

	const char *nameStart = base + 2;
	const char *dot = strrchr( nameStart, '.' );
	size_t len = dot ? (size_t)( dot - nameStart ) : strlen( nameStart );
	if ( len == 0 || len >= outSize )
		return false;

	for ( size_t i = 0; i < len; i++ )
		outName[i] = (char)tolower( (unsigned char)nameStart[i] );
	outName[len] = '\0';

	if ( !strcmp( outName, "knife_r" ) )
	{
		strncpy( outName, "knife", outSize - 1 );
		outName[outSize - 1] = '\0';
	}

	return true;
}

static void FreeGloveTextures( void )
{
	if ( g_iXash )
	{
		if ( g_iGloveTexNum > 0 )
			gRenderAPI.GL_FreeTexture( g_iGloveTexNum );
		if ( g_iFingerTexNum > 0 )
			gRenderAPI.GL_FreeTexture( g_iFingerTexNum );
	}
	g_iGloveTexNum = 0;
	g_iFingerTexNum = 0;
	g_szCachedGlove[0] = '\0';
	g_bGloveFailed = false;
}

void SkinChanger_ReloadCache( void )
{
	for ( int i = 0; i < NUM_WEAPON_SKINS; i++ )
	{
		g_WeaponSkins[i].cachedSkin[0] = '\0';
		g_WeaponSkins[i].cachedModel = NULL;
		g_WeaponSkins[i].failedLookup = false;
	}
	FreeGloveTextures();
}

static void __CmdFunc_SkinReload( void )
{
	SkinChanger_ReloadCache();
	gEngfuncs.Con_Printf( "Skin & glove changer cache cleared.\n" );
}

void SkinChanger_Init( void )
{
	cl_skin_enable = CVAR_CREATE( "cl_skin_enable", "1", FCVAR_ARCHIVE );
	cl_glove_skin  = CVAR_CREATE( "cl_glove_skin", "default", FCVAR_ARCHIVE );
	cl_knife_model = CVAR_CREATE( "cl_knife_model", "classic", FCVAR_ARCHIVE );

	for ( int i = 0; i < NUM_WEAPON_SKINS; i++ )
	{
		char cvarName[64];
		_snprintf( cvarName, sizeof( cvarName ) - 1, "cl_skin_%s", g_WeaponSkins[i].weaponName );
		cvarName[sizeof( cvarName ) - 1] = '\0';
		g_WeaponSkins[i].cvar = CVAR_CREATE( cvarName, "default", FCVAR_ARCHIVE );
		g_WeaponSkins[i].cachedSkin[0] = '\0';
		g_WeaponSkins[i].cachedModel = NULL;
		g_WeaponSkins[i].failedLookup = false;
	}

	gEngfuncs.pfnAddCommand( "skin_reload", __CmdFunc_SkinReload );
}

void SkinChanger_VidInit( void )
{
	SkinChanger_ReloadCache();
}

int SkinChanger_GetActiveKnifeType( void )
{
	if ( !cl_skin_enable || !cl_skin_enable->value || !cl_knife_model || !cl_knife_model->string )
		return KNIFE_CLASSIC;

	const char *m = cl_knife_model->string;
	if ( !stricmp( m, "karambit" ) )   return KNIFE_KARAMBIT;
	if ( !stricmp( m, "butterfly" ) )  return KNIFE_BUTTERFLY;
	if ( !stricmp( m, "m9_bayonet" ) ) return KNIFE_M9;
	if ( !stricmp( m, "talon" ) )      return KNIFE_TALON;
	if ( !stricmp( m, "skeleton" ) )   return KNIFE_SKELETON;
	if ( !stricmp( m, "stiletto" ) )   return KNIFE_STILETTO;
	return KNIFE_CLASSIC;
}

model_t *SkinChanger_ResolveViewModel( model_t *pOrigModel )
{
	if ( !pOrigModel || !cl_skin_enable || !cl_skin_enable->value )
		return NULL;

	if ( !pOrigModel->name || !pOrigModel->name[0] )
		return NULL;

	char weaponKey[64];
	if ( !ExtractViewModelWeapon( pOrigModel->name, weaponKey, sizeof( weaponKey ) ) )
		return NULL;

	WeaponSkinSlot *slot = NULL;
	for ( int i = 0; i < NUM_WEAPON_SKINS; i++ )
	{
		if ( !strcmp( g_WeaponSkins[i].weaponName, weaponKey ) )
		{
			slot = &g_WeaponSkins[i];
			break;
		}
	}

	if ( !slot || !slot->cvar || !slot->cvar->string )
		return NULL;

	const char *rawSkin = slot->cvar->string;
	bool isKnife = !strcmp( weaponKey, "knife" );
	int knifeType = isKnife ? SkinChanger_GetActiveKnifeType() : KNIFE_CLASSIC;

	char cacheKey[96];
	char skinPath[192];

	if ( isKnife && knifeType != KNIFE_CLASSIC && cl_knife_model && cl_knife_model->string )
	{
		const char *modelKey = cl_knife_model->string;
		if ( !IsSafeSkinName( modelKey ) )
			return NULL;

		const char *finish = rawSkin;
		if ( !finish[0] || !stricmp( finish, "0" ) || !IsSafeSkinName( finish ) )
			finish = "default";

		_snprintf( cacheKey, sizeof( cacheKey ) - 1, "%s:%s", modelKey, finish );
		cacheKey[sizeof( cacheKey ) - 1] = '\0';
		_snprintf( skinPath, sizeof( skinPath ) - 1, "models/skins/knife_%s/%s.mdl", modelKey, finish );
		skinPath[sizeof( skinPath ) - 1] = '\0';
	}
	else
	{
		if ( !rawSkin[0] || !stricmp( rawSkin, "default" ) || !stricmp( rawSkin, "0" ) )
		{
			slot->cachedSkin[0] = '\0';
			slot->cachedModel = NULL;
			slot->failedLookup = false;
			return NULL;
		}

		if ( !IsSafeSkinName( rawSkin ) )
			return NULL;

		strncpy( cacheKey, rawSkin, sizeof( cacheKey ) - 1 );
		cacheKey[sizeof( cacheKey ) - 1] = '\0';
		_snprintf( skinPath, sizeof( skinPath ) - 1, "models/skins/%s/%s.mdl", slot->weaponName, rawSkin );
		skinPath[sizeof( skinPath ) - 1] = '\0';
	}

	if ( !stricmp( slot->cachedSkin, cacheKey ) )
		return slot->failedLookup ? NULL : slot->cachedModel;

	strncpy( slot->cachedSkin, cacheKey, sizeof( slot->cachedSkin ) - 1 );
	slot->cachedSkin[sizeof( slot->cachedSkin ) - 1] = '\0';
	slot->cachedModel = NULL;
	slot->failedLookup = false;

	if ( !IEngineStudio.Mod_ForName )
	{
		slot->failedLookup = true;
		return NULL;
	}

	model_t *pLoaded = IEngineStudio.Mod_ForName( skinPath, 0 );
	if ( !pLoaded )
	{
		slot->failedLookup = true;
		return NULL;
	}

	slot->cachedModel = pLoaded;
	return pLoaded;
}

static void EnsureGloveTexturesLoaded( void )
{
	if ( !g_iXash || !cl_glove_skin || !cl_glove_skin->string )
		return;

	const char *name = cl_glove_skin->string;
	if ( !name[0] || !stricmp( name, "default" ) || !stricmp( name, "0" ) )
	{
		if ( g_szCachedGlove[0] )
			FreeGloveTextures();
		return;
	}

	if ( !IsSafeSkinName( name ) )
		return;

	if ( !stricmp( g_szCachedGlove, name ) )
		return;

	FreeGloveTextures();
	strncpy( g_szCachedGlove, name, sizeof( g_szCachedGlove ) - 1 );
	g_szCachedGlove[sizeof( g_szCachedGlove ) - 1] = '\0';

	char gPath[160], fPath[160];
	_snprintf( gPath, sizeof( gPath ) - 1, "gfx/gloves/%s_glove.tga", name );
	gPath[sizeof( gPath ) - 1] = '\0';
	_snprintf( fPath, sizeof( fPath ) - 1, "gfx/gloves/%s_finger.tga", name );
	fPath[sizeof( fPath ) - 1] = '\0';

	g_iGloveTexNum  = gRenderAPI.GL_LoadTexture( gPath, NULL, 0, TF_NOFLIP_TGA );
	g_iFingerTexNum = gRenderAPI.GL_LoadTexture( fPath, NULL, 0, TF_NOFLIP_TGA );

	if ( g_iGloveTexNum <= 0 && g_iFingerTexNum <= 0 )
		g_bGloveFailed = true;
}

int SkinChanger_ApplyGloveTextures( void *pHdrVoid, int *savedTexIdx, int *savedSlots, int maxSaved )
{
	studiohdr_t *pHdr = (studiohdr_t *)pHdrVoid;
	if ( !g_iXash || !pHdr || !savedTexIdx || !savedSlots || maxSaved <= 0 )
		return 0;

	EnsureGloveTexturesLoaded();
	if ( g_bGloveFailed || ( g_iGloveTexNum <= 0 && g_iFingerTexNum <= 0 ) )
		return 0;

	if ( pHdr->numtextures <= 0 || pHdr->textureindex <= 0 )
		return 0;

	mstudiotexture_t *ptex = (mstudiotexture_t *)( (byte *)pHdr + pHdr->textureindex );
	int count = 0;

	for ( int i = 0; i < pHdr->numtextures && count < maxSaved; i++ )
	{
		if ( g_iGloveTexNum > 0 && ( !strnicmp( ptex[i].name, "view_glove", 10 ) || !stricmp( ptex[i].name, "glove.bmp" ) ) )
		{
			savedSlots[count] = i;
			savedTexIdx[count] = ptex[i].index;
			ptex[i].index = g_iGloveTexNum;
			count++;
		}
		else if ( g_iFingerTexNum > 0 && !strnicmp( ptex[i].name, "view_finger", 11 ) )
		{
			savedSlots[count] = i;
			savedTexIdx[count] = ptex[i].index;
			ptex[i].index = g_iFingerTexNum;
			count++;
		}
	}

	return count;
}

void SkinChanger_RestoreGloveTextures( void *pHdrVoid, const int *savedTexIdx, const int *savedSlots, int count )
{
	studiohdr_t *pHdr = (studiohdr_t *)pHdrVoid;
	if ( !pHdr || !savedTexIdx || !savedSlots || count <= 0 )
		return;

	mstudiotexture_t *ptex = (mstudiotexture_t *)( (byte *)pHdr + pHdr->textureindex );
	for ( int k = 0; k < count; k++ )
	{
		int slot = savedSlots[k];
		if ( slot >= 0 && slot < pHdr->numtextures )
			ptex[slot].index = savedTexIdx[k];
	}
}
