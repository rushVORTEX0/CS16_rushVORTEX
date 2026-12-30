/*
Modern Crosshair Studio for Counter-Strike 1.6 Enhanced Edition
*/

#include "Framework.h"
#include "PicButton.h"
#include "Slider.h"
#include "CheckBox.h"
#include "SpinControl.h"
#include "StringArrayModel.h"

#include <stdio.h>
#include <math.h>

static const char *g_szXhairStyles[] = {
	"Static",
	"Dynamic (Move + Shoot)",
	"Shoot Only Dynamic",
	"Dot Only"
};

class CMenuCrosshairStudioPreview : public CMenuBaseItem
{
public:
	CMenuCrosshairStudioPreview() : bgMode( 0 )
	{
		iFlags = QMF_INACTIVE;
	}

	int bgMode; // 0 = Dark, 1 = Dust Bright, 2 = Sky Blue

	float gap;
	float size;
	float thick;
	float pad;
	float outlineAlpha;
	float dotSize;
	float dotAlpha;
	bool  dot;
	bool  xhairT;
	int   style;
	int   r, g, b, a;

	void Draw() override;
};

void CMenuCrosshairStudioPreview::Draw()
{
	unsigned int bgCol = 0xFF141B24;
	if( bgMode == 1 )
		bgCol = 0xFFC8A97E; // Dust2 sandstone
	else if( bgMode == 2 )
		bgCol = 0xFF6B9EC9; // Sky blue

	UI_FillRect( m_scPos, m_scSize, bgCol );
	UI_DrawRectangleExt( m_scPos, m_scSize, 0xFF2E3E56, 1 );

	// Subtle grid lines so user can judge exact centering
	int cx = m_scPos.x + m_scSize.w / 2;
	int cy = m_scPos.y + m_scSize.h / 2;
	UI_FillRect( cx, m_scPos.y + 1, 1, m_scSize.h - 2, 0x20FFFFFF );
	UI_FillRect( m_scPos.x + 1, cy, m_scSize.w - 2, 1, 0x20FFFFFF );

	// Scale preview relative to a 720p virtual scale for crisp visualization
	float scale = (float)uiStatic.scaleY * 1.6f;
	int iGap = (int)floorf( ( 4.0f + gap ) * scale + 0.5f );
	int iLen = (int)floorf( size * scale + 0.5f );
	int iThick = (int)floorf( thick * scale + 0.5f );
	if( iThick < 1 ) iThick = 1;
	int iDot = ( dotSize > 0.0f ) ? (int)floorf( dotSize * scale + 0.5f ) : iThick;
	if( iDot < 1 ) iDot = 1;
	int iPad = ( pad > 0.0f ) ? (int)floorf( pad + 0.5f ) : 0;
	if( pad > 0.0f && iPad < 1 ) iPad = 1;

	int x0 = cx - iThick / 2;
	int y0 = cy - iThick / 2;
	int x1 = x0 + iThick;
	int y1 = y0 + iThick;

	int dx0 = cx - iDot / 2;
	int dy0 = cy - iDot / 2;
	int dx1 = dx0 + iDot;
	int dy1 = dy0 + iDot;

	int leftIn = cx - iGap - iThick / 2;
	int rightIn = leftIn + 2 * iGap + iThick;
	int topIn = cy - iGap - iThick / 2;
	int botIn = topIn + 2 * iGap + iThick;

	int leftOut = leftIn - iLen;
	int rightOut = rightIn + iLen;
	int topOut = topIn - iLen;
	int botOut = botIn + iLen;

	bool drawArms = ( style != 3 && iLen > 0 );
	bool drawDot = ( dot || style == 3 );

	unsigned int outCol = PackAlpha( 0xFF000000, bound( 0, (int)outlineAlpha, 255 ) );
	unsigned int armCol = PackRGBA( bound( 0, r, 255 ), bound( 0, g, 255 ), bound( 0, b, 255 ), bound( 0, a, 255 ) );
	unsigned int dotCol = PackRGBA( bound( 0, r, 255 ), bound( 0, g, 255 ), bound( 0, b, 255 ), bound( 0, (int)dotAlpha, 255 ) );

	if( iPad > 0 && outlineAlpha > 0.0f )
	{
		if( drawDot )
			UI_FillRect( dx0 - iPad, dy0 - iPad, ( dx1 - dx0 ) + iPad * 2, ( dy1 - dy0 ) + iPad * 2, outCol );
		if( drawArms )
		{
			if( !xhairT )
				UI_FillRect( x0 - iPad, topOut - iPad, ( x1 - x0 ) + iPad * 2, ( topIn - topOut ) + iPad * 2, outCol );
			UI_FillRect( x0 - iPad, botIn - iPad, ( x1 - x0 ) + iPad * 2, ( botOut - botIn ) + iPad * 2, outCol );
			UI_FillRect( leftOut - iPad, y0 - iPad, ( leftIn - leftOut ) + iPad * 2, ( y1 - y0 ) + iPad * 2, outCol );
			UI_FillRect( rightIn - iPad, y0 - iPad, ( rightOut - rightIn ) + iPad * 2, ( y1 - y0 ) + iPad * 2, outCol );
		}
	}

	if( drawArms )
	{
		if( !xhairT )
			UI_FillRect( x0, topOut, x1 - x0, topIn - topOut, armCol );
		UI_FillRect( x0, botIn, x1 - x0, botOut - botIn, armCol );
		UI_FillRect( leftOut, y0, leftIn - leftOut, y1 - y0, armCol );
		UI_FillRect( rightIn, y0, rightOut - rightIn, y1 - y0, armCol );
	}

	if( drawDot )
		UI_FillRect( dx0, dy0, dx1 - dx0, dy1 - dy0, dotCol );

	// Corner label
	const char *bgLabel = ( bgMode == 0 ) ? "LIVE PREVIEW  |  DARK" : ( bgMode == 1 ? "LIVE PREVIEW  |  DUST" : "LIVE PREVIEW  |  SKY" );
	UI_DrawString( uiStatic.hTinyFont, Point( m_scPos.x + 10, m_scPos.y + 8 ),
		Size( m_scSize.w - 20, 20 ), bgLabel, bgMode == 0 ? 0xFF9FB0C7 : 0xFF141820,
		UI_TINY_CHAR_HEIGHT * uiStatic.scaleY, QM_LEFT, ETF_FORCECOL | ETF_NOSIZELIMIT );
}

