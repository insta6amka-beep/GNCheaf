#include "overlay.h"
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
#include <d3d9.h>
#pragma comment(lib, "d3d9.lib")
#include "MinHook.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

std::atomic<bool> g_MenuOpen{ false };

static IDirect3DDevice9* g_Dev = nullptr;
static HWND    g_Hwnd = nullptr;
static WNDPROC g_OldWndProc = nullptr;
static bool    g_ImGuiReady = false;
static bool    g_InitDone = false;

using Present_t = HRESULT(__stdcall*)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
static Present_t oPresent = nullptr;

//================ Тема ================
static void ApplyTheme()
{
	ImGuiStyle& st = ImGui::GetStyle();
	auto& c = st.Colors;

	st.WindowRounding   = 8.f;
	st.ChildRounding    = 6.f;
	st.FrameRounding    = 6.f;
	st.PopupRounding    = 6.f;
	st.GrabRounding     = 6.f;
	st.ScrollbarRounding= 6.f;
	st.TabRounding      = 6.f;
	st.WindowPadding    = ImVec2(14, 12);
	st.FramePadding     = ImVec2(9, 6);
	st.ItemSpacing      = ImVec2(9, 9);
	st.WindowBorderSize = 0.f;
	st.FrameBorderSize  = 0.f;

	c[ImGuiCol_WindowBg]         = ImVec4(0.055f, 0.062f, 0.078f, 0.97f);
	c[ImGuiCol_ChildBg]          = ImVec4(0.075f, 0.083f, 0.102f, 1.00f);
	c[ImGuiCol_PopupBg]          = ImVec4(0.075f, 0.083f, 0.102f, 0.98f);
	c[ImGuiCol_Border]           = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
	c[ImGuiCol_FrameBg]          = ImVec4(0.13f, 0.145f, 0.18f, 1.00f);
	c[ImGuiCol_FrameBgHovered]   = ImVec4(0.18f, 0.20f, 0.25f, 1.00f);
	c[ImGuiCol_FrameBgActive]    = ImVec4(0.22f, 0.25f, 0.31f, 1.00f);
	c[ImGuiCol_TitleBg]          = ImVec4(0.075f, 0.083f, 0.102f, 1.00f);
	c[ImGuiCol_TitleBgActive]    = ImVec4(0.075f, 0.083f, 0.102f, 1.00f);
	c[ImGuiCol_Button]           = ImVec4(0.13f, 0.145f, 0.18f, 1.00f);
	c[ImGuiCol_ButtonHovered]    = ImVec4(0.23f, 0.51f, 0.96f, 0.55f);
	c[ImGuiCol_ButtonActive]     = ImVec4(0.23f, 0.51f, 0.96f, 0.85f);
	c[ImGuiCol_CheckMark]        = ImVec4(0.35f, 0.72f, 1.00f, 1.00f);
	c[ImGuiCol_SliderGrab]       = ImVec4(0.35f, 0.72f, 1.00f, 1.00f);
	c[ImGuiCol_SliderGrabActive] = ImVec4(0.55f, 0.82f, 1.00f, 1.00f);
	c[ImGuiCol_Header]           = ImVec4(0.23f, 0.51f, 0.96f, 0.35f);
	c[ImGuiCol_HeaderHovered]    = ImVec4(0.23f, 0.51f, 0.96f, 0.55f);
	c[ImGuiCol_HeaderActive]     = ImVec4(0.23f, 0.51f, 0.96f, 0.80f);
	c[ImGuiCol_Tab]              = ImVec4(0.10f, 0.11f, 0.14f, 1.00f);
	c[ImGuiCol_TabHovered]       = ImVec4(0.23f, 0.51f, 0.96f, 0.55f);
	c[ImGuiCol_TabSelected]      = ImVec4(0.23f, 0.51f, 0.96f, 0.85f);
	c[ImGuiCol_Text]             = ImVec4(0.92f, 0.94f, 0.98f, 1.00f);
	c[ImGuiCol_TextDisabled]     = ImVec4(0.55f, 0.58f, 0.65f, 1.00f);
	c[ImGuiCol_Separator]        = ImVec4(1.00f, 1.00f, 1.00f, 0.07f);
	c[ImGuiCol_ScrollbarBg]      = ImVec4(0.055f, 0.062f, 0.078f, 0.00f);
}

