/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
//
// death notice
//
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"

#include <string.h>
#include <stdio.h>
#include "draw_util.h"
#include "strl.h"
#include "triangleapi.h"
#include "tactical_hud.h"

float color[3];

struct DeathNoticeItem {
	char szKiller[MAX_PLAYER_NAME_LENGTH*2];
	char szVictim[MAX_PLAYER_NAME_LENGTH*2];
	int iId;	// the index number of the associated sprite
	bool bSuicide;
	bool bTeamKill;
	bool bNonPlayerKill;
	bool bLocalKiller;
	bool bLocalVictim;
	float flSpawnTime;
	float flDisplayTime;
	float *KillerColor;
	float *VictimColor;
	int iHeadShotId;
};

#define MAX_DEATHNOTICES	5
static int DEATHNOTICE_DISPLAY_TIME = 6;

#define DEATHNOTICE_TOP		32

DeathNoticeItem rgDeathNoticeList[ MAX_DEATHNOTICES + 1 ];

cvar_t *cl_killsound;
cvar_t *cl_killsound_path;
static cvar_t *cl_modern_killfeed = NULL;

static void KF_DrawRect( float x, float y, float w, float h, int r, int g, int b, int a )
{
	if ( !g_iXash || a <= 0 || w <= 0.0f || h <= 0.0f )
		return;
	float s = ( gHUD.m_flScale > 0.0f ) ? gHUD.m_flScale : 1.0f;
	float sx = x * s, sy = y * s, sw = w * s, sh = h * s;
	gEngfuncs.pTriAPI->RenderMode( kRenderTransTexture );
	gEngfuncs.pTriAPI->Brightness( 1.0f );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	gRenderAPI.GL_SelectTexture( 0 );
	gRenderAPI.GL_Bind( 0, gHUD.m_WhiteTex );
	gEngfuncs.pTriAPI->Color4ub(
		(unsigned char)bound( 0, r, 255 ),
		(unsigned char)bound( 0, g, 255 ),
		(unsigned char)bound( 0, b, 255 ),
		(unsigned char)bound( 0, a, 255 ) );
	DrawUtils::Draw2DQuad( sx, sy, sx + sw, sy + sh );
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
}

static void KF_DrawBorder( float x, float y, float w, float h, int r, int g, int b, int a )
{
	KF_DrawRect( x, y, w, 1.0f, r, g, b, a );
	KF_DrawRect( x, y + h - 1.0f, w, 1.0f, r, g, b, a );
	KF_DrawRect( x, y, 1.0f, h, r, g, b, a );
	KF_DrawRect( x + w - 1.0f, y, 1.0f, h, r, g, b, a );
}

int CHudDeathNotice :: Init( void )
{
	gHUD.AddHudElem( this );

	HOOK_MESSAGE( gHUD.m_DeathNotice, DeathMsg );

	hud_deathnotice_time = CVAR_CREATE( "hud_deathnotice_time", "6", FCVAR_ARCHIVE );
	cl_killsound = CVAR_CREATE( "cl_killsound", "0", FCVAR_ARCHIVE );
	cl_killsound_path = CVAR_CREATE( "cl_killsound_path", "buttons/bell1.wav", FCVAR_ARCHIVE );
	cl_modern_killfeed = CVAR_CREATE( "cl_modern_killfeed", "1", FCVAR_ARCHIVE );
	m_iFlags = 0;

	return 1;
}


void CHudDeathNotice :: InitHUDData( void )
{
	memset( rgDeathNoticeList, 0, sizeof(rgDeathNoticeList) );
}


int CHudDeathNotice :: VidInit( void )
{
	m_HUD_d_skull = gHUD.GetSpriteIndex( "d_skull" );
	m_HUD_d_headshot = gHUD.GetSpriteIndex("d_headshot");

	return 1;
}

