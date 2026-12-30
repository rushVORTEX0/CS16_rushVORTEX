/*
Skin & Glove Changer Menu with Live 3D Preview Tabs (by rushVORTEX)
- WEAPON SKINS tab: dynamically scans models/skins/<weapon>/*.mdl (16+ finishes + custom user MDLs)
- GLOVE SKINS tab:  dynamically scans gfx/gloves/*_glove.tga (24+ gloves + custom user TGAs) with 3D preview
*/

#include "Framework.h"
#include "PicButton.h"
#include "CheckBox.h"
#include "Table.h"
#include "BaseModel.h"
#include "utlvector.h"

#include "const.h"
#include "ref_params.h"
#include "cl_entity.h"
#include "com_model.h"
#include "entity_types.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

struct SkinWeaponEntry
{
	const char *key;
	const char *displayName;
	const char *cvarName;
};

static const SkinWeaponEntry g_SkinWeapons[] = {
	{ "ak47",         "AK-47",        "cl_skin_ak47" },
	{ "m4a1",         "M4A1",         "cl_skin_m4a1" },
	{ "awp",          "AWP",          "cl_skin_awp" },
	{ "deagle",       "Desert Eagle", "cl_skin_deagle" },
	{ "usp",          "USP",          "cl_skin_usp" },
	{ "glock18",      "Glock-18",     "cl_skin_glock18" },
	{ "knife",        "Knife",        "cl_skin_knife" },
	{ "famas",        "FAMAS",        "cl_skin_famas" },
	{ "galil",        "Galil",        "cl_skin_galil" },
	{ "mp5",          "MP5",          "cl_skin_mp5" },
	{ "p90",          "P90",          "cl_skin_p90" },
	{ "scout",        "Scout",        "cl_skin_scout" },
	{ "aug",          "AUG",          "cl_skin_aug" },
	{ "sg552",        "SG 552",       "cl_skin_sg552" },
	{ "fiveseven",    "Five-SeveN",   "cl_skin_fiveseven" },
	{ "p228",         "P228",         "cl_skin_p228" },
	{ "elite",        "Dual Elites",  "cl_skin_elite" },
	{ "m3",           "M3",           "cl_skin_m3" },
	{ "xm1014",       "XM1014",       "cl_skin_xm1014" },
	{ "ump45",        "UMP-45",       "cl_skin_ump45" },
	{ "mac10",        "MAC-10",       "cl_skin_mac10" },
	{ "tmp",          "TMP",          "cl_skin_tmp" },
	{ "m249",         "M249",         "cl_skin_m249" },
	{ "g3sg1",        "G3SG1",        "cl_skin_g3sg1" },
	{ "sg550",        "SG 550",       "cl_skin_sg550" },
};

static const int NUM_SKIN_WEAPONS = (int)( sizeof( g_SkinWeapons ) / sizeof( g_SkinWeapons[0] ) );

static void PrettifyName( const char *raw, char *out, size_t outSize )
{
	if( !raw || !raw[0] || !stricmp( raw, "default" ) )
	{
		Q_strncpy( out, "Default (Original)", outSize );
		return;
	}

	bool capNext = true;
	size_t o = 0;
	for( const char *p = raw; *p && o + 1 < outSize; p++ )
	{
		if( *p == '_' || *p == '-' )
		{
			out[o++] = ' ';
			capNext = true;
		}
		else if( capNext )
		{
			out[o++] = (char)toupper( (unsigned char)*p );
			capNext = false;
		}
		else
		{
			out[o++] = *p;
		}
	}
	out[o] = '\0';
}

// --- Live 3D Viewmodel / Glove Preview Widget ---
class CMenuWeaponModelView : public CMenuBaseItem
{
public:
	CMenuWeaponModelView() : ent( NULL ), hPreviewPic( 0 ), dragActive( false ), prevX( 0 ), prevY( 0 ),
		yawOffset( 0.0f ), pitchOffset( 0.0f ), rendering( false )
	{
		memset( &refdef, 0, sizeof( refdef ) );
		szModelPath[0] = '\0';
		szPicPath[0] = '\0';
		refdef.fov_x = 65.0f;
	}

	void VidInit() override;
	void Draw() override;
	bool KeyDown( int key ) override;
	bool KeyUp( int key ) override;

	void SetModelPath( const char *path );
	void SetPreviewImage( const char *picPath );
	void ResetView();

	char szModelPath[256];
	char szPicPath[256];
	HIMAGE hPreviewPic;
	ref_viewpass_t refdef;
	cl_entity_t *ent;

private:
	void CalcFov();
	bool dragActive;
	int prevX, prevY;
	float yawOffset, pitchOffset;
	bool rendering;
};

void CMenuWeaponModelView::CalcFov()
{
	if( refdef.viewport[2] <= 0 || refdef.viewport[3] <= 0 )
		return;
	float x = refdef.viewport[2] / tan( DEG2RAD( refdef.fov_x ) * 0.5f );
	float half_fov_y = atan( refdef.viewport[3] / x );
	refdef.fov_y = RAD2DEG( half_fov_y ) * 2.0f;
}

void CMenuWeaponModelView::ResetView()
{
	yawOffset = 0.0f;
	pitchOffset = 0.0f;
}

void CMenuWeaponModelView::SetModelPath( const char *path )
{
	szPicPath[0] = '\0';
	hPreviewPic = 0;

	if( !path )
		szModelPath[0] = '\0';
	else
		Q_strncpy( szModelPath, path, sizeof( szModelPath ) );

	if( ent && szModelPath[0] )
	{
		EngFuncs::SetModel( ent, szModelPath );
		ent->curstate.sequence = 0;
		ent->curstate.frame = 0.0f;
		ent->curstate.animtime = gpGlobals->time;
	}
}