class CMenuCrosshair : public CMenuFramework
{
public:
	CMenuCrosshair() : CMenuFramework( "CMenuCrosshair" ) { }

	void SaveAndPopMenu() override;
	void Draw() override;

private:
	void _Init() override;
	void _VidInit() override;
	void LoadValues();
	void SyncPreview();
	void ApplyColorToCvar();
	void ApplyPreset( int idx );
	void SetSwatch( int cr, int cg, int cb );
	void CycleBackground();
	void SaveCustomSlot( int slot );
	void LoadCustomSlot( int slot );

	CMenuCheckBox useXhair;
	CMenuSpinControl styleSpin;
	CMenuCheckBox dot;
	CMenuCheckBox xhairT;
	CMenuCheckBox followRecoil;
	CMenuCheckBox sniperDot;

	CMenuSlider size;
	CMenuSlider thick;
	CMenuSlider gap;
	CMenuSlider pad;
	CMenuSlider outlineAlpha;
	CMenuSlider dotSize;
	CMenuSlider dotAlpha;

	CMenuSlider colR;
	CMenuSlider colG;
	CMenuSlider colB;
	CMenuSlider colA;

	CMenuPicButton presetBtns[6];
	CMenuPicButton proPresetBtns[4];
	CMenuPicButton swatchBtns[6];
	CMenuPicButton bgToggleBtn;
	CMenuPicButton saveSlotBtns[2];
	CMenuPicButton loadSlotBtns[2];
	CMenuPicButton doneBtn;
	CMenuPicButton cancelBtn;

	CMenuCrosshairStudioPreview preview;
};

void CMenuCrosshair::Draw()
{
	SyncPreview();
	CMenuFramework::Draw();
}

void CMenuCrosshair::SyncPreview()
{
	preview.style = (int)styleSpin.GetCurrentValue();
	preview.dot = dot.bChecked;
	preview.xhairT = xhairT.bChecked;
	preview.size = size.GetCurrentValue();
	preview.thick = thick.GetCurrentValue();
	preview.gap = gap.GetCurrentValue();
	preview.pad = pad.GetCurrentValue();
	preview.outlineAlpha = outlineAlpha.GetCurrentValue();
	preview.dotSize = dotSize.GetCurrentValue();
	preview.dotAlpha = dotAlpha.GetCurrentValue();
	preview.r = (int)colR.GetCurrentValue();
	preview.g = (int)colG.GetCurrentValue();
	preview.b = (int)colB.GetCurrentValue();
	preview.a = (int)colA.GetCurrentValue();
}