//================ Меню ================
static void Label(const char* txt)
{
	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.58f, 0.65f, 1.f));
	ImGui::TextUnformatted(txt);
	ImGui::PopStyleColor();
	ImGui::Spacing();
}

static void DrawMenu()
{
	Settings s = GetSettings();
	bool changed = false;

	ImGui::SetNextWindowSize(ImVec2(500, 430), ImGuiCond_FirstUseEver);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::Begin("GmCheat", nullptr,
		ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);
	ImGui::PopStyleVar();

	// кастомный хедер
	{
		ImDrawList* dl = ImGui::GetWindowDrawList();
		ImVec2 p = ImGui::GetCursorScreenPos();
		float w = ImGui::GetWindowWidth();
		dl->AddRectFilled(p, ImVec2(p.x + w, p.y + 52.f),
			IM_COL32(13, 15, 19, 255), 8.f, ImDrawFlags_RoundCornersTop);
		dl->AddRectFilled(p, ImVec2(p.x + 4.f, p.y + 52.f),
			IM_COL32(59, 130, 246, 255), 8.f, ImDrawFlags_RoundCornersTopLeft);
		dl->AddText(ImVec2(p.x + 18.f, p.y + 16.f), IM_COL32(235, 240, 250, 255), "GmCheat");
		dl->AddText(ImVec2(p.x + w - 78.f, p.y + 18.f), IM_COL32(120, 128, 145, 255), "INS to hide");
		ImGui::Dummy(ImVec2(w, 52.f));
	}

	ImGui::BeginChild("body", ImVec2(0, 0), false, ImGuiWindowFlags_NoScrollbar);

	if (ImGui::BeginTabBar("tabs"))
	{
		if (ImGui::BeginTabItem("Visuals"))
		{
			Label("ESP");
			changed |= ImGui::Checkbox("Enable ESP", &s.esp);
			if (s.esp) {
				changed |= ImGui::Checkbox("Boxes", &s.esp_box);
				ImGui::SameLine(180); changed |= ImGui::Checkbox("Nickname", &s.esp_name);
				changed |= ImGui::Checkbox("Health bar", &s.esp_hp);
				ImGui::SameLine(180); changed |= ImGui::Checkbox("Distance", &s.esp_dist);
				changed |= ImGui::Checkbox("Show teammates", &s.esp_team);
				changed |= ImGui::SliderFloat("Max distance", &s.esp_maxdist, 300.f, 8000.f, "%.0f");
				changed |= ImGui::ColorEdit3("Box color", s.esp_color);
			}
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Aimbot"))
		{
			changed |= ImGui::Checkbox("Enable aimbot", &s.aim);
			if (s.aim) {
				changed |= ImGui::SliderFloat("FOV", &s.aim_fov, 1.f, 90.f, "%.1f");
				changed |= ImGui::SliderFloat("Smoothing", &s.aim_smooth, 1.f, 20.f, "%.1f");
				changed |= ImGui::Checkbox("Visible only", &s.aim_vis);
				ImGui::SameLine(180); changed |= ImGui::Checkbox("Teammates", &s.aim_team);
				changed |= ImGui::Checkbox("Always on (not LMB)", &s.aim_always);
			}
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Movement"))
		{
			changed |= ImGui::Checkbox("Bunnyhop", &s.bhop);
			ImGui::EndTabItem();
		}

		ImGui::EndTabBar();
	}

	ImGui::EndChild();
	ImGui::End();

	if (changed) SetSettings(s);
}

//================ WndProc ================
static LRESULT CALLBACK hkWndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	if (m == WM_KEYDOWN && w == VK_INSERT) {
		g_MenuOpen = !g_MenuOpen;
		return 0;
	}

	if (g_MenuOpen) {
		ImGui_ImplWin32_WndProcHandler(h, m, w, l);
		switch (m) {
		case WM_MOUSEMOVE:
		case WM_LBUTTONDOWN: case WM_LBUTTONUP:
		case WM_RBUTTONDOWN: case WM_RBUTTONUP:
		case WM_MBUTTONDOWN: case WM_MBUTTONUP:
		case WM_MOUSEWHEEL:
		case WM_KEYDOWN: case WM_KEYUP:
		case WM_CHAR:
		case WM_SYSKEYDOWN: case WM_SYSKEYUP:
			return 0;
		}
	}

	return CallWindowProc(g_OldWndProc, h, m, w, l);
}

//================ ImGui init ================
static void InitImGui()
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
	io.IniFilename = nullptr;

	ImFont* f = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.0f);
	if (!f) io.Fonts->AddFontDefault();
	io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 22.0f);

	ApplyTheme();
	ImGui_ImplWin32_Init(g_Hwnd);
	ImGui_ImplDX9_Init(g_Dev);
	g_ImGuiReady = true;
}