void CMenuWeaponModelView::SetPreviewImage( const char *picPath )
{
	szModelPath[0] = '\0';
	if( !picPath || !picPath[0] )
	{
		szPicPath[0] = '\0';
		hPreviewPic = 0;
		return;
	}
	if( !stricmp( szPicPath, picPath ) && hPreviewPic )
		return;
	Q_strncpy( szPicPath, picPath, sizeof( szPicPath ) );
	hPreviewPic = EngFuncs::PIC_Load( szPicPath );
}

void CMenuWeaponModelView::VidInit()
{
	CMenuBaseItem::VidInit();
	refdef.viewport[0] = m_scPos.x;
	refdef.viewport[1] = m_scPos.y;
	refdef.viewport[2] = m_scSize.w;
	refdef.viewport[3] = m_scSize.h;
	CalcFov();

	ent = EngFuncs::GetPlayerModel();
	if( ent )
	{
		memset( &ent->curstate, 0, sizeof( ent->curstate ) );
		memset( &ent->latched, 0, sizeof( ent->latched ) );
		ent->index = 0;
		ent->player = false;
		ent->curstate.number = 1;
		ent->curstate.scale = 1.0f;
		ent->curstate.framerate = 1.0f;
		ent->curstate.animtime = gpGlobals->time;
		ent->curstate.sequence = 0;
		ent->curstate.effects |= EF_FULLBRIGHT;
		ent->curstate.rendermode = kRenderNormal;
		ent->curstate.renderamt = 255;

		if( szModelPath[0] )
			EngFuncs::SetModel( ent, szModelPath );
	}
}

bool CMenuWeaponModelView::KeyDown( int key )
{
	if( UI::Key::IsLeftMouse( key ) && UI_CursorInRect( m_scPos, m_scSize ) )
	{
		dragActive = true;
		prevX = uiStatic.cursorX;
		prevY = uiStatic.cursorY;
		return true;
	}
	return CMenuBaseItem::KeyDown( key );
}

bool CMenuWeaponModelView::KeyUp( int key )
{
	if( UI::Key::IsLeftMouse( key ) && dragActive )
	{
		dragActive = false;
		return true;
	}
	return false;
}

static bool IsKnifeOrGlovePath( const char *path )
{
	if( !path || !path[0] )
		return false;
	for( const char *p = path; *p; p++ )
	{
		if( !strnicmp( p, "knife", 5 ) || !strnicmp( p, "skins/gloves", 12 ) || !strnicmp( p, "skins\\gloves", 12 ) )
			return true;
	}
	return false;
}

void CMenuWeaponModelView::Draw()
{
	UI_FillRect( m_scPos, m_scSize, 0xE60B0E14 );
	UI_DrawRectangleExt( m_scPos, m_scSize, dragActive ? 0xFFF5A623 : 0xFF303C4E, 1 );
	int topH = (int)( 2 * uiStatic.scaleY );
	if( topH < 2 ) topH = 2;
	UI_FillRect( m_scPos.x, m_scPos.y, m_scSize.w, topH, 0xFFF5A623 );

	if( szPicPath[0] )
	{
		if( !hPreviewPic )
			hPreviewPic = EngFuncs::PIC_Load( szPicPath );
		if( hPreviewPic )
		{
			CImage pic( hPreviewPic );
			UI_DrawPic( m_scPos.x + 2, m_scPos.y + 4, m_scSize.w - 4, m_scSize.h - (int)( 30 * uiStatic.scaleY ), uiColorWhite, pic );
		}
		UI_DrawString( uiStatic.hTinyFont,
			Point( m_scPos.x + 10, m_scPos.y + m_scSize.h - (int)( 24 * uiStatic.scaleY ) ),
			Size( m_scSize.w - 20, (int)( 20 * uiStatic.scaleY ) ),
			"LIVE SKYBOX PREVIEW", 0xFF9FB0C7,
			UI_TINY_CHAR_HEIGHT * uiStatic.scaleY, QM_CENTER, ETF_FORCECOL | ETF_NOSIZELIMIT );
		return;
	}

	if( dragActive )
	{
		int dx = uiStatic.cursorX - prevX;
		int dy = uiStatic.cursorY - prevY;
		yawOffset += dx * 0.45f;
		pitchOffset = bound( -35.0f, pitchOffset + dy * 0.35f, 35.0f );
		prevX = uiStatic.cursorX;
		prevY = uiStatic.cursorY;
	}

	if( !ent )
		ent = EngFuncs::GetPlayerModel();

	if( ent && szModelPath[0] && !rendering )
	{
		int vw = m_scSize.w - 4;
		int vh = m_scSize.h - 8;
		refdef.viewport[0] = m_scPos.x + 2;
		refdef.viewport[1] = m_scPos.y + 4;
		refdef.viewport[2] = ( vw > 16 ) ? vw : 16;
		refdef.viewport[3] = ( vh > 16 ) ? vh : 16;
		CalcFov();

		EngFuncs::ClearScene();
		EngFuncs::SetModel( ent, szModelPath );

		ent->player = false;
		ent->curstate.sequence = 0;
		ent->curstate.effects |= EF_FULLBRIGHT;
		ent->curstate.rendermode = kRenderNormal;
		ent->curstate.renderamt = 255;

		float swayYaw = dragActive ? 0.0f : sinf( uiStatic.realTime * 0.0014f ) * 10.0f;
		if( IsKnifeOrGlovePath( szModelPath ) )
		{
			ent->origin[0] = ent->curstate.origin[0] = 10.5f;
			ent->origin[1] = ent->curstate.origin[1] = 0.0f;
			ent->origin[2] = ent->curstate.origin[2] = -3.4f;
		}
		else
		{
			ent->origin[0] = ent->curstate.origin[0] = 6.0f;
			ent->origin[1] = ent->curstate.origin[1] = 0.0f;
			ent->origin[2] = ent->curstate.origin[2] = -0.8f;
		}

		ent->angles[0] = ent->curstate.angles[0] = pitchOffset;
		ent->angles[1] = ent->curstate.angles[1] = yawOffset + swayYaw;
		ent->angles[2] = ent->curstate.angles[2] = 0.0f;

		rendering = true;
		if( ent->model )
		{
			EngFuncs::CL_CreateVisibleEntity( ET_NORMAL, ent );
			EngFuncs::RenderScene( &refdef );
		}
		rendering = false;
	}
	else if( !szModelPath[0] )
	{
		UI_DrawString( uiStatic.hSmallFont, m_scPos, m_scSize, "No preview", 0xFF9FB0C7,
			UI_SMALL_CHAR_HEIGHT * uiStatic.scaleY, QM_CENTER, ETF_FORCECOL );
	}

	UI_DrawString( uiStatic.hTinyFont,
		Point( m_scPos.x + 10, m_scPos.y + m_scSize.h - (int)( 24 * uiStatic.scaleY ) ),
		Size( m_scSize.w - 20, (int)( 20 * uiStatic.scaleY ) ),
		"DRAG TO ROTATE 3D VIEW", 0xFF7D8FA8,
		UI_TINY_CHAR_HEIGHT * uiStatic.scaleY, QM_CENTER, ETF_FORCECOL | ETF_NOSIZELIMIT );
}