int CHudDeathNotice :: Draw( float flTime )
{
	int x, y, r, g, b, i;

	const bool modernKF = ( cl_modern_killfeed && cl_modern_killfeed->value != 0.0f && g_iXash );

	for( i = 0; i < MAX_DEATHNOTICES; i++ )
	{
		if ( rgDeathNoticeList[i].iId == 0 )
			break;  // we've gone through them all

		if ( rgDeathNoticeList[i].flDisplayTime < flTime )
		{ // display time has expired
			// remove the current item from the list
			memmove( &rgDeathNoticeList[i], &rgDeathNoticeList[i+1], sizeof(DeathNoticeItem) * (MAX_DEATHNOTICES - i) );
			i--;  // continue on the next item;  stop the counter getting incremented
			continue;
		}

		rgDeathNoticeList[i].flDisplayTime = min( rgDeathNoticeList[i].flDisplayTime, flTime + DEATHNOTICE_DISPLAY_TIME );

		if ( modernKF )
		{
			const DeathNoticeItem &item = rgDeathNoticeList[i];
			float remain = item.flDisplayTime - flTime;
			float fade = bound( 0.0f, remain / 0.75f, 1.0f );
			float age = flTime - item.flSpawnTime;
			float slideX = ( age >= 0.0f && age < 0.14f ) ? ( 1.0f - age / 0.14f ) * ( 1.0f - age / 0.14f ) * 22.0f : 0.0f;

			int id = ( item.iId == -1 ) ? m_HUD_d_skull : item.iId;
			int sprW = gHUD.GetSpriteRect( id ).Width();
			int sprH = gHUD.GetSpriteRect( id ).Height();
			int hsW = item.iHeadShotId ? gHUD.GetSpriteRect( m_HUD_d_headshot ).Width() : 0;
			int hsH = item.iHeadShotId ? gHUD.GetSpriteRect( m_HUD_d_headshot ).Height() : 0;
			int killerW = ( !item.bSuicide ) ? DrawUtils::ConsoleStringLen( item.szKiller ) : 0;
			int victimW = ( !item.bNonPlayerKill ) ? DrawUtils::ConsoleStringLen( item.szVictim ) : 0;

			const int padL = 9, padR = 9, gap = 6;
			int contentW = sprW;
			if ( !item.bSuicide )       contentW += killerW + gap;
			if ( item.iHeadShotId )     contentW += hsW + 4;
			if ( !item.bNonPlayerKill ) contentW += victimW + gap;

			int cardW = padL + contentW + padR;
			int cardH = 22;
			int rowStep = 25;
			int baseY = g_iUser1 ? ( ScreenHeight / 5 ) : 14;
			int cardX = ScreenWidth - 14 - cardW + (int)slideX;
			int cardY = baseY + i * rowStep;

			// Sleek CS2 obsidian glass card
			if ( item.bLocalKiller )
			{
				int ar = item.iHeadShotId ? 255 : 245;
				int ag = item.iHeadShotId ? 68  : 166;
				int ab = item.iHeadShotId ? 82  : 35;
				KF_DrawRect( (float)cardX, (float)cardY, (float)cardW, (float)cardH, 12, 16, 24, (int)( 225 * fade ) );
				KF_DrawBorder( (float)cardX, (float)cardY, (float)cardW, (float)cardH, ar, ag, ab, (int)( 235 * fade ) );
				KF_DrawRect( (float)cardX, (float)cardY, 2.5f, (float)cardH, ar, ag, ab, (int)( 255 * fade ) );
			}
			else if ( item.bLocalVictim )
			{
				KF_DrawRect( (float)cardX, (float)cardY, (float)cardW, (float)cardH, 36, 14, 18, (int)( 212 * fade ) );
				KF_DrawBorder( (float)cardX, (float)cardY, (float)cardW, (float)cardH, 215, 68, 78, (int)( 190 * fade ) );
				KF_DrawRect( (float)cardX, (float)cardY, 2.0f, (float)cardH, 255, 72, 82, (int)( 240 * fade ) );
			}
			else
			{
				KF_DrawRect( (float)cardX, (float)cardY, (float)cardW, (float)cardH, 10, 14, 21, (int)( 195 * fade ) );
				KF_DrawBorder( (float)cardX, (float)cardY, (float)cardW, (float)cardH, 48, 60, 78, (int)( 175 * fade ) );
			}

			int curX = cardX + padL;
			int textY = cardY + 4;

			if ( !item.bSuicide )
			{
				float kr = 0.90f, kg = 0.93f, kb = 0.97f;
				if ( item.KillerColor )
				{
					kr = min( 1.0f, item.KillerColor[0] * 1.15f + 0.08f );
					kg = min( 1.0f, item.KillerColor[1] * 1.15f + 0.08f );
					kb = min( 1.0f, item.KillerColor[2] * 1.15f + 0.08f );
				}
				DrawUtils::SetConsoleTextColor( kr * fade, kg * fade, kb * fade );
				curX = DrawUtils::DrawConsoleString( curX, textY, item.szKiller ) + gap;
			}

			int wr = item.bTeamKill ? 70  : (int)( 232 * fade );
			int wg = item.bTeamKill ? 240 : (int)( 238 * fade );
			int wb = item.bTeamKill ? 100 : (int)( 246 * fade );
			SPR_Set( gHUD.GetSprite( id ), wr, wg, wb );
			SPR_DrawAdditive( 0, curX, cardY + ( cardH - sprH ) / 2, &gHUD.GetSpriteRect( id ) );
			curX += sprW;

			if ( item.iHeadShotId )
			{
				curX += 4;
				KF_DrawRect( (float)( curX - 2 ), (float)( cardY + 3 ), (float)( hsW + 4 ), (float)( cardH - 6 ), 255, 60, 72, (int)( 45 * fade ) );
				SPR_Set( gHUD.GetSprite( m_HUD_d_headshot ), (int)( 255 * fade ), (int)( 72 * fade ), (int)( 82 * fade ) );
				SPR_DrawAdditive( 0, curX, cardY + ( cardH - hsH ) / 2, &gHUD.GetSpriteRect( m_HUD_d_headshot ) );
				curX += hsW;
			}

			if ( !item.bNonPlayerKill )
			{
				curX += gap;
				float vr = 0.85f, vg = 0.88f, vb = 0.94f;
				if ( item.VictimColor )
				{
					vr = min( 1.0f, item.VictimColor[0] * 1.15f + 0.08f );
					vg = min( 1.0f, item.VictimColor[1] * 1.15f + 0.08f );
					vb = min( 1.0f, item.VictimColor[2] * 1.15f + 0.08f );
				}
				DrawUtils::SetConsoleTextColor( vr * fade, vg * fade, vb * fade );
				DrawUtils::DrawConsoleString( curX, textY, item.szVictim );
			}
			continue;
		}

		// Legacy CS 1.6 killfeed (cl_modern_killfeed 0)
		{
			// Draw the death notice
			if( !g_iUser1 )
			{
				y = YRES(DEATHNOTICE_TOP) + 2 + (20 * i);  //!!!
			}
			else
			{
				y = ScreenHeight / 5 + 2 + (20 * i);
			}

			int id = (rgDeathNoticeList[i].iId == -1) ? m_HUD_d_skull : rgDeathNoticeList[i].iId;
			x = ScreenWidth - DrawUtils::ConsoleStringLen(rgDeathNoticeList[i].szVictim) - (gHUD.GetSpriteRect(id).Width());
			if( rgDeathNoticeList[i].iHeadShotId )
				x -= gHUD.GetSpriteRect(m_HUD_d_headshot).Width();

			if ( !rgDeathNoticeList[i].bSuicide )
			{
				x -= (5 + DrawUtils::ConsoleStringLen( rgDeathNoticeList[i].szKiller ) );
			}

			// Highlight local player's kills with a warm charcoal card & hud_color accent border
			if ( rgDeathNoticeList[i].bLocalKiller && g_iXash )
			{
				float s = ( gHUD.m_flScale > 0.0f ) ? gHUD.m_flScale : 1.0f;
				int padX = 5;
				float boxX = (float)( x - padX ) * s;
				float boxY = (float)( y - 1 ) * s;
				float boxW = (float)( ( ScreenWidth - x ) + padX * 2 ) * s;
				float boxH = 18.0f * s;
				int ar, ag, ab;
				DrawUtils::UnpackRGB( ar, ag, ab, gHUD.m_iDefaultHUDColor );

				gEngfuncs.pTriAPI->RenderMode( kRenderTransTexture );
				gEngfuncs.pTriAPI->Brightness( 1.0f );
				gEngfuncs.pTriAPI->CullFace( TRI_NONE );
				gRenderAPI.GL_SelectTexture( 0 );
				gRenderAPI.GL_Bind( 0, gHUD.m_WhiteTex );
				gEngfuncs.pTriAPI->Color4ub( 14, 14, 15, 190 );
				DrawUtils::Draw2DQuad( boxX, boxY, boxX + boxW, boxY + boxH );
				gEngfuncs.pTriAPI->Color4ub( (unsigned char)ar, (unsigned char)ag, (unsigned char)ab, 235 );
				DrawUtils::Draw2DQuad( boxX, boxY, boxX + boxW, boxY + 1.0f );
				DrawUtils::Draw2DQuad( boxX, boxY + boxH - 1.0f, boxX + boxW, boxY + boxH );
				DrawUtils::Draw2DQuad( boxX, boxY, boxX + 2.0f, boxY + boxH );
				DrawUtils::Draw2DQuad( boxX + boxW - 1.0f, boxY, boxX + boxW, boxY + boxH );
				gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
			}

			if ( !rgDeathNoticeList[i].bSuicide )
			{
				// Draw killers name
				if ( rgDeathNoticeList[i].KillerColor )
					DrawUtils::SetConsoleTextColor( rgDeathNoticeList[i].KillerColor[0], rgDeathNoticeList[i].KillerColor[1], rgDeathNoticeList[i].KillerColor[2] );
				x = 5 + DrawUtils::DrawConsoleString( x, y, rgDeathNoticeList[i].szKiller );
			}

			r = 255;  g = 80;	b = 0;
			if ( rgDeathNoticeList[i].bTeamKill )
			{
				r = 10;	g = 240; b = 10;  // display it in sickly green
			}

			// Draw death weapon
			SPR_Set( gHUD.GetSprite(id), r, g, b );
			SPR_DrawAdditive( 0, x, y, &gHUD.GetSpriteRect(id) );

			x += (gHUD.GetSpriteRect(id).Width());

			if( rgDeathNoticeList[i].iHeadShotId)
			{
				SPR_Set( gHUD.GetSprite(m_HUD_d_headshot), r, g, b );
				SPR_DrawAdditive( 0, x, y, &gHUD.GetSpriteRect(m_HUD_d_headshot));
				x += (gHUD.GetSpriteRect(m_HUD_d_headshot).Width());
			}

			// Draw victims name (if it was a player that was killed)
			if (!rgDeathNoticeList[i].bNonPlayerKill)
			{
				if ( rgDeathNoticeList[i].VictimColor )
					DrawUtils::SetConsoleTextColor( rgDeathNoticeList[i].VictimColor[0], rgDeathNoticeList[i].VictimColor[1], rgDeathNoticeList[i].VictimColor[2] );
				x = DrawUtils::DrawConsoleString( x, y, rgDeathNoticeList[i].szVictim );
			}
		}
	}

	if( i == 0 )
		m_iFlags &= ~HUD_DRAW; // disable hud item

	return 1;
}

