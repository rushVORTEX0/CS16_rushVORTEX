/***
*
*	Copyright (c) 1999, Valve LLC. All rights reserved.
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
// Scoreboard.cpp
//
// implementation of CHudScoreboard class
//
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "triangleapi.h"
#include "com_weapons.h"
#include "cdll_dll.h"
#include "draw_util.h"
#include "vgui_parser.h"
#include "eventscripts.h"

hud_player_info_t   g_PlayerInfoList[MAX_PLAYERS+1]; // player info from the engine
extra_player_info_t	g_PlayerExtraInfo[MAX_PLAYERS+1]; // additional player info sent directly to the client dll
team_info_t         g_TeamInfo[MAX_TEAMS+1];
hostage_info_t      g_HostageInfo[MAX_HOSTAGES+1];
int g_iUser1;
int g_iUser2;
int g_iUser3;
int g_iTeamNumber;


// X positions

int xstart, xend;
int ystart, yend;

static void GetSafeAreaInsets( float insets[4] )
{
	insets[0] = insets[1] = insets[2] = insets[3] = 0.0f;

	if( !g_iMobileAPIVersion || !gMobileAPI.pfnGetNativeObject )
		return;

	cvar_t *touch_safearea = gEngfuncs.pfnGetCvarPointer( "touch_safearea" );
	if( touch_safearea && !touch_safearea->value )
		return;

	// older engines don't know this object and return NULL
	const float *native = (const float *)gMobileAPI.pfnGetNativeObject( "WindowInsets" );
	if( !native )
		return;

	for( int i = 0; i < 4; i++ )
	{
		// sanity check, a safe area can't take more than half of the screen
		if( native[i] > 0.0f )
			insets[i] = native[i] < 0.5f ? native[i] : 0.5f;
	}

	if( insets[0] + insets[2] >= 1.0f || insets[1] + insets[3] >= 1.0f )
		insets[0] = insets[1] = insets[2] = insets[3] = 0.0f;
}

// Safe area in pixels: x, y, width, height
static void GetSafeAreaRect( float rect[4] )
{
	float insets[4];

	GetSafeAreaInsets( insets );

	rect[0] = ScreenWidth * insets[0];
	rect[1] = ScreenHeight * insets[1];
	rect[2] = ScreenWidth * ( 1.0f - insets[0] - insets[2] );
	rect[3] = ScreenHeight * ( 1.0f - insets[1] - insets[3] );
}

enum
{
	COL_NAME = 0,
	COL_ATTRIB,
	COL_HP,
	COL_MONEY,
	COL_KILLS,
	COL_DEATHS,
	COL_PING,
	TOTAL_COLUMNS
};

static struct Column
{
	int start, end;
	const char *name;

	Column() :
	    start( 0 ), end( 0 ), name( nullptr ) { }

	Column( int s, const char *n = nullptr, bool reverse = true )
	{
		name = n;
		end = 0;
		start = 0;

		if ( reverse )
		{
			start = s;
			if ( n )
				end = start - DrawUtils::HudStringLen( n );
		}
		else
		{
			start = s;
			if ( n )
				end = start + DrawUtils::HudStringLen( n );
		}
	}
} g_Columns[TOTAL_COLUMNS];

//#include "vgui_TeamFortressViewport.h"

static cvar_t *cl_modern_scoreboard = NULL;

static void SB_DrawRect( float x, float y, float w, float h, int r, int g, int b, int a )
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

static void SB_DrawBorder( float x, float y, float w, float h, int r, int g, int b, int a )
{
	SB_DrawRect( x, y, w, 1.0f, r, g, b, a );
	SB_DrawRect( x, y + h - 1.0f, w, 1.0f, r, g, b, a );
	SB_DrawRect( x, y, 1.0f, h, r, g, b, a );
	SB_DrawRect( x + w - 1.0f, y, 1.0f, h, r, g, b, a );
}

static void SB_DrawTextLeft( int x, int y, int maxX, const char *text, int r, int g, int b )
{
	if ( !text || !text[0] )
		return;
	DrawUtils::DrawHudString( x, y, maxX, text, r, g, b );
}

static void SB_DrawTextRight( int rightX, int y, int minX, const char *text, int r, int g, int b )
{
	if ( !text || !text[0] )
		return;
	DrawUtils::DrawHudStringReverse( rightX, y, minX, text, r, g, b );
}

struct SBPlayerRow
{
	int id;
	int frags;
	int deaths;
	int ping;
	int teamNumber;
	bool isLocal;
	bool isBot;
	bool dead;
	bool hasC4;
	bool hasKit;
	bool isVip;
	int hp;
	int money;
	char name[64];
};

static int SB_CompareRows( const void *pa, const void *pb )
{
	const SBPlayerRow *a = (const SBPlayerRow *)pa;
	const SBPlayerRow *b = (const SBPlayerRow *)pb;
	if ( a->frags != b->frags ) return b->frags - a->frags;
	if ( a->deaths != b->deaths ) return a->deaths - b->deaths;
	return a->id - b->id;
}

static void SB_SortRows( SBPlayerRow *rows, int count )
{
	for ( int i = 0; i < count - 1; i++ )
	{
		for ( int j = i + 1; j < count; j++ )
		{
			if ( SB_CompareRows( &rows[j], &rows[i] ) < 0 )
			{
				SBPlayerRow tmp = rows[i];
				rows[i] = rows[j];
				rows[j] = tmp;
			}
		}
	}
}

static int DrawModernScoreboard( CHudScoreboard *sb )
{
	sb->GetAllPlayersInfo();

	SBPlayerRow tRows[MAX_PLAYERS];
	SBPlayerRow ctRows[MAX_PLAYERS];
	SBPlayerRow spRows[MAX_PLAYERS];
	int nT = 0, nCT = 0, nSP = 0;
	int sumPingT = 0, sumPingCT = 0, sumPingSP = 0;
	int sumFragsT = 0, sumFragsCT = 0;

	for ( int i = 1; i < MAX_PLAYERS; i++ )
	{
		if ( !g_PlayerInfoList[i].name || !g_PlayerInfoList[i].name[0] )
			continue;

		SBPlayerRow row;
		memset( &row, 0, sizeof( row ) );
		row.id = i;
		row.frags = g_PlayerExtraInfo[i].frags;
		row.deaths = g_PlayerExtraInfo[i].deaths;
		row.ping = g_PlayerInfoList[i].ping;
		row.teamNumber = g_PlayerExtraInfo[i].teamnumber;
		row.isLocal = ( g_PlayerInfoList[i].thisplayer != 0 );
		const char *botVal = gEngfuncs.PlayerInfo_ValueForKey( i, "*bot" );
		row.isBot = ( row.ping <= 5 && botVal && atoi( botVal ) > 0 );
		row.dead = ( g_PlayerExtraInfo[i].dead != 0 );
		row.hasC4 = ( g_PlayerExtraInfo[i].has_c4 != 0 );
		row.hasKit = ( g_PlayerExtraInfo[i].has_defuse_kit != 0 );
		row.isVip = ( g_PlayerExtraInfo[i].vip != 0 );
		row.hp = g_PlayerExtraInfo[i].sb_health;
		row.money = g_PlayerExtraInfo[i].sb_account;
		strncpy( row.name, g_PlayerInfoList[i].name, sizeof( row.name ) - 1 );
		row.name[sizeof( row.name ) - 1] = '\0';

		if ( row.teamNumber == TEAM_TERRORIST || !stricmp( g_PlayerExtraInfo[i].teamname, "TERRORIST" ) )
		{
			tRows[nT++] = row;
			sumPingT += row.ping;
			sumFragsT += row.frags;
		}
		else if ( row.teamNumber == TEAM_CT || !stricmp( g_PlayerExtraInfo[i].teamname, "CT" ) )
		{
			ctRows[nCT++] = row;
			sumPingCT += row.ping;
			sumFragsCT += row.frags;
		}
		else
		{
			spRows[nSP++] = row;
			sumPingSP += row.ping;
		}
	}

	SB_SortRows( tRows, nT );
	SB_SortRows( ctRows, nCT );
	SB_SortRows( spRows, nSP );

	int tScore = sumFragsT, ctScore = sumFragsCT;
	for ( int i = 1; i <= MAX_TEAMS; i++ )
	{
		if ( !g_TeamInfo[i].name[0] )
			continue;
		if ( !stricmp( g_TeamInfo[i].name, "TERRORIST" ) && g_TeamInfo[i].scores_overriden )
			tScore = g_TeamInfo[i].frags;
		else if ( !stricmp( g_TeamInfo[i].name, "CT" ) && g_TeamInfo[i].scores_overriden )
			ctScore = g_TeamInfo[i].frags;
	}

	const int totalPlayers = nT + nCT + nSP;
	const int headerH = 44;
	const int colBarH = 22;
	const int teamBarH = 22;
	const int rowH = 20;
	const int teamGap = 8;
	const int footerH = 22;
	const int bodyPad = 8;

	int bodyH = bodyPad * 2;
	int numSections = 0;
	if ( nT > 0 )  { bodyH += teamBarH + nT * rowH; numSections++; }
	if ( nCT > 0 ) { bodyH += teamBarH + nCT * rowH; numSections++; }
	if ( nSP > 0 ) { bodyH += teamBarH + nSP * rowH; numSections++; }
	if ( numSections > 1 )
		bodyH += ( numSections - 1 ) * teamGap;
	if ( bodyH < 76 )
		bodyH = 76;

	int sbW = (int)( ScreenWidth * 0.56f );
	if ( sbW < 480 ) sbW = 480;
	if ( sbW > 660 ) sbW = 660;
	if ( sbW > ScreenWidth - 40 ) sbW = ScreenWidth - 40;

	int maxH = ScreenHeight - 110;
	int sbH = headerH + colBarH + bodyH + footerH;
	if ( sbH > maxH ) sbH = maxH;

	xstart = ( ScreenWidth - sbW ) / 2;
	xend = xstart + sbW;
	ystart = ( ScreenHeight - sbH ) / 2;
	if ( ystart < 54 ) ystart = 54;
	yend = ystart + sbH;

	// Outer glass container
	SB_DrawRect( (float)xstart, (float)ystart, (float)sbW, (float)sbH, 10, 14, 21, 224 );
	SB_DrawBorder( (float)xstart, (float)ystart, (float)sbW, (float)sbH, 52, 66, 86, 215 );
	SB_DrawRect( (float)xstart, (float)ystart, (float)sbW, 2.0f, 245, 166, 35, 255 );

	// Top match header
	SB_DrawRect( (float)( xstart + 1 ), (float)( ystart + 2 ), (float)( sbW - 2 ), (float)( headerH - 2 ), 16, 22, 32, 232 );
	SB_DrawRect( (float)( xstart + 1 ), (float)( ystart + headerH - 1 ), (float)( sbW - 2 ), 1.0f, 48, 60, 78, 185 );

	char srvName[48];
	if ( gHUD.m_szServerName[0] )
		strncpy( srvName, gHUD.m_szServerName, sizeof( srvName ) - 1 );
	else
		strncpy( srvName, gHUD.m_Teamplay ? "COUNTER-STRIKE" : "PLAYERS", sizeof( srvName ) - 1 );
	srvName[sizeof( srvName ) - 1] = '\0';

	int midX = xstart + sbW / 2;
	SB_DrawTextLeft( xstart + 14, ystart + 8, midX - 78, srvName, 235, 240, 248 );
	SB_DrawTextLeft( xstart + 14, ystart + 24, midX - 78, "rushVORTEX", 245, 178, 55 );

	// Center compact score pill: [ T ]  vs  [ CT ]
	if ( gHUD.m_Teamplay )
	{
		float pillW = 42.0f, pillH = 26.0f;
		float py = (float)( ystart + 10 );
		SB_DrawRect( (float)( midX - 58 ), py, pillW, pillH, 245, 166, 35, 42 );
		SB_DrawBorder( (float)( midX - 58 ), py, pillW, pillH, 245, 166, 35, 140 );
		SB_DrawRect( (float)( midX + 16 ), py, pillW, pillH, 74, 158, 255, 42 );
		SB_DrawBorder( (float)( midX + 16 ), py, pillW, pillH, 74, 158, 255, 140 );

		char bufT[16], bufCT[16];
		_snprintf( bufT, sizeof( bufT ) - 1, "%d", tScore );
		bufT[sizeof( bufT ) - 1] = '\0';
		_snprintf( bufCT, sizeof( bufCT ) - 1, "%d", ctScore );
		bufCT[sizeof( bufCT ) - 1] = '\0';

		int twT = DrawUtils::HudStringLen( bufT );
		int twCT = DrawUtils::HudStringLen( bufCT );
		int twVs = DrawUtils::HudStringLen( "vs" );
		SB_DrawTextLeft( midX - 37 - twT / 2, ystart + 16, midX - 16, bufT, 250, 190, 72 );
		SB_DrawTextLeft( midX - twVs / 2, ystart + 16, midX + 16, "vs", 140, 155, 178 );
		SB_DrawTextLeft( midX + 37 - twCT / 2, ystart + 16, midX + 58, bufCT, 110, 185, 255 );
	}

	char countBuf[32];
	_snprintf( countBuf, sizeof( countBuf ) - 1, "%d %s", totalPlayers, totalPlayers == 1 ? "PLAYER" : "PLAYERS" );
	countBuf[sizeof( countBuf ) - 1] = '\0';
	SB_DrawTextRight( xend - 14, ystart + 16, midX + 64, countBuf, 150, 166, 188 );

	// Column layout (right-aligned numeric columns)
	const int colPing   = xend - 14;
	const int colDeaths = xend - 66;
	const int colKills  = xend - 108;
	const int colMoney  = xend - 156;
	const int colHP     = xend - 224;
	const int colStatus = xend - 270;
	const int colName   = xstart + 16;
	const int colNameMax = xend - 325;

	// Column header bar
	int cy = ystart + headerH;
	SB_DrawRect( (float)( xstart + 1 ), (float)cy, (float)( sbW - 2 ), (float)colBarH, 13, 18, 27, 235 );
	SB_DrawRect( (float)( xstart + 1 ), (float)( cy + colBarH - 1 ), (float)( sbW - 2 ), 1.0f, 48, 60, 78, 180 );

	SB_DrawTextLeft( colName, cy + 5, colNameMax, "PLAYER", 138, 154, 176 );
	SB_DrawTextRight( colHP, cy + 5, colHP - 40, "HP", 138, 154, 176 );
	SB_DrawTextRight( colMoney, cy + 5, colMoney - 60, "MONEY", 138, 154, 176 );
	SB_DrawTextRight( colKills, cy + 5, colKills - 36, "K", 138, 154, 176 );
	SB_DrawTextRight( colDeaths, cy + 5, colDeaths - 36, "D", 138, 154, 176 );
	SB_DrawTextRight( colPing, cy + 5, colPing - 44, "PING", 138, 154, 176 );

	int y = cy + colBarH + bodyPad;
	const int maxY = yend - footerH - 4;

	auto drawSection = [&]( const char *title, const SBPlayerRow *rows, int count, int sumPing, int score, bool isTeam, int tr, int tg, int tb )
	{
		if ( count <= 0 || y + teamBarH > maxY )
			return;

		// Team header bar
		SB_DrawRect( (float)( xstart + 6 ), (float)y, (float)( sbW - 12 ), (float)teamBarH, tr, tg, tb, isTeam ? 34 : 26 );
		SB_DrawRect( (float)( xstart + 6 ), (float)y, 3.0f, (float)teamBarH, tr, tg, tb, 240 );

		char hdr[64];
		_snprintf( hdr, sizeof( hdr ) - 1, "%s  (%d)", title, count );
		hdr[sizeof( hdr ) - 1] = '\0';
		SB_DrawTextLeft( colName, y + 5, colNameMax, hdr,
			bound( 0, tr + 25, 255 ), bound( 0, tg + 25, 255 ), bound( 0, tb + 25, 255 ) );

		if ( isTeam )
		{
			char sBuf[16];
			_snprintf( sBuf, sizeof( sBuf ) - 1, "%d", score );
			sBuf[sizeof( sBuf ) - 1] = '\0';
			SB_DrawTextRight( colKills, y + 5, colKills - 36, sBuf, tr, tg, tb );
		}

		if ( count > 0 )
		{
			char pBuf[16];
			_snprintf( pBuf, sizeof( pBuf ) - 1, "%d", sumPing / count );
			pBuf[sizeof( pBuf ) - 1] = '\0';
			SB_DrawTextRight( colPing, y + 5, colPing - 44, pBuf, tr, tg, tb );
		}

		y += teamBarH;

		for ( int i = 0; i < count; i++ )
		{
			if ( y + rowH > maxY )
				break;

			const SBPlayerRow &r = rows[i];
			if ( r.isLocal )
			{
				SB_DrawRect( (float)( xstart + 6 ), (float)y, (float)( sbW - 12 ), (float)rowH, 245, 166, 35, 36 );
				SB_DrawRect( (float)( xstart + 6 ), (float)y, 2.0f, (float)rowH, 245, 166, 35, 255 );
			}
			else if ( i & 1 )
			{
				SB_DrawRect( (float)( xstart + 6 ), (float)y, (float)( sbW - 12 ), (float)rowH, 255, 255, 255, 8 );
			}

			SB_DrawRect( (float)( xstart + 6 ), (float)( y + rowH - 1 ), (float)( sbW - 12 ), 1.0f, 48, 60, 78, 55 );

			int nr = r.dead ? 132 : ( r.isLocal ? 255 : 236 );
			int ng = r.dead ? 142 : ( r.isLocal ? 220 : 241 );
			int nb = r.dead ? 158 : ( r.isLocal ? 120 : 248 );

			SB_DrawTextLeft( colName, y + 4, colNameMax, r.name, nr, ng, nb );

			if ( isTeam && gEngfuncs.pfnGetCvarFloat( "cl_showplayerversion" ) == 0.0f )
			{
				if ( r.dead )
					SB_DrawTextRight( colStatus, y + 4, colStatus - 48, "DEAD", 255, 100, 110 );
				else if ( r.hasC4 )
					SB_DrawTextRight( colStatus, y + 4, colStatus - 48, "C4", 245, 178, 55 );
				else if ( r.isVip )
					SB_DrawTextRight( colStatus, y + 4, colStatus - 48, "VIP", 255, 215, 90 );
				else if ( r.hasKit )
					SB_DrawTextRight( colStatus, y + 4, colStatus - 48, "KIT", 82, 200, 255 );
			}

			if ( isTeam && r.hp >= 0 && !r.dead && gHUD.m_pShowHealth->value )
			{
				int hr = ( r.hp <= 25 ) ? 255 : ( r.hp <= 50 ? 245 : 110 );
				int hg = ( r.hp <= 25 ) ? 82  : ( r.hp <= 50 ? 186 : 230 );
				int hb = ( r.hp <= 25 ) ? 92  : ( r.hp <= 50 ? 55  : 145 );
				char buf[16];
				_snprintf( buf, sizeof( buf ) - 1, "%d", r.hp );
				buf[sizeof( buf ) - 1] = '\0';
				SB_DrawTextRight( colHP, y + 4, colHP - 40, buf, hr, hg, hb );
			}

			if ( r.money >= 0 && gHUD.m_pShowMoney->value )
			{
				char buf[20];
				_snprintf( buf, sizeof( buf ) - 1, "$%d", r.money );
				buf[sizeof( buf ) - 1] = '\0';
				SB_DrawTextRight( colMoney, y + 4, colMoney - 60, buf, r.dead ? 115 : 105, r.dead ? 150 : 225, r.dead ? 125 : 140 );
			}

			if ( isTeam )
			{
				char kb[16], db[16];
				_snprintf( kb, sizeof( kb ) - 1, "%d", r.frags );
				kb[sizeof( kb ) - 1] = '\0';
				_snprintf( db, sizeof( db ) - 1, "%d", r.deaths );
				db[sizeof( db ) - 1] = '\0';
				SB_DrawTextRight( colKills, y + 4, colKills - 36, kb, r.dead ? 140 : 242, r.dead ? 148 : 246, r.dead ? 162 : 252 );
				SB_DrawTextRight( colDeaths, y + 4, colDeaths - 36, db, r.dead ? 125 : 175, r.dead ? 134 : 186, r.dead ? 148 : 202 );
			}

			if ( r.isBot )
			{
				SB_DrawTextRight( colPing, y + 4, colPing - 44, "BOT", 125, 160, 205 );
			}
			else
			{
				int pr = ( r.ping < 45 ) ? 110 : ( r.ping < 95 ? 245 : 255 );
				int pg = ( r.ping < 45 ) ? 230 : ( r.ping < 95 ? 186 : 82 );
				int pb = ( r.ping < 45 ) ? 145 : ( r.ping < 95 ? 55  : 92 );
				char pb2[16];
				_snprintf( pb2, sizeof( pb2 ) - 1, "%d", r.ping );
				pb2[sizeof( pb2 ) - 1] = '\0';
				SB_DrawTextRight( colPing, y + 4, colPing - 44, pb2, pr, pg, pb );
			}

			y += rowH;
		}

		y += teamGap;
	};

	if ( tScore >= ctScore )
	{
		drawSection( "TERRORISTS", tRows, nT, sumPingT, tScore, true, 245, 166, 35 );
		drawSection( "COUNTER-TERRORISTS", ctRows, nCT, sumPingCT, ctScore, true, 74, 158, 255 );
	}
	else
	{
		drawSection( "COUNTER-TERRORISTS", ctRows, nCT, sumPingCT, ctScore, true, 74, 158, 255 );
		drawSection( "TERRORISTS", tRows, nT, sumPingT, tScore, true, 245, 166, 35 );
	}
	drawSection( "SPECTATORS", spRows, nSP, sumPingSP, 0, false, 130, 145, 165 );

	// Footer strip
	int fy = yend - footerH;
	SB_DrawRect( (float)( xstart + 1 ), (float)fy, (float)( sbW - 2 ), (float)( footerH - 1 ), 14, 19, 28, 236 );
	SB_DrawRect( (float)( xstart + 1 ), (float)fy, (float)( sbW - 2 ), 1.0f, 48, 60, 78, 155 );
	SB_DrawTextLeft( xstart + 14, fy + 5, midX, "CS 1.6  |  rushVORTEX PRO EDITION", 125, 140, 162 );
	SB_DrawTextRight( xend - 14, fy + 5, midX, "TAB SCOREBOARD", 125, 140, 162 );

	return 1;
}

int CHudScoreboard :: Init( void )
{
	gHUD.AddHudElem( this );

	// Hook messages & commands here
	HOOK_COMMAND( gHUD.m_Scoreboard, "+showscores", ShowScores );
	HOOK_COMMAND( gHUD.m_Scoreboard, "-showscores", HideScores );
	HOOK_COMMAND( gHUD.m_Scoreboard, "showscoreboard2", ShowScoreboard2 );
	HOOK_COMMAND( gHUD.m_Scoreboard, "hidescoreboard2", HideScoreboard2 );

	HOOK_MESSAGE( gHUD.m_Scoreboard, ScoreInfo );
	HOOK_MESSAGE( gHUD.m_Scoreboard, TeamScore );
	HOOK_MESSAGE( gHUD.m_Scoreboard, TeamInfo );

	InitHUDData();

	cl_showpacketloss = CVAR_CREATE( "cl_showpacketloss", "0", FCVAR_ARCHIVE );
	cl_showplayerversion = CVAR_CREATE( "cl_showplayerversion", "0", 0 );
	cl_show_scoreboard_on_death = CVAR_CREATE( "cl_show_scoreboard_on_death", "0", FCVAR_ARCHIVE );
	cl_modern_scoreboard = CVAR_CREATE( "cl_modern_scoreboard", "1", FCVAR_ARCHIVE );

	return 1;
}


int CHudScoreboard :: VidInit( void )
{
	xstart = ScreenWidth * 0.125f;
	xend = ScreenWidth - xstart;
	ystart = 100;
	yend = ScreenHeight - ystart;
	m_bForceDraw = false;
	memset( m_flForceRect, 0, sizeof( m_flForceRect ));

	// Load sprites here
	return 1;
}

void CHudScoreboard :: InitHUDData( void )
{
	memset( g_PlayerExtraInfo, 0, sizeof g_PlayerExtraInfo );
	m_iLastKilledBy = 0;
	m_fLastKillTime = 0;
	m_iPlayerNum = 0;
	m_iNumTeams = 0;
	memset( g_TeamInfo, 0, sizeof g_TeamInfo );

	for ( int i = 1; i <= MAX_PLAYERS; i++ )
	{
		// a1ba: get the cl.playernum from the engine
		// it shouldn't ever change during normal gameplay
		if( !m_iPlayerNum && EV_IsLocal( i ))
			m_iPlayerNum = i;

		g_PlayerExtraInfo[i].sb_health = -1;
		g_PlayerExtraInfo[i].sb_account = -1;
	}

	// always active, ShouldDrawScoreboard() decides: it used to wait for the first ScoreInfo of the server, and on
	// servers that never send it (their own score systems) Tab did nothing
	m_iFlags |= HUD_DRAW;

	m_iFlags |= HUD_INTERMISSION; // is always drawn during an intermission
}

bool CHudScoreboard :: ShouldDrawScoreboard() const
{
	if( m_bForceDraw )
		return true;

	if( m_bShowscoresHeld || gHUD.m_iIntermission )
		return true;

	if( cl_show_scoreboard_on_death && cl_show_scoreboard_on_death->value && gHUD.m_Health.m_iHealth <= 0 )
		return true;

	return false;
}

// Y positions
#define ROW_GAP  15

int CHudScoreboard :: Draw( float flTime )
{
	if( !ShouldDrawScoreboard( ))
		return 1;

	float safe[4];
	GetSafeAreaRect( safe );

	if( m_bForceDraw )
	{
		xstart = safe[0] + safe[2] * m_flForceRect[0] + 0.5f;
		xend   = safe[0] + safe[2] * m_flForceRect[1] + 0.5f;
		ystart = safe[1] + safe[3] * m_flForceRect[2] + 0.5f;
		yend   = safe[1] + safe[3] * m_flForceRect[3] + 0.5f;
	}
	else
	{
		xstart     = 0.125f * ScreenWidth;
		xend       = ScreenWidth - xstart;
		ystart     = 90;
		yend       = ScreenHeight - ystart;
		m_colors.r = 0;
		m_colors.g = 0;
		m_colors.b = 0;
		m_colors.a = 153;
		m_bDrawStroke = true;

		// don't let the default layout go under a display cutout
		if( xstart < safe[0] ) xstart = safe[0];
		if( xend > safe[0] + safe[2] ) xend = safe[0] + safe[2];
		if( ystart < safe[1] ) ystart = safe[1];
		if( yend > safe[1] + safe[3] ) yend = safe[1] + safe[3];
	}

	if ( !m_bForceDraw && cl_modern_scoreboard && cl_modern_scoreboard->value != 0.0f && g_iXash )
		return DrawModernScoreboard( this );

	return DrawScoreboard(flTime);
}

int CHudScoreboard :: DrawScoreboard( float fTime )
{
	GetAllPlayersInfo();
	char ServerName[90];

//	Packetloss removed on Kelly 'shipping nazi' Bailey's orders
//	if ( cl_showpacketloss && cl_showpacketloss->value && ( ScreenWidth >= 400 ) )
//	{
//		can_show_packetloss = 1;
//	}

	// just sort the list on the fly
	// list is sorted first by frags, then by deaths
	float list_slot = 0;

	// calculate columns sizes
	g_Columns[COL_PING] = Column( xend - 15, Localize( "#PlayerPing" ) );
	g_Columns[COL_PING].end = min( g_Columns[COL_PING].end, g_Columns[COL_PING].start - DrawUtils::HudStringLen( "9999" ) );

	g_Columns[COL_DEATHS] = Column( g_Columns[COL_PING].end - 10, Localize( "#PlayerDeath" ) );
	g_Columns[COL_DEATHS].end = min( g_Columns[COL_DEATHS].end, g_Columns[COL_DEATHS].start - DrawUtils::HudStringLen( "9999" ) );

	g_Columns[COL_KILLS] = Column( g_Columns[COL_DEATHS].end - 10, Localize( "#PlayerScore" ) );
	g_Columns[COL_KILLS].end = min( g_Columns[COL_KILLS].end, g_Columns[COL_KILLS].start - DrawUtils::HudStringLen( "9999" ) );

	g_Columns[COL_MONEY] = Column( g_Columns[COL_KILLS].end - 10, Localize( "#Cstrike_ACCOUNT" ) );
	g_Columns[COL_MONEY].end = min( g_Columns[COL_MONEY].end, g_Columns[COL_MONEY].start - DrawUtils::HudStringLen( "$999999" ) );

	g_Columns[COL_HP] = Column( g_Columns[COL_MONEY].end - 10, Localize( "#Cstrike_HEALTH" ) );
	g_Columns[COL_HP].end = min( g_Columns[COL_HP].end, g_Columns[COL_HP].start - DrawUtils::HudStringLen( "999999" ) );

	g_Columns[COL_ATTRIB] = Column( g_Columns[COL_HP].end - 10 );
	g_Columns[COL_ATTRIB].end = g_Columns[COL_ATTRIB].start - DrawUtils::HudStringLen( "#Cstrike_DEFUSE_KIT" );

	g_Columns[COL_NAME] = Column( xstart + 15, nullptr, false );
	g_Columns[COL_NAME].end = g_Columns[COL_ATTRIB].end - 10;

	// print the heading line

	const bool modernSB = ( cl_modern_scoreboard && cl_modern_scoreboard->value != 0.0f && g_iXash );
	if ( modernSB )
	{
		float w = (float)( xend - xstart );
		float h = (float)( yend - ystart );
		SB_DrawRect( (float)xstart, (float)ystart, w, h, 11, 14, 20, 228 );
		SB_DrawRect( (float)xstart, (float)ystart, w, 28.0f, 18, 24, 34, 240 );
		SB_DrawRect( (float)xstart, (float)ystart, w, 2.0f, 245, 166, 35, 255 );
		SB_DrawRect( (float)xstart, (float)ystart, w, 1.0f, 48, 60, 78, 200 );
		SB_DrawRect( (float)xstart, (float)yend - 1.0f, w, 1.0f, 48, 60, 78, 200 );
		SB_DrawRect( (float)xstart, (float)ystart, 1.0f, h, 48, 60, 78, 200 );
		SB_DrawRect( (float)xend - 1.0f, (float)ystart, 1.0f, h, 48, 60, 78, 200 );
	}
	else
	{
		DrawUtils::DrawRectangle(xstart, ystart, xend - xstart, yend - ystart,
			m_colors.r, m_colors.g, m_colors.b, m_colors.a, m_bDrawStroke);
	}

	int ypos = ystart + (list_slot * ROW_GAP) + 5;

	if( gHUD.m_szServerName[0] )
		// snprintf( ServerName, 80, "%s", (char*)(gHUD.m_Teamplay ? "TEAMS" : "PLAYERS"), gHUD.m_szServerName );
		strncpy( ServerName, gHUD.m_szServerName, 80 );
	else
		strncpy( ServerName, gHUD.m_Teamplay ? "TEAMS" : "PLAYERS", 80 );

	DrawUtils::DrawHudString( g_Columns[COL_NAME].start, ypos, g_Columns[COL_NAME].end, ServerName, 255, 140, 0 );
	DrawUtils::DrawHudStringReverse( g_Columns[COL_HP].start, ypos, g_Columns[COL_HP].end, g_Columns[COL_HP].name, 255, 140, 0 );
	DrawUtils::DrawHudStringReverse( g_Columns[COL_MONEY].start, ypos, g_Columns[COL_MONEY].end, g_Columns[COL_MONEY].name, 255, 140, 0 );
	DrawUtils::DrawHudStringReverse( g_Columns[COL_KILLS].start, ypos, g_Columns[COL_KILLS].end, g_Columns[COL_KILLS].name, 255, 140, 0 );
	DrawUtils::DrawHudStringReverse( g_Columns[COL_DEATHS].start, ypos, g_Columns[COL_DEATHS].end, g_Columns[COL_DEATHS].name, 255, 140, 0 );
	DrawUtils::DrawHudStringReverse( g_Columns[COL_PING].start, ypos, g_Columns[COL_PING].end, g_Columns[COL_PING].name, 255, 140, 0 );

	list_slot += 2;
	ypos = ystart + (list_slot * ROW_GAP);
	if ( modernSB )
		SB_DrawRect( (float)xstart, (float)ypos, (float)( xend - xstart ), 1.0f, 245, 166, 35, 210 );
	else
		FillRGBA( xstart, ypos, xend - xstart, 1, 255, 140, 0, 255);  // draw the separator line

	list_slot += 0.8;

	if ( gHUD.m_Teamplay )
	{
		DrawTeams( list_slot );
	}
	else
	{
		// it's not teamplay,  so just draw a simple player list
		DrawPlayers( list_slot );
	}
	return 1;
}

int CHudScoreboard :: DrawTeams( float list_slot )
{
	int j;
	int ypos = ystart + (list_slot * ROW_GAP) + 5;

	// clear out team scores
	for ( int i = 1; i <= m_iNumTeams; i++ )
	{
		if ( !g_TeamInfo[i].scores_overriden )
			g_TeamInfo[i].frags = g_TeamInfo[i].deaths = 0;
		g_TeamInfo[i].sumping = 0;
		g_TeamInfo[i].players = 0;
		g_TeamInfo[i].already_drawn = FALSE;
	}

	// recalc the team scores, then draw them
	for ( int i = 1; i < MAX_PLAYERS; i++ )
	{
		if ( !g_PlayerInfoList[i].name || !g_PlayerInfoList[i].name[0] )
			continue; // empty player slot, skip

		if ( g_PlayerExtraInfo[i].teamname[0] == 0 )
			continue; // skip over players who are not in a team

		// find what team this player is in
		for ( j = 1; j <= m_iNumTeams; j++ )
		{
			if ( !stricmp( g_PlayerExtraInfo[i].teamname, g_TeamInfo[j].name ) )
				break;
		}

		if ( j > m_iNumTeams )  // player is not in a team, skip to the next guy
			continue;

		if ( !g_TeamInfo[j].scores_overriden )
		{
			g_TeamInfo[j].frags += g_PlayerExtraInfo[i].frags;
			g_TeamInfo[j].deaths += g_PlayerExtraInfo[i].deaths;
		}

		g_TeamInfo[j].sumping += g_PlayerInfoList[i].ping;

		if ( g_PlayerInfoList[i].thisplayer )
			g_TeamInfo[j].ownteam = TRUE;
		else
			g_TeamInfo[j].ownteam = FALSE;

		g_TeamInfo[j].players++;
	}

	// Draw the teams
	int iSpectatorPos = -1;

	while( true )
	{
		int highest_frags = -99999; int lowest_deaths = 99999;
		int best_team = 0;

		for ( int i = 1; i <= m_iNumTeams; i++ )
		{
			// don't draw team without players
			if ( g_TeamInfo[i].players <= 0 )
				continue;

			if (!strnicmp(g_TeamInfo[i].name, "SPECTATOR", MAX_TEAM_NAME))
			{
				iSpectatorPos = i;
				continue;
			}

			if ( !g_TeamInfo[i].already_drawn && g_TeamInfo[i].frags >= highest_frags )
			{
				if ( g_TeamInfo[i].frags > highest_frags || g_TeamInfo[i].deaths < lowest_deaths )
				{
					best_team = i;
					lowest_deaths = g_TeamInfo[i].deaths;
					highest_frags = g_TeamInfo[i].frags;
				}
			}
		}

		// draw the best team on the scoreboard
		if ( !best_team )
		{
			// if spectators is found and still not drawn
			if( iSpectatorPos != -1 && g_TeamInfo[iSpectatorPos].already_drawn == FALSE )
				best_team = iSpectatorPos;
			else break;
		}
		// draw out the best team
		team_info_t *team_info = &g_TeamInfo[best_team];

		// don't draw team without players
		if ( team_info->players <= 0 )
			continue;

		ypos = ystart + (list_slot * ROW_GAP);

		// check we haven't drawn too far down
		if ( ypos > yend )  // don't draw to close to the lower border
			break;

		int r, g, b;
		char teamName[64];

		char numPlayers[16];
		sprintf( numPlayers, "%d", team_info->players );

		char fmtString[32];
		const char *fmtStringName = team_info->players == 1 ? "#Cstrike_ScoreBoard_Player" : "#Cstrike_ScoreBoard_Players";
		strncpy( fmtString, Localize( fmtStringName ), sizeof( fmtString ) );
		fmtString[sizeof( fmtString ) - 1] = 0;

		if ( !strcmp( fmtString, fmtStringName ) )
		{
			const char *fallback = team_info->players == 1 ? "%s1    -   %s2 player" : "%s1    -   %s2 players";
			strncpy( fmtString, fallback, sizeof( fmtString ) );
			fmtString[sizeof( fmtString ) - 1] = 0;
		}

		GetTeamColor( r, g, b, team_info->teamnumber );
		if ( cl_modern_scoreboard && cl_modern_scoreboard->value != 0.0f && g_iXash )
		{
			if ( team_info->teamnumber == TEAM_TERRORIST )
			{
				SB_DrawRect( (float)( xstart + 4 ), (float)( ypos - 2 ), (float)( xend - xstart - 8 ), (float)( ROW_GAP + 2 ), 245, 166, 35, 36 );
				SB_DrawRect( (float)( xstart + 4 ), (float)( ypos - 2 ), 3.0f, (float)( ROW_GAP + 2 ), 245, 166, 35, 235 );
			}
			else if ( team_info->teamnumber == TEAM_CT )
			{
				SB_DrawRect( (float)( xstart + 4 ), (float)( ypos - 2 ), (float)( xend - xstart - 8 ), (float)( ROW_GAP + 2 ), 74, 158, 255, 36 );
				SB_DrawRect( (float)( xstart + 4 ), (float)( ypos - 2 ), 3.0f, (float)( ROW_GAP + 2 ), 74, 158, 255, 235 );
			}
		}
		switch ( team_info->teamnumber )
		{
		case TEAM_TERRORIST:
		{
			const char *args[2] = { Localize( "#Cstrike_ScoreBoard_Ter" ), numPlayers };
			Localize_Format( teamName, sizeof( teamName ), fmtString, args, 2 );
			DrawUtils::DrawHudNumberString( g_Columns[COL_KILLS].start, ypos, g_Columns[COL_KILLS].end, team_info->frags, r, g, b );
			break;
		}
		case TEAM_CT:
		{
			const char *args[2] = { Localize( "#Cstrike_ScoreBoard_CT" ), numPlayers };
			Localize_Format( teamName, sizeof( teamName ), fmtString, args, 2 );
			DrawUtils::DrawHudNumberString( g_Columns[COL_KILLS].start, ypos, g_Columns[COL_KILLS].end, team_info->frags, r, g, b );
			break;
		}
		case TEAM_SPECTATOR:
		case TEAM_UNASSIGNED:
			strncpy( teamName, Localize( "#Spectators" ), sizeof( teamName ) );
			break;
		}

		DrawUtils::DrawHudString( g_Columns[COL_NAME].start, ypos, g_Columns[COL_NAME].end, teamName, r, g, b );
		DrawUtils::DrawHudNumberString( g_Columns[COL_PING].start, ypos, g_Columns[COL_PING].end, team_info->sumping / team_info->players, r, g, b );

		team_info->already_drawn = TRUE;  // set the already_drawn to be TRUE, so this team won't get drawn again

		// draw underline
		list_slot += 1.2f;
		FillRGBA( xstart, ystart + (list_slot * ROW_GAP), xend - xstart, 1, r, g, b, 255);

		list_slot += 0.4f;
		// draw all the players that belong to this team, indented slightly
		list_slot = DrawPlayers( list_slot, 10, team_info->name );
	}

	// draw all the players who are not in a team
	list_slot += 4.0f;
	DrawPlayers( list_slot, 0, "" );

	return 1;
}

// returns the ypos where it finishes drawing
int CHudScoreboard :: DrawPlayers( float list_slot, int nameoffset, const char *team )
{
	// draw the players, in order,  and restricted to team if set
	while ( 1 )
	{
		// Find the top ranking player
		int highest_frags = -99999;	int lowest_deaths = 99999;
		int best_player = 0;

		for ( int i = 1; i < MAX_PLAYERS; i++ )
		{
			if ( g_PlayerInfoList[i].name && g_PlayerExtraInfo[i].frags >= highest_frags )
			{
				if ( !(team && stricmp(g_PlayerExtraInfo[i].teamname, team)) )  // make sure it is the specified team
				{
					extra_player_info_t *pl_info = &g_PlayerExtraInfo[i];
					if ( pl_info->frags > highest_frags || pl_info->deaths < lowest_deaths )
					{
						best_player = i;
						lowest_deaths = pl_info->deaths;
						highest_frags = pl_info->frags;
					}
				}
			}
		}

		if ( !best_player )
			break;

		// draw out the best player
		hud_player_info_t *pl_info = &g_PlayerInfoList[best_player];

		int ypos = ystart + (list_slot * ROW_GAP);

		// check we haven't drawn too far down
		if ( ypos > yend )  // don't draw to close to the lower border
			break;

		int r = 255, g = 255, b = 255;
		float *colors = GetClientColor( best_player );
		r *= colors[0];
		g *= colors[1];
		b *= colors[2];

		if(pl_info->thisplayer) // hey, it's me!
		{
			if ( cl_modern_scoreboard && cl_modern_scoreboard->value != 0.0f && g_iXash )
			{
				SB_DrawRect( (float)( xstart + 4 ), (float)ypos, (float)( xend - xstart - 8 ), (float)ROW_GAP, 245, 166, 35, 40 );
				SB_DrawRect( (float)( xstart + 4 ), (float)ypos, 2.0f, (float)ROW_GAP, 245, 166, 35, 245 );
			}
			else
			{
				FillRGBABlend( xstart, ypos, xend - xstart, ROW_GAP, 255, 255, 255, 15 );
			}
		}

		DrawUtils::DrawHudString( g_Columns[COL_NAME].start + nameoffset, ypos, g_Columns[COL_NAME].start + 350, pl_info->name, r, g, b );

		if( cl_showplayerversion->value == 0.0f )
		{
			if( team && stricmp( team, "SPECTATOR" ))
			{
				// draw bomb( if player have the bomb )
				if( g_PlayerExtraInfo[best_player].dead )
					DrawUtils::DrawHudStringReverse( g_Columns[COL_ATTRIB].start, ypos, g_Columns[COL_ATTRIB].end, Localize( "#Cstrike_DEAD" ), r, g, b );
				else if( g_PlayerExtraInfo[best_player].has_c4 )
					DrawUtils::DrawHudStringReverse( g_Columns[COL_ATTRIB].start, ypos, g_Columns[COL_ATTRIB].end, Localize( "#Cstrike_BOMB" ), r, g, b );
				else if( g_PlayerExtraInfo[best_player].vip )
					DrawUtils::DrawHudStringReverse( g_Columns[COL_ATTRIB].start, ypos, g_Columns[COL_ATTRIB].end, Localize( "#Cstrike_VIP" ),  r, g, b );
				else if (g_PlayerExtraInfo[best_player].has_defuse_kit )
					DrawUtils::DrawHudStringReverse( g_Columns[COL_ATTRIB].start, ypos, g_Columns[COL_ATTRIB].end, Localize( "#Cstrike_DEFUSE_KIT" ),  r, g, b );
			}
		}
		else
		{
			DrawUtils::DrawHudStringReverse( g_Columns[COL_ATTRIB].start, ypos, g_Columns[COL_ATTRIB].end, gEngfuncs.PlayerInfo_ValueForKey( best_player, "cscl_ver" ),  r, g, b );
		}

		if ( g_PlayerExtraInfo[best_player].sb_health >= 0 && !g_PlayerExtraInfo[best_player].dead )
		{
			if ( gHUD.m_pShowHealth->value )
			{
				static char buf[64];
				sprintf( buf, "%d", g_PlayerExtraInfo[best_player].sb_health );
				DrawUtils::DrawHudStringReverse( g_Columns[COL_HP].start, ypos, g_Columns[COL_HP].end, buf, r, g, b );
			}
		}

		if ( g_PlayerExtraInfo[best_player].sb_account >= 0 )
		{
			if ( gHUD.m_pShowMoney->value )
			{
				static char buf[64];
				sprintf( buf, "$%d", g_PlayerExtraInfo[best_player].sb_account );
				DrawUtils::DrawHudStringReverse( g_Columns[COL_MONEY].start, ypos, g_Columns[COL_MONEY].end, buf, r, g, b );
			}
		}

		// draw kills (right to left)
		if( team && stricmp( team, "SPECTATOR" ) )
		{
			DrawUtils::DrawHudNumberString( g_Columns[COL_KILLS].start, ypos, g_Columns[COL_KILLS].end, g_PlayerExtraInfo[best_player].frags, r, g, b );

			// draw deaths
			DrawUtils::DrawHudNumberString( g_Columns[COL_DEATHS].start, ypos, g_Columns[COL_DEATHS].end, g_PlayerExtraInfo[best_player].deaths, r, g, b );
		}

		// draw ping & packetloss
		const char *value;
		if( pl_info->ping <= 5  // must be 0, until Xash's bug not fixed
			&& ( value = gEngfuncs.PlayerInfo_ValueForKey( best_player, "*bot" ) )
			&& atoi( value ) > 0 )
		{
			DrawUtils::DrawHudStringReverse( g_Columns[COL_PING].start, ypos, g_Columns[COL_PING].end, "BOT", r, g, b );
		}
		else
		{
			static char buf[64];
			sprintf( buf, "%d", pl_info->ping );
			DrawUtils::DrawHudStringReverse( g_Columns[COL_PING].start, ypos, g_Columns[COL_PING].end, buf, r, g, b );
		}

		pl_info->name = NULL;  // set the name to be NULL, so this client won't get drawn again
		list_slot++;
	}

	list_slot += 2.0f;

	return list_slot;
}


void CHudScoreboard :: GetAllPlayersInfo( void )
{
	memset( &g_PlayerInfoList[0], 0, sizeof( g_PlayerInfoList[0] ));

	for( int i = 1; i < MAX_PLAYERS; i++ )
		GetPlayerInfo( i, &g_PlayerInfoList[i] );
}

int CHudScoreboard :: MsgFunc_ScoreInfo( const char *pszName, int iSize, void *pbuf )
{
	m_iFlags |= HUD_DRAW;

	BufferReader reader( pszName, pbuf, iSize );
	short cl = reader.ReadByte();
	short frags = reader.ReadShort();
	short deaths = reader.ReadShort();
	short playerclass = reader.ReadShort();
	reader.ReadShort();

	if ( cl > 0 && cl <= MAX_PLAYERS )
	{
		g_PlayerExtraInfo[cl].frags = frags;
		g_PlayerExtraInfo[cl].deaths = deaths;
		g_PlayerExtraInfo[cl].playerclass = playerclass;

		//gViewPort->UpdateOnPlayerInfo();
	}

	return 1;
}

// Message handler for TeamInfo message
// accepts two values:
//		byte: client number
//		string: client team name
int CHudScoreboard :: MsgFunc_TeamInfo( const char *pszName, int iSize, void *pbuf )
{
	BufferReader reader( pszName, pbuf, iSize );
	short cl = reader.ReadByte();
	int teamNumber = 0;

	if ( cl > 0 && cl <= MAX_PLAYERS )
	{
		// set the players team
		char teamName[MAX_TEAM_NAME];
		strncpy( teamName, reader.ReadString(), MAX_TEAM_NAME );
		teamName[MAX_TEAM_NAME-1] = 0;

		if( !strcmp( teamName, "TERRORIST") )
			teamNumber = TEAM_TERRORIST;
		else if( !strcmp( teamName, "CT") )
			teamNumber = TEAM_CT;
		else if( !strcmp( teamName, "SPECTATOR" ) )
		{
			teamNumber = TEAM_SPECTATOR;
		}
		else if( !strcmp( teamName, "UNASSIGNED" ) )
		{
			teamNumber = TEAM_UNASSIGNED;
			strncpy( teamName, "SPECTATOR", MAX_TEAM_NAME );
		}
		// just in case
		else teamNumber = TEAM_UNASSIGNED;

		strncpy( g_PlayerExtraInfo[cl].teamname, teamName, MAX_TEAM_NAME );
		g_PlayerExtraInfo[cl].teamnumber = teamNumber;
	}

	// rebuild the list of teams

	// clear out player counts from teams
	for ( int i = 1; i <= m_iNumTeams; i++ )
	{
		g_TeamInfo[i].players = 0;
	}

	// rebuild the team list
	GetAllPlayersInfo();
	m_iNumTeams = 0;

	for ( int i = 1; i < MAX_PLAYERS; i++ )
	{
		int j;
		//if ( g_PlayerInfoList[i].name == NULL )
		//	continue;

		if ( g_PlayerExtraInfo[i].teamname[0] == 0 )
			continue; // skip over players who are not in a team

		// is this player in an existing team?
		for ( j = 1; j <= m_iNumTeams; j++ )
		{
			if ( g_TeamInfo[j].name[0] == '\0' )
				break;

			if ( !stricmp( g_PlayerExtraInfo[i].teamname, g_TeamInfo[j].name ) )
				break;
		}

		if ( j > m_iNumTeams )
		{
			// they aren't in a listed team, so make a new one
			for ( j = 1; j <= m_iNumTeams; j++ )
			{
				if ( g_TeamInfo[j].name[0] == '\0' )
					break;
			}


			m_iNumTeams = max( j, m_iNumTeams );

			strncpy( g_TeamInfo[j].name, g_PlayerExtraInfo[i].teamname, MAX_TEAM_NAME );
			g_TeamInfo[j].teamnumber = g_PlayerExtraInfo[i].teamnumber;
			g_TeamInfo[j].players = 0;
		}

		g_TeamInfo[j].players++;
	}

	// clear out any empty teams
	for ( int i = 1; i <= m_iNumTeams; i++ )
	{
		if ( g_TeamInfo[i].players < 1 )
			memset( &g_TeamInfo[i], 0, sizeof(team_info_t) );
	}

	return 1;
}

// Message handler for TeamScore message
// accepts three values:
//		string: team name
//		short: teams kills
//		short: teams deaths
// if this message is never received, then scores will simply be the combined totals of the players.
int CHudScoreboard :: MsgFunc_TeamScore( const char *pszName, int iSize, void *pbuf )
{
	BufferReader reader( pszName, pbuf, iSize );
	char *TeamName = reader.ReadString();
	int i;

	// find the team matching the name
	for ( i = 0; i < m_iNumTeams; i++ )
	{
		if ( !stricmp( TeamName, g_TeamInfo[i].name ) )
			break;
	}
	if ( i > m_iNumTeams )
	{
		reader.Flush();
		return 1;
	}

	// use this new score data instead of combined player scores
	g_TeamInfo[i].scores_overriden = TRUE;
	g_TeamInfo[i].frags = reader.ReadShort();
	// g_TeamInfo[i].deaths = reader.ReadShort();

	return 1;
}

void CHudScoreboard :: DeathMsg( int killer, int victim )
{
	// if we were the one killed,  or the world killed us, set the scoreboard to indicate suicide
	if ( victim == m_iPlayerNum || killer == 0 )
	{
		m_iLastKilledBy = killer ? killer : m_iPlayerNum;
		m_fLastKillTime = gHUD.m_flTime + 10;	// display who we were killed by for 10 seconds

		if ( killer == m_iPlayerNum )
			m_iLastKilledBy = m_iPlayerNum;
	}
}



void CHudScoreboard :: UserCmd_ShowScores( void )
{
	m_bForceDraw = false;
	m_bShowscoresHeld = true;
}

void CHudScoreboard :: UserCmd_HideScores( void )
{
	m_bForceDraw = m_bShowscoresHeld = false;
}


void CHudScoreboard	:: UserCmd_ShowScoreboard2()
{
	if( gEngfuncs.Cmd_Argc() != 9 )
	{
		ConsolePrint("showscoreboard2 <xstart> <xend> <ystart> <yend> <r> <g> <b> <a>");
	}

	// only remember fractions here, pixels are calculated in Draw()
	m_flForceRect[0] = atof(gEngfuncs.Cmd_Argv(1));
	m_flForceRect[1] = atof(gEngfuncs.Cmd_Argv(2));
	m_flForceRect[2] = atof(gEngfuncs.Cmd_Argv(3));
	m_flForceRect[3] = atof(gEngfuncs.Cmd_Argv(4));
	m_colors.r = atoi(gEngfuncs.Cmd_Argv(5));
	m_colors.g = atoi(gEngfuncs.Cmd_Argv(6));
	m_colors.b = atoi(gEngfuncs.Cmd_Argv(7));
	m_colors.a = atoi(gEngfuncs.Cmd_Argv(8));
	m_bDrawStroke = false;
	m_bForceDraw = true;
}

void CHudScoreboard :: UserCmd_HideScoreboard2()
{
	m_bForceDraw = m_bShowscoresHeld = false; // and disable it
}