// --- Table Models ---
class CWeaponsListModel : public CMenuBaseModel
{
public:
	void Update() override { }
	int GetColumns() const override { return 2; }
	int GetRows() const override { return NUM_SKIN_WEAPONS; }
	const char *GetCellText( int line, int column ) override
	{
		if( line < 0 || line >= NUM_SKIN_WEAPONS )
			return "";
		if( column == 0 )
			return g_SkinWeapons[line].displayName;
		const char *cur = EngFuncs::GetCvarString( g_SkinWeapons[line].cvarName );
		PrettifyName( cur, buf, sizeof( buf ) );
		return buf;
	}
private:
	char buf[96];
};

class CSkinsListModel : public CMenuBaseModel
{
public:
	struct Entry
	{
		char id[64];
		char display[96];
	};

	CUtlVector<Entry> entries;

	void RefreshForWeapon( const char *weaponKey )
	{
		entries.RemoveAll();

		Entry def;
		Q_strncpy( def.id, "default", sizeof( def.id ) );
		Q_strncpy( def.display, "Default (Original)", sizeof( def.display ) );
		entries.AddToTail( def );

		if( !weaponKey || !weaponKey[0] )
			return;

		char pattern[160];
		snprintf( pattern, sizeof( pattern ), "models/skins/%s/*.mdl", weaponKey );

		int numFiles = 0;
		char **files = EngFuncs::GetFilesList( pattern, &numFiles, 1 );
		if( !files )
			return;

		for( int i = 0; i < numFiles; i++ )
		{
			if( !files[i] ) continue;
			const char *base = files[i];
			for( const char *p = files[i]; *p; p++ )
				if( *p == '/' || *p == '\\' ) base = p + 1;

			Entry e;
			Q_strncpy( e.id, base, sizeof( e.id ) );
			char *dot = strrchr( e.id, '.' );
			if( dot ) *dot = '\0';
			if( !e.id[0] || !stricmp( e.id, "default" ) ) continue;
			PrettifyName( e.id, e.display, sizeof( e.display ) );
			entries.AddToTail( e );
		}
	}

	void Update() override { }
	int GetColumns() const override { return 1; }
	int GetRows() const override { return entries.Count(); }
	const char *GetCellText( int line, int column ) override
	{
		if( line < 0 || line >= entries.Count() ) return "";
		return entries[line].display;
	}
};

class CGlovesListModel : public CMenuBaseModel
{
public:
	struct Entry
	{
		char id[64];
		char display[96];
	};

	CUtlVector<Entry> entries;

	void Refresh()
	{
		entries.RemoveAll();

		Entry def;
		Q_strncpy( def.id, "default", sizeof( def.id ) );
		Q_strncpy( def.display, "Default (Original Gloves)", sizeof( def.display ) );
		entries.AddToTail( def );

		int numFiles = 0;
		char **files = EngFuncs::GetFilesList( "gfx/gloves/*_glove.tga", &numFiles, 1 );
		if( !files )
			return;

		for( int i = 0; i < numFiles; i++ )
		{
			if( !files[i] ) continue;
			const char *base = files[i];
			for( const char *p = files[i]; *p; p++ )
				if( *p == '/' || *p == '\\' ) base = p + 1;

			Entry e;
			Q_strncpy( e.id, base, sizeof( e.id ) );
			size_t len = strlen( e.id );
			const char *suf = "_glove.tga";
			size_t slen = strlen( suf );
			if( len <= slen || stricmp( e.id + len - slen, suf ) != 0 )
				continue;
			e.id[len - slen] = '\0';
			if( !e.id[0] || !stricmp( e.id, "default" ) ) continue;
			PrettifyName( e.id, e.display, sizeof( e.display ) );
			entries.AddToTail( e );
		}
	}

