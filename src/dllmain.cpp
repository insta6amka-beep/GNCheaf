#include <windows.h>
#include <string>
#include <cstring>
#include <cstdio>
#include "overlay.h"
#include "settings.h"
#include "MinHook.h"

struct lua_State;
#define LUA_TNIL     0
#define LUA_TBOOLEAN 1
#define LUA_TFUNCTION 6

using fn_loadbuffer   = int  (__cdecl*)(lua_State*, const char*, size_t, const char*);
using fn_pcall        = int  (__cdecl*)(lua_State*, int, int, int);
using fn_getglobal    = int  (__cdecl*)(lua_State*, const char*);
using fn_setglobal    = void (__cdecl*)(lua_State*, const char*);
using fn_settop       = void (__cdecl*)(lua_State*, int);
using fn_gettop       = int  (__cdecl*)(lua_State*);
using fn_type         = int  (__cdecl*)(lua_State*, int);
using fn_toboolean    = int  (__cdecl*)(lua_State*, int);
using fn_tolstring    = const char* (__cdecl*)(lua_State*, int, size_t*);
using fn_pushstring   = void (__cdecl*)(lua_State*, const char*);
using fn_pushbool     = void (__cdecl*)(lua_State*, int);
using fn_pushnum      = void (__cdecl*)(lua_State*, double);
using fn_pushcfunc    = void (__cdecl*)(lua_State*, int (__cdecl*)(lua_State*), int);
using fn_createtable  = void (__cdecl*)(lua_State*, int, int);
using fn_setfield     = void (__cdecl*)(lua_State*, int, const char*);

static fn_loadbuffer  p_loadbuffer  = nullptr;
static fn_pcall       p_pcall       = nullptr;
static fn_getglobal   p_getglobal   = nullptr;
static fn_setglobal   p_setglobal   = nullptr;
static fn_settop      p_settop      = nullptr;
static fn_gettop      p_gettop      = nullptr;
static fn_type        p_type        = nullptr;
static fn_toboolean   p_toboolean   = nullptr;
static fn_tolstring   p_tolstring   = nullptr;
static fn_pushstring  p_pushstring  = nullptr;
static fn_pushbool    p_pushbool    = nullptr;
static fn_pushnum     p_pushnum     = nullptr;
static fn_pushcfunc   p_pushcfunc   = nullptr;
static fn_createtable p_createtable = nullptr;
static fn_setfield    p_setfield    = nullptr;

static HMODULE g_hModule = nullptr;
static bool g_done = false;
static bool g_busy = false;

//================ файлы ================
static std::string PayloadPath()
{
	char buf[MAX_PATH]{};
	GetModuleFileNameA(g_hModule, buf, MAX_PATH);
	std::string p(buf);
	size_t pos = p.find_last_of("\\/");
	if (pos != std::string::npos) p.resize(pos + 1);
	else p.clear();
	return p + "gmcheat.lua";
}

static std::string ReadFile(const std::string& path)
{
	FILE* f = nullptr;
	if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) return {};
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	std::string o;
	if (n > 0) {
		o.resize((size_t)n);
		fread(&o[0], 1, (size_t)n, f);
	}
	fclose(f);
	return o;
}

static void LuaPrint(lua_State* L, const char* msg)
{
	int top = p_gettop(L);
	p_getglobal(L, "print");
	if (p_type(L, -1) == LUA_TFUNCTION) {
		p_pushstring(L, msg);
		p_pcall(L, 1, 0, 0);
	}
	p_settop(L, top);
}

//================ GmCheat.Get(key) ================
static int __cdecl l_Get(lua_State* L)
{
	const char* k = p_tolstring(L, 1, nullptr);
	if (!k) { p_pushbool(L, 0); return 1; }

	Settings s = GetSettings();

	if (!strcmp(k, "menu_open"))   { p_pushbool(L, g_MenuOpen.load() ? 1 : 0); return 1; }
	if (!strcmp(k, "esp"))         { p_pushbool(L, s.esp ? 1 : 0);         return 1; }
	if (!strcmp(k, "esp_box"))     { p_pushbool(L, s.esp_box ? 1 : 0);     return 1; }
	if (!strcmp(k, "esp_name"))    { p_pushbool(L, s.esp_name ? 1 : 0);    return 1; }
	if (!strcmp(k, "esp_hp"))      { p_pushbool(L, s.esp_hp ? 1 : 0);      return 1; }
	if (!strcmp(k, "esp_dist"))    { p_pushbool(L, s.esp_dist ? 1 : 0);    return 1; }
	if (!strcmp(k, "esp_team"))    { p_pushbool(L, s.esp_team ? 1 : 0);    return 1; }
	if (!strcmp(k, "esp_maxdist")) { p_pushnum(L, (double)s.esp_maxdist); return 1; }

	if (!strcmp(k, "aim"))         { p_pushbool(L, s.aim ? 1 : 0);         return 1; }
	if (!strcmp(k, "aim_fov"))     { p_pushnum(L, (double)s.aim_fov);      return 1; }
	if (!strcmp(k, "aim_smooth"))  { p_pushnum(L, (double)s.aim_smooth);   return 1; }
	if (!strcmp(k, "aim_vis"))     { p_pushbool(L, s.aim_vis ? 1 : 0);     return 1; }
	if (!strcmp(k, "aim_team"))    { p_pushbool(L, s.aim_team ? 1 : 0);    return 1; }
	if (!strcmp(k, "aim_always"))  { p_pushbool(L, s.aim_always ? 1 : 0);  return 1; }

	if (!strcmp(k, "bhop"))        { p_pushbool(L, s.bhop ? 1 : 0);        return 1; }

	if (!strcmp(k, "esp_color")) {
		p_createtable(L, 0, 3);
		p_pushnum(L, (double)s.esp_color[0]); p_setfield(L, -2, "r");
		p_pushnum(L, (double)s.esp_color[1]); p_setfield(L, -2, "g");
		p_pushnum(L, (double)s.esp_color[2]); p_setfield(L, -2, "b");
		return 1;
	}

	p_pushbool(L, 0);
	return 1;
}

