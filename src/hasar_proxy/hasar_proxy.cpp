#include "exports.inc"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "extdll.h"
#include "eiface.h"

typedef void (__stdcall *GiveFnptrsToDll_fn)(enginefuncs_t *pengfuncsFromEngine, globalvars_t *pGlobals);
typedef int  (*GetEntityAPI_fn)(DLL_FUNCTIONS *pFunctionTable, int interfaceVersion);

static enginefuncs_t g_origEng;
static globalvars_t *g_pGlobals = NULL;
static DLL_FUNCTIONS g_origDll;
static HMODULE g_hOrig = NULL;

static float g_prevHp[65];

static unsigned short FixedUnsigned16(float value, float scale)
{
	int output = (int)(value * scale);
	if (output < 0) output = 0;
	if (output > 0xFFFF) output = 0xFFFF;
	return (unsigned short)output;
}

static short FixedSigned16(float value, float scale)
{
	int output = (int)(value * scale);
	if (output > 32767) output = 32767;
	if (output < -32768) output = -32768;
	return (short)output;
}

static void SendDamageHud(edict_t *attacker, int damage, bool killed)
{
	if (!attacker || attacker->free)
		return;
	if (attacker->v.flags & FL_FAKECLIENT)
		return;

	char text[32];
	_snprintf_s(text, sizeof(text), _TRUNCATE, "%d", damage);

	int r = 255;
	int g = killed ? 60 : 220;
	int b = killed ? 60 : 0;

	g_origEng.pfnMessageBegin(MSG_ONE_UNRELIABLE, 23 /* SVC_TEMPENTITY */, NULL, attacker);
	g_origEng.pfnWriteByte(TE_TEXTMESSAGE);
	g_origEng.pfnWriteByte(3);                              // channel
	g_origEng.pfnWriteShort(FixedSigned16(-1.0f, 1 << 13)); // x = centered
	g_origEng.pfnWriteShort(FixedSigned16(0.56f, 1 << 13)); // y = below crosshair
	g_origEng.pfnWriteByte(0);                              // effect = fade
	g_origEng.pfnWriteByte(r);
	g_origEng.pfnWriteByte(g);
	g_origEng.pfnWriteByte(b);
	g_origEng.pfnWriteByte(0);
	g_origEng.pfnWriteByte(r);
	g_origEng.pfnWriteByte(g);
	g_origEng.pfnWriteByte(b);
	g_origEng.pfnWriteByte(0);
	g_origEng.pfnWriteShort(FixedUnsigned16(0.05f, 1 << 8)); // fadein
	g_origEng.pfnWriteShort(FixedUnsigned16(0.20f, 1 << 8)); // fadeout
	g_origEng.pfnWriteShort(FixedUnsigned16(1.20f, 1 << 8)); // holdtime
	g_origEng.pfnWriteString(text);
	g_origEng.pfnMessageEnd();
}

static void Hook_StartFrame(void)
{
	if (g_origDll.pfnStartFrame)
		g_origDll.pfnStartFrame();

	if (!g_pGlobals || !g_origEng.pfnPEntityOfEntIndex)
		return;

	int maxc = g_pGlobals->maxClients;
	if (maxc > 64) maxc = 64;

	for (int i = 1; i <= maxc; i++)
	{
		edict_t *ed = g_origEng.pfnPEntityOfEntIndex(i);
		if (!ed || ed->free || ed->v.netname == 0)
		{
			g_prevHp[i] = 0.0f;
			continue;
		}

		float hp = ed->v.health;
		if (g_prevHp[i] > 0.0f && hp < g_prevHp[i])
		{
			int dmg = (int)(g_prevHp[i] - hp + 0.5f);
			if (dmg > 0 && dmg < 1000)
			{
				edict_t *inf = ed->v.dmg_inflictor;
				if (inf && !inf->free)
				{
					int idx = g_origEng.pfnIndexOfEdict(inf);
					if (idx < 1 || idx > maxc)
					{
						inf = inf->v.owner;
						if (inf && !inf->free)
							idx = g_origEng.pfnIndexOfEdict(inf);
						else
							idx = 0;
					}
					if (idx >= 1 && idx <= maxc && inf != ed)
					{
						SendDamageHud(inf, dmg, (hp <= 0.0f || ed->v.deadflag != DEAD_NO));
					}
				}
			}
		}

		g_prevHp[i] = (hp > 0.0f && ed->v.deadflag == DEAD_NO) ? hp : 0.0f;
	}
}

static HMODULE GetOrigDll(void)
{
	if (!g_hOrig)
		g_hOrig = GetModuleHandleA("mp_amd64.dll");
	if (!g_hOrig)
		g_hOrig = LoadLibraryA("cstrike\\dlls\\mp_amd64.dll");
	return g_hOrig;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
	if (fdwReason == DLL_PROCESS_ATTACH)
	{
		char path[MAX_PATH];
		DWORD len = GetModuleFileNameA(hinstDLL, path, MAX_PATH);
		if (len > 0 && len < MAX_PATH)
		{
			char *slash = strrchr(path, '\\');
			if (slash)
			{
				*slash = '\0';
				SetDllDirectoryA(path);
			}
		}
	}
	return TRUE;
}

extern "C" void __stdcall GiveFnptrsToDll(enginefuncs_t *pengfuncsFromEngine, globalvars_t *pGlobals)
{
	memcpy(&g_origEng, pengfuncsFromEngine, sizeof(enginefuncs_t));
	g_pGlobals = pGlobals;
	memset(g_prevHp, 0, sizeof(g_prevHp));

	HMODULE hOrig = GetOrigDll();
	if (hOrig)
	{
		GiveFnptrsToDll_fn fn = (GiveFnptrsToDll_fn)GetProcAddress(hOrig, "GiveFnptrsToDll");
		if (fn)
			fn(pengfuncsFromEngine, pGlobals);
	}
}

extern "C" int GetEntityAPI(DLL_FUNCTIONS *pFunctionTable, int interfaceVersion)
{
	HMODULE hOrig = GetOrigDll();
	if (!hOrig)
		return 0;

	GetEntityAPI_fn fn = (GetEntityAPI_fn)GetProcAddress(hOrig, "GetEntityAPI");
	if (!fn)
		return 0;

	int res = fn(pFunctionTable, interfaceVersion);
	if (res && pFunctionTable)
	{
		memcpy(&g_origDll, pFunctionTable, sizeof(DLL_FUNCTIONS));
		pFunctionTable->pfnStartFrame = Hook_StartFrame;
		if (g_origEng.pfnServerPrint)
			g_origEng.pfnServerPrint("[HASAR] Xash3D Hasar Gosterici aktif!\n");
	}
	return res;
}
