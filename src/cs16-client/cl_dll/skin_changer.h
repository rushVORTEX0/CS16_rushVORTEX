#pragma once

struct model_s;

enum CustomKnifeType
{
	KNIFE_CLASSIC = 0,
	KNIFE_KARAMBIT,
	KNIFE_BUTTERFLY,
	KNIFE_M9,
	KNIFE_TALON,
	KNIFE_SKELETON,
	KNIFE_STILETTO,
};

void SkinChanger_Init( void );
void SkinChanger_VidInit( void );
void SkinChanger_ReloadCache( void );
int SkinChanger_GetActiveKnifeType( void );
struct model_s *SkinChanger_ResolveViewModel( struct model_s *pOrigModel );
struct model_s *SkinChanger_ResolvePlayerModel( int playerIdx, struct model_s *pOrigModel );
int SkinChanger_ApplyGloveTextures( void *pHdrVoid, int *savedTexIdx, int *savedSlots, int maxSaved );
void SkinChanger_RestoreGloveTextures( void *pHdrVoid, const int *savedTexIdx, const int *savedSlots, int count );
bool V_GetKnifeInspectState( float *outElapsed, float *outDuration );