void CMenuCrosshair::ApplyColorToCvar()
{
	char buf[64];
	snprintf( buf, sizeof( buf ), "%d %d %d %d",
		(int)colR.GetCurrentValue(),
		(int)colG.GetCurrentValue(),
		(int)colB.GetCurrentValue(),
		(int)colA.GetCurrentValue() );
	EngFuncs::CvarSetString( "xhair_color", buf );
}

void CMenuCrosshair::SetSwatch( int cr, int cg, int cb )
{
	colR.SetCurrentValue( (float)cr );
	colG.SetCurrentValue( (float)cg );
	colB.SetCurrentValue( (float)cb );
	colA.SetCurrentValue( 255.0f );
	ApplyColorToCvar();
}

void CMenuCrosshair::CycleBackground()
{
	preview.bgMode = ( preview.bgMode + 1 ) % 3;
}

void CMenuCrosshair::SaveCustomSlot( int slot )
{
	// Commit current UI values to cvars first
	useXhair.WriteCvar();
	styleSpin.WriteCvar();
	dot.WriteCvar();
	xhairT.WriteCvar();
	followRecoil.WriteCvar();
	sniperDot.WriteCvar();
	size.WriteCvar();
	thick.WriteCvar();
	gap.WriteCvar();
	pad.WriteCvar();
	outlineAlpha.WriteCvar();
	dotSize.WriteCvar();
	dotAlpha.WriteCvar();
	ApplyColorToCvar();

	char path[128];
	snprintf( path, sizeof( path ), "cstrike/xhair_slot%d.cfg", slot );
	FILE *f = fopen( path, "w" );
	if( !f )
		return;

	fprintf( f, "xhair_enable %d\n", useXhair.bChecked ? 1 : 0 );
	fprintf( f, "xhair_style %d\n", (int)styleSpin.GetCurrentValue() );
	fprintf( f, "xhair_dot %d\n", dot.bChecked ? 1 : 0 );
	fprintf( f, "xhair_t %d\n", xhairT.bChecked ? 1 : 0 );
	fprintf( f, "xhair_follow_recoil %d\n", followRecoil.bChecked ? 1 : 0 );
	fprintf( f, "xhair_sniper_dot %d\n", sniperDot.bChecked ? 1 : 0 );
	fprintf( f, "xhair_size %.2f\n", size.GetCurrentValue() );
	fprintf( f, "xhair_thick %.2f\n", thick.GetCurrentValue() );
	fprintf( f, "xhair_gap %.2f\n", gap.GetCurrentValue() );
	fprintf( f, "xhair_pad %.2f\n", pad.GetCurrentValue() );
	fprintf( f, "xhair_outline_alpha %.0f\n", outlineAlpha.GetCurrentValue() );
	fprintf( f, "xhair_dot_size %.2f\n", dotSize.GetCurrentValue() );
	fprintf( f, "xhair_dot_alpha %.0f\n", dotAlpha.GetCurrentValue() );
	fprintf( f, "xhair_color %d %d %d %d\n",
		(int)colR.GetCurrentValue(), (int)colG.GetCurrentValue(),
		(int)colB.GetCurrentValue(), (int)colA.GetCurrentValue() );
	fclose( f );
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCrosshair::LoadCustomSlot( int slot )
{
	char path[128];
	snprintf( path, sizeof( path ), "cstrike/xhair_slot%d.cfg", slot );
	FILE *f = fopen( path, "r" );
	if( !f )
	{
		PlayLocalSound( uiStatic.sounds[SND_BUZZ] );
		return;
	}

	char line[256];
	while( fgets( line, sizeof( line ), f ) )
	{
		char key[64];
		char val[160];
		if( sscanf( line, "%63s %159[^\r\n]", key, val ) != 2 )
			continue;

		float fv = (float)atof( val );
		if( !strcmp( key, "xhair_color" ) )
		{
			int cr = 0, cg = 255, cb = 170, ca = 255;
			if( sscanf( val, "%d %d %d %d", &cr, &cg, &cb, &ca ) >= 3 )
			{
				colR.SetCurrentValue( (float)bound( 0, cr, 255 ) );
				colG.SetCurrentValue( (float)bound( 0, cg, 255 ) );
				colB.SetCurrentValue( (float)bound( 0, cb, 255 ) );
				colA.SetCurrentValue( (float)bound( 0, ca, 255 ) );
				ApplyColorToCvar();
			}
		}
		else
		{
			EngFuncs::CvarSetValue( key, fv );
			if( !strcmp( key, "xhair_enable" ) )            { useXhair.bChecked = ( fv != 0.0f ); useXhair.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_style" ) )        { styleSpin.SetCurrentValue( fv ); styleSpin.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_dot" ) )          { dot.bChecked = ( fv != 0.0f ); dot.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_t" ) )            { xhairT.bChecked = ( fv != 0.0f ); xhairT.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_follow_recoil" ) ){ followRecoil.bChecked = ( fv != 0.0f ); followRecoil.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_sniper_dot" ) )   { sniperDot.bChecked = ( fv != 0.0f ); sniperDot.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_size" ) )         { size.SetCurrentValue( fv ); size.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_thick" ) )        { thick.SetCurrentValue( fv ); thick.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_gap" ) )          { gap.SetCurrentValue( fv ); gap.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_pad" ) )          { pad.SetCurrentValue( fv ); pad.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_outline_alpha" ) ){ outlineAlpha.SetCurrentValue( fv ); outlineAlpha.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_dot_size" ) )     { dotSize.SetCurrentValue( fv ); dotSize.SetCvarValue( fv ); }
			else if( !strcmp( key, "xhair_dot_alpha" ) )    { dotAlpha.SetCurrentValue( fv ); dotAlpha.SetCvarValue( fv ); }
		}
	}
	fclose( f );
	SyncPreview();
	PlayLocalSound( uiStatic.sounds[SND_LAUNCH] );
}