// This message handler may be better off elsewhere
int CHudDeathNotice :: MsgFunc_DeathMsg( const char *pszName, int iSize, void *pbuf )
{
	m_iFlags |= HUD_DRAW;

	BufferReader reader( pszName, pbuf, iSize );

	int killer = reader.ReadByte();
	int victim = reader.ReadByte();
	int headshot = reader.ReadByte();

	char killedwith[32];
	strlcpy( killedwith, "d_", sizeof( killedwith ) );
	strlcat( killedwith, reader.ReadString(), sizeof( killedwith ) );

	//if (gViewPort)
	//	gViewPort->DeathMsg( killer, victim );
	gHUD.m_Scoreboard.DeathMsg( killer, victim );

	gHUD.m_Spectator.DeathMessage(victim);
	int i;
	for ( i = 0; i < MAX_DEATHNOTICES; i++ )
	{
		if ( rgDeathNoticeList[i].iId == 0 )
			break;
	}
	if ( i == MAX_DEATHNOTICES )
	{ // move the rest of the list forward to make room for this item
		memmove( rgDeathNoticeList, rgDeathNoticeList+1, sizeof(DeathNoticeItem) * MAX_DEATHNOTICES );
		i = MAX_DEATHNOTICES - 1;
	}

	//if (gViewPort)
		//gViewPort->GetAllPlayersInfo();
	gHUD.m_Scoreboard.GetAllPlayersInfo();

	// Get the Killer's name
	const char *killer_name = NULL;
	bool killer_this_player = false;
	if ( killer >= 1 && killer <= MAX_PLAYERS )
	{
		killer_name = g_PlayerInfoList[killer].name;
		killer_this_player = g_PlayerInfoList[killer].thisplayer;
	}

	if ( !killer_name )
	{
		killer_name = "";
		rgDeathNoticeList[i].szKiller[0] = 0;
	}
	else
	{
		rgDeathNoticeList[i].KillerColor = GetClientColor( killer );
		strlcpy( rgDeathNoticeList[i].szKiller, killer_name, sizeof( rgDeathNoticeList[i].szKiller ) );
	}

	// Get the Victim's name
	const char *victim_name = NULL;

	if ( victim >= 1 && victim <= MAX_PLAYERS )
		victim_name = g_PlayerInfoList[ victim ].name;

	if ( !victim_name )
	{
		victim_name = "";
		rgDeathNoticeList[i].szVictim[0] = 0;
	}
	else
	{
		rgDeathNoticeList[i].VictimColor = GetClientColor( victim );
		strlcpy( rgDeathNoticeList[i].szVictim, victim_name, sizeof( rgDeathNoticeList[i].szVictim ) );
	}

	// Is it a non-player object kill?
	// If victim is 255, the killer killed a specific, non-player object (like a sentrygun)
	if( victim == 255 )
	{
		rgDeathNoticeList[i].bNonPlayerKill = true;

		// Store the object's name in the Victim slot (skip the d_ bit)
		strlcpy( rgDeathNoticeList[i].szVictim, killedwith+2, sizeof( rgDeathNoticeList[i].szVictim ) );
	}
	else
	{
		if ( killer == victim || killer == 0 )
			rgDeathNoticeList[i].bSuicide = true;

		if ( !strncmp( killedwith, "d_teammate", sizeof(killedwith)  ) )
			rgDeathNoticeList[i].bTeamKill = true;
	}

	rgDeathNoticeList[i].iHeadShotId = headshot;

	// Find the sprite in the list
	int spr = gHUD.GetSpriteIndex( killedwith );

	rgDeathNoticeList[i].iId = spr;

	rgDeathNoticeList[i].flDisplayTime = gHUD.m_flTime + hud_deathnotice_time->value;
	rgDeathNoticeList[i].flSpawnTime = gHUD.m_flTime;

	bool isLocalKill = killer_this_player && !rgDeathNoticeList[i].bNonPlayerKill && !rgDeathNoticeList[i].bSuicide && !rgDeathNoticeList[i].bTeamKill;
	bool isLocalVictim = ( victim >= 1 && victim <= MAX_PLAYERS && g_PlayerInfoList[victim].thisplayer != 0 );
	rgDeathNoticeList[i].bLocalKiller = isLocalKill;
	rgDeathNoticeList[i].bLocalVictim = isLocalVictim;
	if ( isLocalKill )
	{
		TacticalHUD_OnLocalKill( headshot != 0 );
	}
	if ( isLocalVictim )
	{
		TacticalHUD_OnLocalDeathEx( rgDeathNoticeList[i].szKiller, killedwith + 2, headshot != 0 );
	}

	// Play kill sound
	if ((killer_this_player || g_iUser2 == killer) &&
		!rgDeathNoticeList[i].bNonPlayerKill &&
		!rgDeathNoticeList[i].bSuicide &&
		cl_killsound->value > 0.0f)
	{
		PlaySound(cl_killsound_path->string, cl_killsound->value);
	}

	if (rgDeathNoticeList[i].bNonPlayerKill)
	{
		ConsolePrint( rgDeathNoticeList[i].szKiller );
		ConsolePrint( " killed a " );
		ConsolePrint( rgDeathNoticeList[i].szVictim );
		ConsolePrint( "\n" );
	}
	else
	{
		// record the death notice in the console
		if ( rgDeathNoticeList[i].bSuicide )
		{
			ConsolePrint( rgDeathNoticeList[i].szVictim );

			if ( !strncmp( killedwith, "d_world", sizeof(killedwith)  ) )
			{
				ConsolePrint( " died" );
			}
			else
			{
				ConsolePrint( " killed self" );
			}
		}
		else if ( rgDeathNoticeList[i].bTeamKill )
		{
			ConsolePrint( rgDeathNoticeList[i].szKiller );
			ConsolePrint( " killed his teammate " );
			ConsolePrint( rgDeathNoticeList[i].szVictim );
		}
		else
		{
			if( headshot )
				ConsolePrint( "*** ");
			ConsolePrint( rgDeathNoticeList[i].szKiller );
			ConsolePrint( " killed " );
			ConsolePrint( rgDeathNoticeList[i].szVictim );
		}

		if ( *killedwith && (*killedwith > 13 ) && strncmp( killedwith, "d_world", sizeof(killedwith) ) && !rgDeathNoticeList[i].bTeamKill )
		{
			if ( headshot )
				ConsolePrint(" with a headshot from ");
			else
				ConsolePrint(" with ");

			ConsolePrint( killedwith+2 ); // skip over the "d_" part
		}

		if( headshot ) ConsolePrint( " ***");
		ConsolePrint( "\n" );
	}

	return 1;
}