	void Update() override { }
	int GetColumns() const override { return 2; }
	int GetRows() const override { return entries.Count(); }
	const char *GetCellText( int line, int column ) override
	{
		if( line < 0 || line >= entries.Count() ) return "";
		if( column == 0 ) return entries[line].display;
		const char *cur = EngFuncs::GetCvarString( "cl_glove_skin" );
		if( ( !cur || !cur[0] ) && !stricmp( entries[line].id, "default" ) )
			return "EQUIPPED";
		if( cur && !stricmp( cur, entries[line].id ) )
			return "EQUIPPED";
		return "";
	}
};

struct KnifeModelEntry
{
	const char *id;
	const char *displayName;
};

static const KnifeModelEntry g_KnifeModels[] = {
	{ "classic",    "Classic Knife" },
	{ "karambit",   "Karambit" },
	{ "butterfly",  "Butterfly Knife" },
	{ "m9_bayonet", "M9 Bayonet" },
	{ "talon",      "Talon Knife" },
	{ "skeleton",   "Skeleton Knife" },
	{ "stiletto",   "Stiletto Knife" },
};

static const int NUM_KNIFE_MODELS = (int)( sizeof( g_KnifeModels ) / sizeof( g_KnifeModels[0] ) );

class CKnifeModelsListModel : public CMenuBaseModel
{
public:
	void Update() override { }
	int GetColumns() const override { return 2; }
	int GetRows() const override { return NUM_KNIFE_MODELS; }
	const char *GetCellText( int line, int column ) override
	{
		if( line < 0 || line >= NUM_KNIFE_MODELS ) return "";
		if( column == 0 ) return g_KnifeModels[line].displayName;
		const char *cur = EngFuncs::GetCvarString( "cl_knife_model" );
		if( ( !cur || !cur[0] ) && !stricmp( g_KnifeModels[line].id, "classic" ) )
			return "ACTIVE";
		if( cur && !stricmp( cur, g_KnifeModels[line].id ) )
			return "ACTIVE";
		return "";
	}
};

class CKnivesListModel : public CMenuBaseModel
{
public:
	struct Entry
	{
		char id[64];
		char display[96];
	};

	CUtlVector<Entry> entries;

	void RefreshForModel( const char *modelId )
	{
		entries.RemoveAll();

		Entry def;
		Q_strncpy( def.id, "default", sizeof( def.id ) );
		Q_strncpy( def.display, "Default (Factory)", sizeof( def.display ) );
		entries.AddToTail( def );

		char pattern[160];
		if( !modelId || !modelId[0] || !stricmp( modelId, "classic" ) )
			snprintf( pattern, sizeof( pattern ), "models/skins/knife/*.mdl" );
		else
			snprintf( pattern, sizeof( pattern ), "models/skins/knife_%s/*.mdl", modelId );

		int numFiles = 0;
		char **files = EngFuncs::GetFilesList( pattern, &numFiles, 1 );
		if( !files )
			return;

		for( int i = 0; i < numFiles; i++ )
		{
			if( !files[i] ) continue;
			const char *base = files[i];
			for( const char *p = files[i]; *p; p++ )
				if( *p == '/' || *p == '\\' ) base = p + 1;

			Entry e;
			Q_strncpy( e.id, base, sizeof( e.id ) );
			char *dot = strrchr( e.id, '.' );
			if( dot ) *dot = '\0';
			if( !e.id[0] || !stricmp( e.id, "default" ) ) continue;
			PrettifyName( e.id, e.display, sizeof( e.display ) );
			entries.AddToTail( e );
		}
	}

	void Update() override { }
	int GetColumns() const override { return 2; }
	int GetRows() const override { return entries.Count(); }
	const char *GetCellText( int line, int column ) override
	{
		if( line < 0 || line >= entries.Count() ) return "";
		if( column == 0 ) return entries[line].display;
		const char *cur = EngFuncs::GetCvarString( "cl_skin_knife" );
		if( ( !cur || !cur[0] ) && !stricmp( entries[line].id, "default" ) )
			return "EQUIPPED";
		if( cur && !stricmp( cur, entries[line].id ) )
			return "EQUIPPED";
		return "";
	}
};

class CSkyboxesListModel : public CMenuBaseModel
{
public:
	struct Entry
	{
		char id[64];
		char display[96];
	};

	CUtlVector<Entry> entries;

	void Refresh()
	{
		entries.RemoveAll();

		Entry def;
		Q_strncpy( def.id, "default", sizeof( def.id ) );
		Q_strncpy( def.display, "Default (Map Sky)", sizeof( def.display ) );
		entries.AddToTail( def );

		int numFiles = 0;
		char **files = EngFuncs::GetFilesList( "gfx/env/rv_*ft.tga", &numFiles, 1 );
		if( !files )
			return;

		for( int i = 0; i < numFiles; i++ )
		{
			if( !files[i] ) continue;
			const char *base = files[i];
			for( const char *p = files[i]; *p; p++ )
				if( *p == '/' || *p == '\\' ) base = p + 1;

			Entry e;
			Q_strncpy( e.id, base, sizeof( e.id ) );
			size_t len = strlen( e.id );
			const char *suf = "ft.tga";
			size_t slen = strlen( suf );
			if( len <= slen || stricmp( e.id + len - slen, suf ) != 0 )
				continue;
			e.id[len - slen] = '\0';
			if( !e.id[0] ) continue;

			const char *prettySrc = e.id;
			if( !strnicmp( prettySrc, "rv_", 3 ) )
				prettySrc += 3;
			PrettifyName( prettySrc, e.display, sizeof( e.display ) );
			entries.AddToTail( e );
		}
	}