void CMenuCrosshair::ApplyPreset( int idx )
{
	useXhair.bChecked = true;
	useXhair.SetCvarValue( 1.0f );

	switch( idx )
	{
	case 0: // CS2 Dot
		styleSpin.SetCurrentValue( 0.0f );
		dot.bChecked = true;
		xhairT.bChecked = false;
		followRecoil.bChecked = false;
		sniperDot.bChecked = true;
		size.SetCurrentValue( 3.5f );
		thick.SetCurrentValue( 1.5f );
		gap.SetCurrentValue( -1.0f );
		pad.SetCurrentValue( 1.0f );
		outlineAlpha.SetCurrentValue( 220.0f );
		dotSize.SetCurrentValue( 2.0f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 0, 255, 170 );
		break;
	case 1: // Classic
		styleSpin.SetCurrentValue( 0.0f );
		dot.bChecked = false;
		xhairT.bChecked = false;
		followRecoil.bChecked = false;
		sniperDot.bChecked = false;
		size.SetCurrentValue( 6.0f );
		thick.SetCurrentValue( 1.0f );
		gap.SetCurrentValue( 1.0f );
		pad.SetCurrentValue( 1.0f );
		outlineAlpha.SetCurrentValue( 200.0f );
		dotSize.SetCurrentValue( 2.0f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 50, 250, 50 );
		break;
	case 2: // Dot Only
		styleSpin.SetCurrentValue( 3.0f );
		dot.bChecked = true;
		xhairT.bChecked = false;
		followRecoil.bChecked = false;
		sniperDot.bChecked = true;
		size.SetCurrentValue( 0.0f );
		thick.SetCurrentValue( 2.0f );
		gap.SetCurrentValue( 0.0f );
		pad.SetCurrentValue( 1.0f );
		outlineAlpha.SetCurrentValue( 235.0f );
		dotSize.SetCurrentValue( 3.0f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 255, 220, 40 );
		break;
	case 3: // T-Style
		styleSpin.SetCurrentValue( 0.0f );
		dot.bChecked = true;
		xhairT.bChecked = true;
		followRecoil.bChecked = false;
		sniperDot.bChecked = false;
		size.SetCurrentValue( 5.0f );
		thick.SetCurrentValue( 1.5f );
		gap.SetCurrentValue( -1.0f );
		pad.SetCurrentValue( 1.0f );
		outlineAlpha.SetCurrentValue( 210.0f );
		dotSize.SetCurrentValue( 2.0f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 255, 80, 80 );
		break;
	case 4: // Dynamic
		styleSpin.SetCurrentValue( 1.0f );
		dot.bChecked = true;
		xhairT.bChecked = false;
		followRecoil.bChecked = true;
		sniperDot.bChecked = false;
		size.SetCurrentValue( 4.5f );
		thick.SetCurrentValue( 1.5f );
		gap.SetCurrentValue( 0.0f );
		pad.SetCurrentValue( 1.0f );
		outlineAlpha.SetCurrentValue( 200.0f );
		dotSize.SetCurrentValue( 2.0f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 80, 255, 120 );
		break;
	case 5: // Cyan Pro
		styleSpin.SetCurrentValue( 0.0f );
		dot.bChecked = true;
		xhairT.bChecked = false;
		followRecoil.bChecked = false;
		sniperDot.bChecked = true;
		size.SetCurrentValue( 3.0f );
		thick.SetCurrentValue( 1.0f );
		gap.SetCurrentValue( -2.0f );
		pad.SetCurrentValue( 1.0f );
		outlineAlpha.SetCurrentValue( 230.0f );
		dotSize.SetCurrentValue( 2.0f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 0, 240, 255 );
		break;
	case 6: // Pro: s1mple
		styleSpin.SetCurrentValue( 0.0f );
		dot.bChecked = false;
		xhairT.bChecked = false;
		followRecoil.bChecked = false;
		sniperDot.bChecked = true;
		size.SetCurrentValue( 2.5f );
		thick.SetCurrentValue( 1.0f );
		gap.SetCurrentValue( -2.0f );
		pad.SetCurrentValue( 0.0f );
		outlineAlpha.SetCurrentValue( 0.0f );
		dotSize.SetCurrentValue( 1.5f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 0, 255, 255 );
		break;
	case 7: // Pro: ZywOo
		styleSpin.SetCurrentValue( 0.0f );
		dot.bChecked = false;
		xhairT.bChecked = false;
		followRecoil.bChecked = false;
		sniperDot.bChecked = false;
		size.SetCurrentValue( 2.0f );
		thick.SetCurrentValue( 1.0f );
		gap.SetCurrentValue( -2.5f );
		pad.SetCurrentValue( 0.0f );
		outlineAlpha.SetCurrentValue( 0.0f );
		dotSize.SetCurrentValue( 1.5f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 0, 255, 60 );
		break;
	case 8: // Pro: NiKo
		styleSpin.SetCurrentValue( 0.0f );
		dot.bChecked = false;
		xhairT.bChecked = false;
		followRecoil.bChecked = false;
		sniperDot.bChecked = false;
		size.SetCurrentValue( 1.5f );
		thick.SetCurrentValue( 1.0f );
		gap.SetCurrentValue( -3.5f );
		pad.SetCurrentValue( 0.0f );
		outlineAlpha.SetCurrentValue( 0.0f );
		dotSize.SetCurrentValue( 1.5f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 0, 255, 210 );
		break;
	case 9: // Pro: ScreaM
		styleSpin.SetCurrentValue( 3.0f );
		dot.bChecked = true;
		xhairT.bChecked = false;
		followRecoil.bChecked = false;
		sniperDot.bChecked = true;
		size.SetCurrentValue( 0.0f );
		thick.SetCurrentValue( 2.0f );
		gap.SetCurrentValue( 0.0f );
		pad.SetCurrentValue( 1.0f );
		outlineAlpha.SetCurrentValue( 235.0f );
		dotSize.SetCurrentValue( 2.5f );
		dotAlpha.SetCurrentValue( 255.0f );
		SetSwatch( 0, 255, 180 );
		break;
	}

	// Push live immediately
	styleSpin.SetCvarValue( styleSpin.GetCurrentValue() );
	dot.SetCvarValue( dot.bChecked ? 1.0f : 0.0f );
	xhairT.SetCvarValue( xhairT.bChecked ? 1.0f : 0.0f );
	followRecoil.SetCvarValue( followRecoil.bChecked ? 1.0f : 0.0f );
	sniperDot.SetCvarValue( sniperDot.bChecked ? 1.0f : 0.0f );
	size.SetCvarValue( size.GetCurrentValue() );
	thick.SetCvarValue( thick.GetCurrentValue() );
	gap.SetCvarValue( gap.GetCurrentValue() );
	pad.SetCvarValue( pad.GetCurrentValue() );
	outlineAlpha.SetCvarValue( outlineAlpha.GetCurrentValue() );
	dotSize.SetCvarValue( dotSize.GetCurrentValue() );
	dotAlpha.SetCvarValue( dotAlpha.GetCurrentValue() );
	useXhair.WriteCvar();
	styleSpin.WriteCvar();
	dot.WriteCvar();
	xhairT.WriteCvar();
	followRecoil.WriteCvar();
	sniperDot.WriteCvar();
	size.WriteCvar();
	thick.WriteCvar();
	gap.WriteCvar();
	pad.WriteCvar();
	outlineAlpha.WriteCvar();
	dotSize.WriteCvar();
	dotAlpha.WriteCvar();
}

