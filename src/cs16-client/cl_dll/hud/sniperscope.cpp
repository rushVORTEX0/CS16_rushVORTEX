/*
Modern Sniper Scope Overlay (with optional classic fallback & glowing red center dot)
*/

#include "hud.h"
#include "triangleapi.h"
#include "r_efx.h"
#include "cl_util.h"
#include "draw_util.h"

static cvar_t *cl_modern_scope = NULL;
static cvar_t *cl_scope_dot = NULL;

int CHudSniperScope::Init()
{
	if( g_iXash )
		gHUD.AddHudElem( this );

	cl_modern_scope = CVAR_CREATE( "cl_modern_scope", "1", FCVAR_ARCHIVE );
	cl_scope_dot    = CVAR_CREATE( "cl_scope_dot", "1", FCVAR_ARCHIVE );

	m_iFlags = HUD_DRAW;
	m_iScopeArc[0] = m_iScopeArc[1] = m_iScopeArc[2] = m_iScopeArc[3] = 0;
	return 1;
}

int CHudSniperScope::VidInit()
{
	if( g_iXash == 0 )
	{
		ConsolePrint( "^3No Xash Found Warning^7: CHudSniperScope is disabled!\n" );
		m_iFlags = 0;
		return 0;
	}

	m_iScopeArc[0] = gRenderAPI.GL_LoadTexture( "sprites/scope_arc_nw.tga", NULL, 0, TF_NEAREST | TF_NOMIPMAP | TF_CLAMP );
	m_iScopeArc[1] = gRenderAPI.GL_LoadTexture( "sprites/scope_arc_ne.tga", NULL, 0, TF_NEAREST | TF_NOMIPMAP | TF_CLAMP );
	m_iScopeArc[2] = gRenderAPI.GL_LoadTexture( "sprites/scope_arc.tga",    NULL, 0, TF_NEAREST | TF_NOMIPMAP | TF_CLAMP );
	m_iScopeArc[3] = gRenderAPI.GL_LoadTexture( "sprites/scope_arc_sw.tga", NULL, 0, TF_NEAREST | TF_NOMIPMAP | TF_CLAMP );

	if( !m_iScopeArc[0] || !m_iScopeArc[1] || !m_iScopeArc[2] || !m_iScopeArc[3] )
	{
		gRenderAPI.Host_Error( "^3Error^7: Cannot load Sniper Scope arcs. Check sprites/scope_arc*.tga files\n" );
	}

	left = ( TrueWidth - TrueHeight ) / 2.0f;
	right = left + TrueHeight;
	centerx = TrueWidth / 2.0f;
	centery = TrueHeight / 2.0f;
	return 1;
}

inline void DrawTexture( int tex, float x1, float y1, float x2, float y2 )
{
	gRenderAPI.GL_Bind( 0, tex );
	DrawUtils::Draw2DQuad( x1, y1, x2, y2 );
}

int CHudSniperScope::Draw( float flTime )
{
	if( gHUD.m_iFOV > 40 )
		return 1;

	gEngfuncs.pTriAPI->RenderMode( kRenderTransColor );
	gEngfuncs.pTriAPI->Brightness( 1.0f );
	gEngfuncs.pTriAPI->Color4ub( 0, 0, 0, 255 );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );

	gRenderAPI.GL_SelectTexture( 0 );

	DrawTexture( m_iScopeArc[0], left, 0, centerx, centery );
	DrawTexture( m_iScopeArc[1], centerx, 0, right, centery );
	DrawTexture( m_iScopeArc[2], centerx, centery, right, (float)TrueHeight );
	DrawTexture( m_iScopeArc[3], left, centery, centerx, (float)TrueHeight );

	gRenderAPI.GL_Bind( 0, gHUD.m_WhiteTex );
	DrawUtils::Draw2DQuad( 0, 0, left + 2.0f, (float)TrueHeight );
	DrawUtils::Draw2DQuad( right, 0, (float)TrueWidth, (float)TrueHeight );

	if( cl_modern_scope && cl_modern_scope->value != 0.0f )
	{
		gEngfuncs.pTriAPI->RenderMode( kRenderTransAlpha );
		gEngfuncs.pTriAPI->Color4ub( 8, 12, 18, 235 );

		// Crisp 1px centered crosslines
		DrawUtils::Draw2DQuad( left, centery, right, centery + 1.0f );
		DrawUtils::Draw2DQuad( centerx, 0.0f, centerx + 1.0f, (float)TrueHeight );

		// Subtle rangefinder / mil-dot ticks
		float scale = (float)TrueHeight / 720.0f;
		const float offsets[4] = { 28.0f, 56.0f, 84.0f, 112.0f };
		for( int i = 0; i < 4; i++ )
		{
			float d = offsets[i] * scale;
			float tickH = ( ( i & 1 ) ? 4.0f : 6.5f ) * scale;
			// Horizontal ticks
			DrawUtils::Draw2DQuad( centerx - d, centery - tickH, centerx - d + 1.0f, centery + tickH + 1.0f );
			DrawUtils::Draw2DQuad( centerx + d, centery - tickH, centerx + d + 1.0f, centery + tickH + 1.0f );
			// Vertical ticks
			DrawUtils::Draw2DQuad( centerx - tickH, centery - d, centerx + tickH + 1.0f, centery - d + 1.0f );
			DrawUtils::Draw2DQuad( centerx - tickH, centery + d, centerx + tickH + 1.0f, centery + d + 1.0f );
		}
	}
	else
	{
		DrawUtils::Draw2DQuad( left, centery + 1.0f, right, centery + 2.0f );
		DrawUtils::Draw2DQuad( centerx - 1.0f, 0.0f, centerx, (float)TrueHeight );
	}

	if( cl_scope_dot && cl_scope_dot->value != 0.0f )
	{
		gEngfuncs.pTriAPI->RenderMode( kRenderTransAlpha );
		// Subtle dark rim around dot
		gEngfuncs.pTriAPI->Color4ub( 0, 0, 0, 210 );
		DrawUtils::Draw2DQuad( centerx - 2.0f, centery - 2.0f, centerx + 3.0f, centery + 3.0f );
		// Crisp glowing red center dot
		gEngfuncs.pTriAPI->Color4ub( 255, 36, 56, 255 );
		DrawUtils::Draw2DQuad( centerx - 1.0f, centery - 1.0f, centerx + 2.0f, centery + 2.0f );
	}

	return 0;
}

void CHudSniperScope::Shutdown()
{
	for( int i = 0; i < 4; i++ )
		gRenderAPI.GL_FreeTexture( m_iScopeArc[i] );
}