	void Update() override { }
	int GetColumns() const override { return 2; }
	int GetRows() const override { return entries.Count(); }
	const char *GetCellText( int line, int column ) override
	{
		if( line < 0 || line >= entries.Count() ) return "";
		if( column == 0 ) return entries[line].display;
		const char *cur = EngFuncs::GetCvarString( "cl_custom_sky" );
		if( ( !cur || !cur[0] ) && !stricmp( entries[line].id, "default" ) )
			return "EQUIPPED";
		if( cur && !stricmp( cur, entries[line].id ) )
			return "EQUIPPED";
		return "";
	}
};

// --- Main Skin & Glove Changer Menu ---
enum SkinTab
{
	TAB_WEAPONS  = 0,
	TAB_KNIVES   = 1,
	TAB_GLOVES   = 2,
	TAB_SKYBOXES = 3,
};

class CMenuSkinChanger : public CMenuFramework
{
public:
	CMenuSkinChanger() : CMenuFramework( "CMenuSkinChanger" ), curWeaponIdx( 0 ), curSkinIdx( 0 ), curKnifeModelIdx( 0 ), activeTab( TAB_WEAPONS ) { }

private:
	void _Init() override;
	void _VidInit() override;
	void SaveAndPopMenu() override;
	void SwitchTab( SkinTab tab );
	void OnWeaponSelected();
	void OnSkinSelected( bool applyCvar );
	void OnKnifeModelSelected( bool applyCvar );
	void OnKnifeSelected( bool applyCvar );
	void OnGloveSelected( bool applyCvar );
	void OnSkyboxSelected( bool applyCvar );
	void ResetCurrentWeapon();
	void ResetAllWeapons();
	void ResetKnife();
	void ResetGloves();
	void ResetSkybox();
	void ResetPreviewAngle();

	CMenuCheckBox enableChk;
	CMenuPicButton weaponsTabBtn;
	CMenuPicButton knivesTabBtn;
	CMenuPicButton glovesTabBtn;
	CMenuPicButton skyTabBtn;

	CMenuTable weaponsTable;
	CMenuTable skinsTable;
	CMenuTable knifeModelsTable;
	CMenuTable knivesTable;
	CMenuTable glovesTable;
	CMenuTable skyboxesTable;
	CMenuWeaponModelView preview;

	CMenuPicButton resetWeaponBtn;
	CMenuPicButton resetAllBtn;
	CMenuPicButton resetViewBtn;
	CMenuPicButton doneBtn;

	CWeaponsListModel weaponsModel;
	CSkinsListModel skinsModel;
	CKnifeModelsListModel knifeModelsModel;
	CKnivesListModel knivesModel;
	CGlovesListModel glovesModel;
	CSkyboxesListModel skyboxesModel;

	int curWeaponIdx;
	int curSkinIdx;
	int curKnifeModelIdx;
	SkinTab activeTab;
};

void CMenuSkinChanger::SwitchTab( SkinTab tab )
{
	activeTab = tab;
	weaponsTabBtn.bSelected = ( activeTab == TAB_WEAPONS );
	knivesTabBtn.bSelected  = ( activeTab == TAB_KNIVES );
	glovesTabBtn.bSelected  = ( activeTab == TAB_GLOVES );
	skyTabBtn.bSelected     = ( activeTab == TAB_SKYBOXES );

	weaponsTable.SetVisibility( activeTab == TAB_WEAPONS );
	skinsTable.SetVisibility( activeTab == TAB_WEAPONS );
	knifeModelsTable.SetVisibility( activeTab == TAB_KNIVES );
	knivesTable.SetVisibility( activeTab == TAB_KNIVES );
	glovesTable.SetVisibility( activeTab == TAB_GLOVES );
	skyboxesTable.SetVisibility( activeTab == TAB_SKYBOXES );
	resetViewBtn.SetVisibility( activeTab != TAB_SKYBOXES );

	if( activeTab == TAB_KNIVES )
	{
		const char *curModel = EngFuncs::GetCvarString( "cl_knife_model" );
		int mIdx = 0;
		for( int i = 0; i < NUM_KNIFE_MODELS; i++ )
		{
			if( curModel && !stricmp( g_KnifeModels[i].id, curModel ) )
			{
				mIdx = i;
				break;
			}
		}
		curKnifeModelIdx = mIdx;
		knifeModelsTable.SetCurrentIndex( mIdx );
		resetWeaponBtn.SetNameAndStatus( "Reset Knife", "Revert to Classic CS 1.6 knife." );
		OnKnifeModelSelected( false );
	}
	else if( activeTab == TAB_GLOVES )
	{
		glovesModel.Refresh();
		const char *cur = EngFuncs::GetCvarString( "cl_glove_skin" );
		int match = 0;
		for( int i = 0; i < glovesModel.entries.Count(); i++ )
		{
			if( cur && !stricmp( glovesModel.entries[i].id, cur ) )
			{
				match = i;
				break;
			}
		}
		glovesTable.SetCurrentIndex( match );
		resetWeaponBtn.SetNameAndStatus( "Reset Gloves", "Revert to original CS 1.6 gloves." );
		OnGloveSelected( false );
	}
	else if( activeTab == TAB_SKYBOXES )
	{
		skyboxesModel.Refresh();
		const char *cur = EngFuncs::GetCvarString( "cl_custom_sky" );
		int match = 0;
		for( int i = 0; i < skyboxesModel.entries.Count(); i++ )
		{
			if( cur && !stricmp( skyboxesModel.entries[i].id, cur ) )
			{
				match = i;
				break;
			}
		}
		skyboxesTable.SetCurrentIndex( match );
		resetWeaponBtn.SetNameAndStatus( "Reset Sky", "Revert to map default skybox." );
		OnSkyboxSelected( false );
	}
	else
	{
		resetWeaponBtn.SetNameAndStatus( "Reset Weapon", "Revert selected weapon to its original CS 1.6 model." );
		OnWeaponSelected();
	}
}