//================ Present hook ================
static HRESULT __stdcall hkPresent(IDirect3DDevice9* dev, const RECT* s,
	const RECT* d, HWND w, const RGNDATA* r)
{
	if (!g_ImGuiReady) {
		g_Dev = dev;
		InitImGui();
	}

	if (dev->TestCooperativeLevel() == D3DERR_DEVICENOTRESET) {
		ImGui_ImplDX9_InvalidateDeviceObjects();
		ImGui_ImplDX9_CreateDeviceObjects();
	}

	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	if (g_MenuOpen)
		DrawMenu();

	ImGui::Render();
	ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());

	return oPresent(dev, s, d, w, r);
}

//================ Поиск vtable ================
static bool HookPresent()
{
	WNDCLASSEXA wc{};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = DefWindowProcA;
	wc.hInstance = GetModuleHandleA(nullptr);
	wc.lpszClassName = "GmCheatDummy";
	RegisterClassExA(&wc);

	HWND hw = CreateWindowExA(0, wc.lpszClassName, "", WS_OVERLAPPEDWINDOW,
		0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);
	if (!hw) return false;

	IDirect3D9* d3d = Direct3DCreate9(D3D_SDK_VERSION);
	if (!d3d) return false;

	D3DPRESENT_PARAMETERS pp{};
	pp.Windowed = TRUE;
	pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	pp.hDeviceWindow = hw;

	IDirect3DDevice9* dev = nullptr;
	HRESULT hr = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hw,
		D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev);

	void* target = nullptr;
	if (SUCCEEDED(hr) && dev) {
		void** vt = *reinterpret_cast<void***>(dev);
		target = vt[17]; // IDirect3DDevice9::Present
		dev->Release();
	}

	d3d->Release();
	DestroyWindow(hw);
	UnregisterClassA(wc.lpszClassName, wc.hInstance);
	if (!target) return false;

	if (MH_CreateHook(target, &hkPresent, reinterpret_cast<LPVOID*>(&oPresent)) != MH_OK)
		return false;

	return MH_EnableHook(target) == MH_OK;
}

bool Overlay_Init()
{
	if (g_InitDone) return true;

	for (int i = 0; i < 300 && !g_Hwnd; ++i) {
		g_Hwnd = FindWindowA("Valve001", nullptr);
		if (!g_Hwnd) Sleep(100);
	}
	if (!g_Hwnd) return false;

	g_OldWndProc = (WNDPROC)SetWindowLongPtrA(g_Hwnd, GWLP_WNDPROC, (LONG_PTR)hkWndProc);

	if (MH_Initialize() != MH_OK) return false;
	if (!HookPresent()) return false;

	g_InitDone = true;
	return true;
}

void Overlay_Shutdown()
{
	if (g_OldWndProc && g_Hwnd)
		SetWindowLongPtrA(g_Hwnd, GWLP_WNDPROC, (LONG_PTR)g_OldWndProc);
}