void CMenuCrosshair::LoadValues()
{
	useXhair.UpdateEditable();
	styleSpin.UpdateEditable();
	dot.UpdateEditable();
	xhairT.UpdateEditable();
	followRecoil.UpdateEditable();
	sniperDot.UpdateEditable();
	size.UpdateEditable();
	thick.UpdateEditable();
	gap.UpdateEditable();
	pad.UpdateEditable();
	outlineAlpha.UpdateEditable();
	dotSize.UpdateEditable();
	dotAlpha.UpdateEditable();

	int cr = 0, cg = 255, cb = 170, ca = 255;
	sscanf( EngFuncs::GetCvarString( "xhair_color" ), "%d %d %d %d", &cr, &cg, &cb, &ca );
	colR.SetCurrentValue( (float)bound( 0, cr, 255 ) );
	colG.SetCurrentValue( (float)bound( 0, cg, 255 ) );
	colB.SetCurrentValue( (float)bound( 0, cb, 255 ) );
	colA.SetCurrentValue( (float)bound( 0, ca, 255 ) );
}

void CMenuCrosshair::SaveAndPopMenu()
{
	useXhair.WriteCvar();
	styleSpin.WriteCvar();
	dot.WriteCvar();
	xhairT.WriteCvar();
	followRecoil.WriteCvar();
	sniperDot.WriteCvar();
	size.WriteCvar();
	thick.WriteCvar();
	gap.WriteCvar();
	pad.WriteCvar();
	outlineAlpha.WriteCvar();
	dotSize.WriteCvar();
	dotAlpha.WriteCvar();
	ApplyColorToCvar();

	CMenuFramework::SaveAndPopMenu();
}