void CMenuSkinChanger::OnWeaponSelected()
{
	if( activeTab != TAB_WEAPONS ) return;
	int idx = weaponsTable.GetCurrentIndex();
	if( idx < 0 || idx >= NUM_SKIN_WEAPONS ) return;
	curWeaponIdx = idx;

	skinsModel.RefreshForWeapon( g_SkinWeapons[curWeaponIdx].key );

	const char *equipped = EngFuncs::GetCvarString( g_SkinWeapons[curWeaponIdx].cvarName );
	int matchRow = 0;
	if( equipped && equipped[0] )
	{
		for( int i = 0; i < skinsModel.entries.Count(); i++ )
		{
			if( !stricmp( skinsModel.entries[i].id, equipped ) )
			{
				matchRow = i;
				break;
			}
		}
	}
	skinsTable.SetCurrentIndex( matchRow );
	curSkinIdx = matchRow;
	OnSkinSelected( false );
}

void CMenuSkinChanger::OnSkinSelected( bool applyCvar )
{
	if( activeTab != TAB_WEAPONS ) return;
	int sIdx = skinsTable.GetCurrentIndex();
	if( sIdx < 0 || sIdx >= skinsModel.entries.Count() ) return;
	curSkinIdx = sIdx;

	const SkinWeaponEntry &weap = g_SkinWeapons[curWeaponIdx];
	const CSkinsListModel::Entry &skin = skinsModel.entries[curSkinIdx];

	if( applyCvar )
		EngFuncs::CvarSetString( weap.cvarName, skin.id );

	char modelPath[256];
	if( !stricmp( skin.id, "default" ) )
		snprintf( modelPath, sizeof( modelPath ), "models/v_%s.mdl", weap.key );
	else
		snprintf( modelPath, sizeof( modelPath ), "models/skins/%s/%s.mdl", weap.key, skin.id );

	preview.SetModelPath( modelPath );
}

void CMenuSkinChanger::OnKnifeModelSelected( bool applyCvar )
{
	int mIdx = knifeModelsTable.GetCurrentIndex();
	if( mIdx < 0 || mIdx >= NUM_KNIFE_MODELS ) return;
	curKnifeModelIdx = mIdx;

	const char *modelId = g_KnifeModels[curKnifeModelIdx].id;
	if( applyCvar )
		EngFuncs::CvarSetString( "cl_knife_model", modelId );

	knivesModel.RefreshForModel( modelId );
	const char *curSkin = EngFuncs::GetCvarString( "cl_skin_knife" );
	int match = 0;
	for( int i = 0; i < knivesModel.entries.Count(); i++ )
	{
		if( curSkin && !stricmp( knivesModel.entries[i].id, curSkin ) )
		{
			match = i;
			break;
		}
	}
	knivesTable.SetCurrentIndex( match );
	OnKnifeSelected( false );
}

void CMenuSkinChanger::OnKnifeSelected( bool applyCvar )
{
	int kIdx = knivesTable.GetCurrentIndex();
	if( kIdx < 0 || kIdx >= knivesModel.entries.Count() ) return;

	const char *modelId = g_KnifeModels[curKnifeModelIdx].id;
	const CKnivesListModel::Entry &knife = knivesModel.entries[kIdx];
	if( applyCvar )
		EngFuncs::CvarSetString( "cl_skin_knife", knife.id );

	char modelPath[256];
	if( !stricmp( modelId, "classic" ) )
	{
		if( !stricmp( knife.id, "default" ) )
			snprintf( modelPath, sizeof( modelPath ), "models/v_knife.mdl" );
		else
			snprintf( modelPath, sizeof( modelPath ), "models/skins/knife/%s.mdl", knife.id );
	}
	else
	{
		snprintf( modelPath, sizeof( modelPath ), "models/skins/knife_%s/%s.mdl", modelId, knife.id );
	}

	preview.SetModelPath( modelPath );
}

void CMenuSkinChanger::OnGloveSelected( bool applyCvar )
{
	int gIdx = glovesTable.GetCurrentIndex();
	if( gIdx < 0 || gIdx >= glovesModel.entries.Count() ) return;

	const CGlovesListModel::Entry &glove = glovesModel.entries[gIdx];
	if( applyCvar )
		EngFuncs::CvarSetString( "cl_glove_skin", glove.id );

	char modelPath[256];
	if( !stricmp( glove.id, "default" ) )
		snprintf( modelPath, sizeof( modelPath ), "models/v_knife.mdl" );
	else
		snprintf( modelPath, sizeof( modelPath ), "models/skins/gloves/%s.mdl", glove.id );

	preview.SetModelPath( modelPath );
}

