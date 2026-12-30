#pragma once

void TacticalHUD_Init( void );
void TacticalHUD_VidInit( void );
void TacticalHUD_OnLocalKill( bool headshot );
void TacticalHUD_OnLocalKillEx( const char *victimName, bool headshot, bool isKnife = false, const char *weaponName = "" );
void TacticalHUD_OnAnyKill( int killerIdx = 0, const char *killerName = "", bool isKnife = false );
void TacticalHUD_OnLocalDamage( int damageTaken, int armorTaken = 0 );
void TacticalHUD_OnLocalDamageDir( int damageTaken, const float *vecFrom );
bool TacticalHUD_IsModernDamage( void );
void TacticalHUD_OnLocalDeath( void );
void TacticalHUD_OnLocalDeathEx( const char *killerName, const char *weaponName, bool headshot );
void TacticalHUD_OnRoundReset( void );
void TacticalHUD_OnBombPlanted( void );
void TacticalHUD_OnBombCleared( void );

bool TacticalHUD_IsModernHud( void );
void TacticalHUD_SetHealth( int hp );
void TacticalHUD_SetArmor( int armor, bool hasHelmet );
void TacticalHUD_SetAmmo( int clip, int reserve, bool hasAmmo, int maxClipHint );
void TacticalHUD_SetMoney( int money, int delta, float fade );
void TacticalHUD_SetTimer( int minutes, int seconds );

void TacticalHUD_DrawHudCard( int x, int y, int w, int h, bool alert = false );
int  TacticalHUD_GetHudAlpha( int baseAlpha );

void TacticalHUD_DrawBackPanels( float flTime );
void TacticalHUD_DrawOverlays( float flTime );
