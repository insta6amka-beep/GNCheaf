#pragma once
#include <mutex>

struct Settings {
	// ESP
	bool  esp         = false;
	bool  esp_box     = true;
	bool  esp_name    = true;
	bool  esp_hp      = true;
	bool  esp_dist    = false;
	bool  esp_team    = false;
	float esp_maxdist = 3000.f;
	float esp_color[3] = { 0.35f, 0.72f, 1.00f };

	// Aimbot
	bool  aim         = false;
	float aim_fov     = 12.f;
	float aim_smooth  = 3.f;
	bool  aim_vis     = true;
	bool  aim_team    = false;
	bool  aim_always  = false;

	// Movement
	bool  bhop        = false;
};

inline Settings& CSS() { static Settings s; return s; }
inline std::mutex& CSM() { static std::mutex m; return m; }

inline Settings GetSettings()
{
	std::lock_guard<std::mutex> l(CSM());
	return CSS();
}

inline void SetSettings(const Settings& s)
{
	std::lock_guard<std::mutex> l(CSM());
	CSS() = s;
}