void CMenuSkinChanger::OnSkyboxSelected( bool applyCvar )
{
	int sIdx = skyboxesTable.GetCurrentIndex();
	if( sIdx < 0 || sIdx >= skyboxesModel.entries.Count() ) return;

	const CSkyboxesListModel::Entry &sky = skyboxesModel.entries[sIdx];
	if( applyCvar )
	{
		EngFuncs::CvarSetString( "cl_custom_sky", sky.id );
		if( stricmp( sky.id, "default" ) != 0 )
		{
			char cmd[128];
			snprintf( cmd, sizeof( cmd ), "loadsky %s\n", sky.id );
			EngFuncs::ClientCmd( false, cmd );
		}
	}

	char picPath[256];
	if( !stricmp( sky.id, "default" ) )
		snprintf( picPath, sizeof( picPath ), "gfx/env/Desft.tga" );
	else
		snprintf( picPath, sizeof( picPath ), "gfx/env/%sft.tga", sky.id );

	preview.SetPreviewImage( picPath );
}

void CMenuSkinChanger::ResetCurrentWeapon()
{
	if( activeTab == TAB_KNIVES )
	{
		ResetKnife();
		return;
	}
	if( activeTab == TAB_GLOVES )
	{
		ResetGloves();
		return;
	}
	if( activeTab == TAB_SKYBOXES )
	{
		ResetSkybox();
		return;
	}
	if( curWeaponIdx < 0 || curWeaponIdx >= NUM_SKIN_WEAPONS ) return;
	EngFuncs::CvarSetString( g_SkinWeapons[curWeaponIdx].cvarName, "default" );
	skinsTable.SetCurrentIndex( 0 );
	OnSkinSelected( false );
}

void CMenuSkinChanger::ResetKnife()
{
	EngFuncs::CvarSetString( "cl_knife_model", "classic" );
	EngFuncs::CvarSetString( "cl_skin_knife", "default" );
	curKnifeModelIdx = 0;
	knifeModelsTable.SetCurrentIndex( 0 );
	OnKnifeModelSelected( false );
}

void CMenuSkinChanger::ResetGloves()
{
	EngFuncs::CvarSetString( "cl_glove_skin", "default" );
	glovesTable.SetCurrentIndex( 0 );
	OnGloveSelected( false );
}

void CMenuSkinChanger::ResetSkybox()
{
	EngFuncs::CvarSetString( "cl_custom_sky", "default" );
	skyboxesTable.SetCurrentIndex( 0 );
	OnSkyboxSelected( false );
}

void CMenuSkinChanger::ResetAllWeapons()
{
	for( int i = 0; i < NUM_SKIN_WEAPONS; i++ )
		EngFuncs::CvarSetString( g_SkinWeapons[i].cvarName, "default" );
	EngFuncs::CvarSetString( "cl_knife_model", "classic" );
	EngFuncs::CvarSetString( "cl_glove_skin", "default" );
	EngFuncs::CvarSetString( "cl_custom_sky", "default" );
	if( activeTab == TAB_KNIVES )
	{
		curKnifeModelIdx = 0;
		knifeModelsTable.SetCurrentIndex( 0 );
		OnKnifeModelSelected( false );
	}
	else if( activeTab == TAB_GLOVES )
	{
		glovesTable.SetCurrentIndex( 0 );
		OnGloveSelected( false );
	}
	else if( activeTab == TAB_SKYBOXES )
	{
		skyboxesTable.SetCurrentIndex( 0 );
		OnSkyboxSelected( false );
	}
	else
	{
		skinsTable.SetCurrentIndex( 0 );
		OnSkinSelected( false );
	}
}

void CMenuSkinChanger::ResetPreviewAngle()
{
	preview.ResetView();
}

void CMenuSkinChanger::SaveAndPopMenu()
{
	enableChk.WriteCvar();
	CMenuFramework::SaveAndPopMenu();
}