static void RegisterLuaApi(lua_State* L)
{
	int top = p_gettop(L);
	p_createtable(L, 0, 2);
	p_pushcfunc(L, &l_Get, 0);
	p_setfield(L, -2, "Get");
	p_setglobal(L, "GmCheat");
	p_settop(L, top);
}

static bool IsClientState(lua_State* L)
{
	int top = p_gettop(L);

	p_getglobal(L, "CLIENT");
	bool client = (p_type(L, -1) == LUA_TBOOLEAN) && p_toboolean(L, -1);
	p_settop(L, top);

	p_getglobal(L, "SERVER");
	bool server = (p_type(L, -1) == LUA_TBOOLEAN) && p_toboolean(L, -1);
	p_settop(L, top);

	p_getglobal(L, "LocalPlayer");
	bool lp = (p_type(L, -1) == LUA_TFUNCTION);
	p_settop(L, top);

	p_getglobal(L, "hook");
	bool hk = (p_type(L, -1) != LUA_TNIL);
	p_settop(L, top);

	return client && !server && lp && hk;
}

static void TryRun(lua_State* L)
{
	if (g_done || g_busy || !L) return;
	g_busy = true;

	if (!IsClientState(L)) { g_busy = false; return; }

	RegisterLuaApi(L);

	std::string src = ReadFile(PayloadPath());
	if (src.empty())
		src = "print('[GmCheat] gmcheat.lua not found next to DLL')\n";

	int base = p_gettop(L);
	if (p_loadbuffer(L, src.data(), src.size(), "@gmcheat.lua") == 0) {
		if (p_pcall(L, 0, 0, 0) != 0) {
			const char* e = p_tolstring(L, -1, nullptr);
			LuaPrint(L, e ? e : "[GmCheat] lua error");
		} else {
			LuaPrint(L, "[GmCheat] ready");
			g_done = true;
		}
	} else {
		const char* e = p_tolstring(L, -1, nullptr);
		LuaPrint(L, e ? e : "[GmCheat] compile error");
	}
	p_settop(L, base);
	g_busy = false;
}

static int __cdecl hk_lb(lua_State* L, const char* b, size_t s, const char* n)
{
	TryRun(L);
	return p_loadbuffer(L, b, s, n);
}

static int __cdecl hk_pc(lua_State* L, int a, int r, int e)
{
	TryRun(L);
	return p_pcall(L, a, r, e);
}

//================ init ================
static DWORD WINAPI InitThread(LPVOID)
{
	// 1) оверлей: внутри делает MH_Initialize() и вешает хук Present
	Overlay_Init();

	// 2) ждём lua_shared и вешаем хуки Lua
	HMODULE lua = nullptr;
	for (int i = 0; i < 900 && !lua; ++i) {
		lua = GetModuleHandleA("lua_shared.dll");
		if (!lua) Sleep(100);
	}
	if (!lua) return 0;

	p_loadbuffer  = (fn_loadbuffer) GetProcAddress(lua, "luaL_loadbuffer");
	p_pcall       = (fn_pcall)      GetProcAddress(lua, "lua_pcall");
	p_getglobal   = (fn_getglobal)  GetProcAddress(lua, "lua_getglobal");
	p_setglobal   = (fn_setglobal)  GetProcAddress(lua, "lua_setglobal");
	p_settop      = (fn_settop)     GetProcAddress(lua, "lua_settop");
	p_gettop      = (fn_gettop)     GetProcAddress(lua, "lua_gettop");
	p_type        = (fn_type)       GetProcAddress(lua, "lua_type");
	p_toboolean   = (fn_toboolean)  GetProcAddress(lua, "lua_toboolean");
	p_tolstring   = (fn_tolstring)  GetProcAddress(lua, "lua_tolstring");
	p_pushstring  = (fn_pushstring) GetProcAddress(lua, "lua_pushstring");
	p_pushbool    = (fn_pushbool)   GetProcAddress(lua, "lua_pushboolean");
	p_pushnum     = (fn_pushnum)    GetProcAddress(lua, "lua_pushnumber");
	p_pushcfunc   = (fn_pushcfunc)  GetProcAddress(lua, "lua_pushcclosure");
	p_createtable = (fn_createtable)GetProcAddress(lua, "lua_createtable");
	p_setfield    = (fn_setfield)   GetProcAddress(lua, "lua_setfield");

	if (!p_loadbuffer || !p_pcall || !p_getglobal || !p_setglobal || !p_settop ||
	    !p_gettop || !p_type || !p_toboolean || !p_tolstring || !p_pushstring ||
	    !p_pushbool || !p_pushnum || !p_pushcfunc || !p_createtable || !p_setfield)
		return 0;

	if (MH_CreateHook((LPVOID)p_loadbuffer, &hk_lb, (LPVOID*)&p_loadbuffer) != MH_OK)
		return 0;
	if (MH_CreateHook((LPVOID)p_pcall, &hk_pc, (LPVOID*)&p_pcall) != MH_OK)
		return 0;

	MH_EnableHook(MH_ALL_HOOKS);
	return 0;
}

BOOL APIENTRY DllMain(HMODULE hMod, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH) {
		g_hModule = hMod;
		DisableThreadLibraryCalls(hMod);
		HANDLE t = CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
		if (t) CloseHandle(t);
	}
	return TRUE;
}