void CMenuCrosshair::_Init()
{
	banner.szName = "CROSSHAIR STUDIO";
	banner.SetRect( 56, 36, 700, 64 );
	AddItem( banner );

	// Preset strip
	static const char *presetNames[6] = { "CS2 Dot", "Classic", "Dot Only", "T-Style", "Dynamic", "Cyan Pro" };
	for( int i = 0; i < 6; i++ )
	{
		presetBtns[i].SetNameAndStatus( presetNames[i], "Apply this crosshair preset immediately." );
		presetBtns[i].SetRect( 56 + i * 150, 114, 140, 34 );
		SET_EVENT_MULTI( presetBtns[i].onReleased, {
			CMenuCrosshair *self = (CMenuCrosshair*)pExtra;
			for( int k = 0; k < 6; k++ )
			{
				if( pSelf == &self->presetBtns[k] )
				{
					self->ApplyPreset( k );
					break;
				}
			}
		});
		presetBtns[i].onReleased.pExtra = this;
		AddItem( presetBtns[i] );
	}

	// Column 1: Toggles & Style
	int c1 = 56;
	int y = 172;

	useXhair.SetNameAndStatus( "Enhanced Crosshair", "Enable the custom vector crosshair renderer." );
	useXhair.LinkCvar( "xhair_enable" );
	useXhair.SetRect( c1, y, 24, 24 ); y += 60;

	static CStringArrayModel styleModel( g_szXhairStyles, 4 );
	styleSpin.SetNameAndStatus( "Crosshair Style", "Choose static, dynamic, or dot-only crosshair behavior." );
	styleSpin.Setup( &styleModel );
	styleSpin.LinkCvar( "xhair_style", CMenuEditable::CVAR_VALUE );
	styleSpin.SetRect( c1, y, 264, 32 ); y += 52;

	dot.SetNameAndStatus( "Center Dot", "Draw a crisp center dot inside the crosshair." );
	dot.LinkCvar( "xhair_dot" );
	dot.SetRect( c1, y, 24, 24 ); y += 36;

	xhairT.SetNameAndStatus( "T-Style", "Remove the top crosshair arm." );
	xhairT.LinkCvar( "xhair_t" );
	xhairT.SetRect( c1, y, 24, 24 ); y += 36;

	followRecoil.SetNameAndStatus( "Follow Recoil (CS2)", "Offset crosshair with live weapon recoil." );
	followRecoil.LinkCvar( "xhair_follow_recoil" );
	followRecoil.SetRect( c1, y, 24, 24 ); y += 36;

	sniperDot.SetNameAndStatus( "Sniper Unscoped Dot", "Show center dot on AWP/Scout when unscoped." );
	sniperDot.LinkCvar( "xhair_sniper_dot" );
	sniperDot.SetRect( c1, y, 24, 24 ); y += 50;

	// Quick color swatches in column 1
	static const char *swatchNames[6] = { "Green", "Cyan", "Yellow", "Red", "White", "Pink" };
	for( int i = 0; i < 6; i++ )
	{
		swatchBtns[i].SetNameAndStatus( swatchNames[i], "Set crosshair color swatch." );
		swatchBtns[i].SetRect( c1 + ( i % 3 ) * 90, y + ( i / 3 ) * 38, 84, 30 );
		swatchBtns[i].onReleased.pExtra = this;
		SET_EVENT_MULTI( swatchBtns[i].onReleased, {
			CMenuCrosshair *self = (CMenuCrosshair*)pExtra;
			if( pSelf == &self->swatchBtns[0] ) self->SetSwatch( 0, 255, 130 );
			else if( pSelf == &self->swatchBtns[1] ) self->SetSwatch( 0, 240, 255 );
			else if( pSelf == &self->swatchBtns[2] ) self->SetSwatch( 255, 225, 40 );
			else if( pSelf == &self->swatchBtns[3] ) self->SetSwatch( 255, 65, 65 );
			else if( pSelf == &self->swatchBtns[4] ) self->SetSwatch( 245, 248, 252 );
			else if( pSelf == &self->swatchBtns[5] ) self->SetSwatch( 255, 65, 200 );
		});
		AddItem( swatchBtns[i] );
	}

	// Pro Player Crosshair Presets (2x2 grid below swatches in column 1)
	int pyPro = y + 86;
	static const char *proNames[4] = { "Pro: s1mple", "Pro: ZywOo", "Pro: NiKo", "Pro: ScreaM" };
	for( int i = 0; i < 4; i++ )
	{
		proPresetBtns[i].SetNameAndStatus( proNames[i], "Apply this esports pro player crosshair preset." );
		proPresetBtns[i].SetRect( c1 + ( i % 2 ) * 136, pyPro + ( i / 2 ) * 40, 128, 34 );
		proPresetBtns[i].onReleased.pExtra = this;
		SET_EVENT_MULTI( proPresetBtns[i].onReleased, {
			CMenuCrosshair *self = (CMenuCrosshair*)pExtra;
			for( int k = 0; k < 4; k++ )
			{
				if( pSelf == &self->proPresetBtns[k] )
				{
					self->ApplyPreset( 6 + k );
					break;
				}
			}
		});
		AddItem( proPresetBtns[i] );
	}

	// Column 2: Geometry & Color Sliders
	int c2 = 360;
	int sy = 186;
	const int sStep = 45;
	const int sw = 260;

	size.szName = "Length";
	size.Setup( 0.0f, 20.0f, 0.5f );
	size.LinkCvar( "xhair_size" );
	size.SetRect( c2, sy, sw, 20 ); sy += sStep;

	thick.szName = "Thickness";
	thick.Setup( 1.0f, 8.0f, 0.5f );
	thick.LinkCvar( "xhair_thick" );
	thick.SetRect( c2, sy, sw, 20 ); sy += sStep;

	gap.szName = "Gap";
	gap.Setup( -6.0f, 15.0f, 0.5f );
	gap.LinkCvar( "xhair_gap" );
	gap.SetRect( c2, sy, sw, 20 ); sy += sStep;

	pad.szName = "Outline Thickness";
	pad.Setup( 0.0f, 4.0f, 1.0f );
	pad.LinkCvar( "xhair_pad" );
	pad.SetRect( c2, sy, sw, 20 ); sy += sStep;

	outlineAlpha.szName = "Outline Opacity";
	outlineAlpha.Setup( 0.0f, 255.0f, 5.0f );
	outlineAlpha.LinkCvar( "xhair_outline_alpha" );
	outlineAlpha.SetRect( c2, sy, sw, 20 ); sy += sStep;

	dotSize.szName = "Dot Size";
	dotSize.Setup( 1.0f, 8.0f, 0.5f );
	dotSize.LinkCvar( "xhair_dot_size" );
	dotSize.SetRect( c2, sy, sw, 20 ); sy += sStep;

	dotAlpha.szName = "Dot Opacity";
	dotAlpha.Setup( 0.0f, 255.0f, 5.0f );
	dotAlpha.LinkCvar( "xhair_dot_alpha" );
	dotAlpha.SetRect( c2, sy, sw, 20 ); sy += sStep;

	colR.szName = "Red";
	colR.Setup( 0.0f, 255.0f, 1.0f );
	colR.SetRect( c2, sy, sw, 20 ); sy += sStep;

	colG.szName = "Green";
	colG.Setup( 0.0f, 255.0f, 1.0f );
	colG.SetRect( c2, sy, sw, 20 ); sy += sStep;

	colB.szName = "Blue";
	colB.Setup( 0.0f, 255.0f, 1.0f );
	colB.SetRect( c2, sy, sw, 20 ); sy += sStep;

	colA.szName = "Opacity (Alpha)";
	colA.Setup( 0.0f, 255.0f, 1.0f );
	colA.SetRect( c2, sy, sw, 20 );

	colR.onChanged = VoidCb( &CMenuCrosshair::ApplyColorToCvar );
	colG.onChanged = VoidCb( &CMenuCrosshair::ApplyColorToCvar );
	colB.onChanged = VoidCb( &CMenuCrosshair::ApplyColorToCvar );
	colA.onChanged = VoidCb( &CMenuCrosshair::ApplyColorToCvar );

	// Column 3: Live Preview + Actions
	int c3 = 668;
	preview.SetRect( c3, 174, 300, 300 );

	bgToggleBtn.SetNameAndStatus( "Switch Preview BG", "Toggle between Dark, Dust2, and Sky preview backdrops." );
	bgToggleBtn.SetRect( c3, 486, 300, 34 );
	bgToggleBtn.onReleased = VoidCb( &CMenuCrosshair::CycleBackground );

	// Custom User Save / Load Crosshair Slots (persistent cstrike/xhair_slot1-2.cfg)
	saveSlotBtns[0].SetNameAndStatus( "Save Slot 1", "Save your current crosshair to Custom Slot 1." );
	saveSlotBtns[0].SetRect( c3, 530, 146, 34 );
	saveSlotBtns[0].onReleased.pExtra = this;
	SET_EVENT_MULTI( saveSlotBtns[0].onReleased, { ((CMenuCrosshair*)pExtra)->SaveCustomSlot( 1 ); } );

	loadSlotBtns[0].SetNameAndStatus( "Load Slot 1", "Load your saved crosshair from Custom Slot 1." );
	loadSlotBtns[0].SetRect( c3 + 154, 530, 146, 34 );
	loadSlotBtns[0].onReleased.pExtra = this;
	SET_EVENT_MULTI( loadSlotBtns[0].onReleased, { ((CMenuCrosshair*)pExtra)->LoadCustomSlot( 1 ); } );

	saveSlotBtns[1].SetNameAndStatus( "Save Slot 2", "Save your current crosshair to Custom Slot 2." );
	saveSlotBtns[1].SetRect( c3, 572, 146, 34 );
	saveSlotBtns[1].onReleased.pExtra = this;
	SET_EVENT_MULTI( saveSlotBtns[1].onReleased, { ((CMenuCrosshair*)pExtra)->SaveCustomSlot( 2 ); } );

	loadSlotBtns[1].SetNameAndStatus( "Load Slot 2", "Load your saved crosshair from Custom Slot 2." );
	loadSlotBtns[1].SetRect( c3 + 154, 572, 146, 34 );
	loadSlotBtns[1].onReleased.pExtra = this;
	SET_EVENT_MULTI( loadSlotBtns[1].onReleased, { ((CMenuCrosshair*)pExtra)->LoadCustomSlot( 2 ); } );

	doneBtn.SetNameAndStatus( "Save & Close", "Save all crosshair settings and return." );
	doneBtn.SetRect( c3, 622, 300, 40 );
	doneBtn.onReleased = VoidCb( &CMenuCrosshair::SaveAndPopMenu );

	cancelBtn.SetNameAndStatus( "Cancel", "Close without saving pending changes." );
	cancelBtn.SetRect( c3, 670, 300, 36 );
	cancelBtn.onReleased = VoidCb( &CMenuCrosshair::Hide );

	AddItem( useXhair );
	AddItem( styleSpin );
	AddItem( dot );
	AddItem( xhairT );
	AddItem( followRecoil );
	AddItem( sniperDot );

	AddItem( size );
	AddItem( thick );
	AddItem( gap );
	AddItem( pad );
	AddItem( outlineAlpha );
	AddItem( dotSize );
	AddItem( dotAlpha );
	AddItem( colR );
	AddItem( colG );
	AddItem( colB );
	AddItem( colA );

	AddItem( preview );
	AddItem( bgToggleBtn );
	AddItem( saveSlotBtns[0] );
	AddItem( loadSlotBtns[0] );
	AddItem( saveSlotBtns[1] );
	AddItem( loadSlotBtns[1] );
	AddItem( doneBtn );
	AddItem( cancelBtn );
}

void CMenuCrosshair::_VidInit()
{
	LoadValues();
}

ADD_MENU( menu_crosshair, CMenuCrosshair, UI_Crosshair_Menu );