void CMenuSkinChanger::_Init()
{
	banner.szName = "SKIN & GLOVE CHANGER";
	banner.SetRect( 48, 28, 600, 56 );
	AddItem( banner );

	enableChk.SetNameAndStatus( "Enable Skin Changer", "Toggle custom weapon finishes on or off." );
	enableChk.LinkCvar( "cl_skin_enable" );
	enableChk.bUpdateImmediately = true;
	enableChk.SetRect( 670, 42, 24, 24 );
	AddItem( enableChk );

	weaponsTabBtn.SetNameAndStatus( "WEAPON SKINS", "Browse finishes across weapons (plus custom MDLs)." );
	weaponsTabBtn.SetRect( 48, 92, 224, 36 );
	SET_EVENT_MULTI( weaponsTabBtn.onReleased, {
		((CMenuSkinChanger*)pExtra)->SwitchTab( TAB_WEAPONS );
	});
	weaponsTabBtn.onReleased.pExtra = this;
	AddItem( weaponsTabBtn );

	knivesTabBtn.SetNameAndStatus( "KNIFE SKINS", "Choose CS2 knife model (Karambit, Butterfly, M9...) and 24 finishes." );
	knivesTabBtn.SetRect( 282, 92, 224, 36 );
	SET_EVENT_MULTI( knivesTabBtn.onReleased, {
		((CMenuSkinChanger*)pExtra)->SwitchTab( TAB_KNIVES );
	});
	knivesTabBtn.onReleased.pExtra = this;
	AddItem( knivesTabBtn );

	glovesTabBtn.SetNameAndStatus( "GLOVE SKINS", "Browse 24+ tactical glove skins with live 3D preview." );
	glovesTabBtn.SetRect( 516, 92, 224, 36 );
	SET_EVENT_MULTI( glovesTabBtn.onReleased, {
		((CMenuSkinChanger*)pExtra)->SwitchTab( TAB_GLOVES );
	});
	glovesTabBtn.onReleased.pExtra = this;
	AddItem( glovesTabBtn );

	skyTabBtn.SetNameAndStatus( "SKYBOXES", "Pick Cosmic Saturn, Aurora, Synthwave & more HD skyboxes." );
	skyTabBtn.SetRect( 750, 92, 224, 36 );
	SET_EVENT_MULTI( skyTabBtn.onReleased, {
		((CMenuSkinChanger*)pExtra)->SwitchTab( TAB_SKYBOXES );
	});
	skyTabBtn.onReleased.pExtra = this;
	AddItem( skyTabBtn );

	weaponsTable.SetModel( &weaponsModel );
	weaponsTable.SetHeaderText( 0, "Weapon" );
	weaponsTable.SetHeaderText( 1, "Equipped Skin" );
	weaponsTable.SetColumnWidth( 0, 0.44f );
	weaponsTable.SetColumnWidth( 1, 0.56f );
	weaponsTable.SetRect( 48, 140, 300, 524 );
	weaponsTable.onChanged = VoidCb( &CMenuSkinChanger::OnWeaponSelected );
	AddItem( weaponsTable );

	skinsTable.SetModel( &skinsModel );
	skinsTable.SetHeaderText( 0, "Available Weapon Skins" );
	skinsTable.SetColumnWidth( 0, 1.0f );
	skinsTable.SetRect( 366, 140, 250, 524 );
	SET_EVENT_MULTI( skinsTable.onChanged, {
		((CMenuSkinChanger*)pExtra)->OnSkinSelected( true );
	});
	skinsTable.onChanged.pExtra = this;
	AddItem( skinsTable );

	knifeModelsTable.SetModel( &knifeModelsModel );
	knifeModelsTable.SetHeaderText( 0, "Knife Model" );
	knifeModelsTable.SetHeaderText( 1, "Status" );
	knifeModelsTable.SetColumnWidth( 0, 0.68f );
	knifeModelsTable.SetColumnWidth( 1, 0.32f );
	knifeModelsTable.SetRect( 48, 140, 260, 524 );
	SET_EVENT_MULTI( knifeModelsTable.onChanged, {
		((CMenuSkinChanger*)pExtra)->OnKnifeModelSelected( true );
	});
	knifeModelsTable.onChanged.pExtra = this;
	AddItem( knifeModelsTable );

	knivesTable.SetModel( &knivesModel );
	knivesTable.SetHeaderText( 0, "Knife Finish" );
	knivesTable.SetHeaderText( 1, "Status" );
	knivesTable.SetColumnWidth( 0, 0.72f );
	knivesTable.SetColumnWidth( 1, 0.28f );
	knivesTable.SetRect( 326, 140, 290, 524 );
	SET_EVENT_MULTI( knivesTable.onChanged, {
		((CMenuSkinChanger*)pExtra)->OnKnifeSelected( true );
	});
	knivesTable.onChanged.pExtra = this;
	AddItem( knivesTable );

	glovesTable.SetModel( &glovesModel );
	glovesTable.SetHeaderText( 0, "Glove Skin" );
	glovesTable.SetHeaderText( 1, "Status" );
	glovesTable.SetColumnWidth( 0, 0.72f );
	glovesTable.SetColumnWidth( 1, 0.28f );
	glovesTable.SetRect( 48, 140, 568, 524 );
	SET_EVENT_MULTI( glovesTable.onChanged, {
		((CMenuSkinChanger*)pExtra)->OnGloveSelected( true );
	});
	glovesTable.onChanged.pExtra = this;
	AddItem( glovesTable );

	skyboxesTable.SetModel( &skyboxesModel );
	skyboxesTable.SetHeaderText( 0, "Skybox Theme" );
	skyboxesTable.SetHeaderText( 1, "Status" );
	skyboxesTable.SetColumnWidth( 0, 0.72f );
	skyboxesTable.SetColumnWidth( 1, 0.28f );
	skyboxesTable.SetRect( 48, 140, 568, 524 );
	SET_EVENT_MULTI( skyboxesTable.onChanged, {
		((CMenuSkinChanger*)pExtra)->OnSkyboxSelected( true );
	});
	skyboxesTable.onChanged.pExtra = this;
	AddItem( skyboxesTable );

	preview.SetRect( 634, 140, 342, 340 );
	AddItem( preview );

	resetViewBtn.SetNameAndStatus( "Reset 3D View", "Reset camera rotation angle." );
	resetViewBtn.SetRect( 634, 492, 342, 36 );
	resetViewBtn.onReleased = VoidCb( &CMenuSkinChanger::ResetPreviewAngle );
	AddItem( resetViewBtn );

	resetWeaponBtn.SetNameAndStatus( "Reset Weapon", "Revert selected weapon to its original CS 1.6 model." );
	resetWeaponBtn.SetRect( 634, 536, 166, 38 );
	resetWeaponBtn.onReleased = VoidCb( &CMenuSkinChanger::ResetCurrentWeapon );
	AddItem( resetWeaponBtn );

	resetAllBtn.SetNameAndStatus( "Reset All", "Revert all weapons and gloves to defaults." );
	resetAllBtn.SetRect( 810, 536, 166, 38 );
	resetAllBtn.onReleased = VoidCb( &CMenuSkinChanger::ResetAllWeapons );
	AddItem( resetAllBtn );

	doneBtn.SetNameAndStatus( "Done", "Save skin & glove selections and return." );
	doneBtn.SetRect( 634, 620, 342, 44 );
	doneBtn.onReleased = VoidCb( &CMenuSkinChanger::SaveAndPopMenu );
	AddItem( doneBtn );
}

void CMenuSkinChanger::_VidInit()
{
	enableChk.UpdateEditable();
	SwitchTab( activeTab );
}

ADD_MENU( menu_skinchanger, CMenuSkinChanger, UI_SkinChanger_Menu );
