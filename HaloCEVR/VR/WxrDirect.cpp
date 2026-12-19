#include "WxrDirect.h"
#include "../Logger.h"
#include <windows.h>
#include <stdint.h>

namespace
{
	// wxr_mod.dll's exports, loaded at run time so the mod still starts without it
	struct wxr_mod_eye
	{
		float orientation[4];
		float position[3];
		float fov[4];
	};

	typedef int(__cdecl* PFN_Init9)(IDirect3DDevice9*);
	typedef int(__cdecl* PFN_SubmitEye9)(int, IDirect3DSurface9*, const int32_t*, const wxr_mod_eye*);
	typedef int(__cdecl* PFN_Present)(void);
	typedef void(__cdecl* PFN_Shutdown)(void);
	typedef void(__cdecl* PFN_EyeFromHmd)(const float*, const float*, float, float, float, int, wxr_mod_eye*);
	typedef const char*(__cdecl* PFN_Status)(void);
	typedef float(__cdecl* PFN_FovShare)(void);

	PFN_Init9 pInit9;
	PFN_SubmitEye9 pSubmitEye9;
	PFN_Present pPresent;
	PFN_Shutdown pShutdown;
	PFN_EyeFromHmd pEyeFromHmd;
	PFN_Status pStatus; //optional: older helpers have none
	PFN_FovShare pFovShare; //optional: temporal foveation, newer helpers only
	bool bLoggedShare = false;

	bool bTriedLoad = false;
	bool bTriedInit = false;
	bool bReady = false;
	bool bSubmitted = false;
	int lastShown = -1;

	//Diagnostics: frame rate and the time spent in the helper, logged every 5 seconds
	LARGE_INTEGER statStart, statFreq;
	double statHelperSeconds = 0.0;
	int statFrames = 0;
	bool bLoggedFov = false;

	double Seconds(const LARGE_INTEGER& from, const LARGE_INTEGER& to)
	{
		if (statFreq.QuadPart == 0)
		{
			QueryPerformanceFrequency(&statFreq);
		}
		return static_cast<double>(to.QuadPart - from.QuadPart) / static_cast<double>(statFreq.QuadPart);
	}

	bool Load()
	{
		if (bTriedLoad)
		{
			return pInit9 != nullptr;
		}
		bTriedLoad = true;

		//Wine always takes the wxr_mod.dll built into WinlatorXR's Wine, even for a copy loaded by
		//full path, so a newer helper to try before Wine has it sits beside halo.exe as wxr_mod_dev.dll
		char path[MAX_PATH];
		HMODULE module = nullptr;
		if (GetModuleFileNameA(NULL, path, MAX_PATH - 16))
		{
			char* slash = strrchr(path, '\\');
			if (slash)
			{
				strcpy_s(slash + 1, MAX_PATH - (slash + 1 - path), "wxr_mod_dev.dll");
				if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES)
				{
					module = LoadLibraryA(path);
				}
			}
		}
		if (!module)
		{
			module = LoadLibraryA("wxr_mod.dll");
		}
		if (!module)
		{
			Logger::log << "[WxrDirect] wxr_mod.dll not found: using the game window" << std::endl;
			return false;
		}
		if (GetModuleFileNameA(module, path, MAX_PATH))
		{
			Logger::log << "[WxrDirect] using " << path << std::endl;
		}
		pInit9 = (PFN_Init9)GetProcAddress(module, "WxrModInit9");
		pSubmitEye9 = (PFN_SubmitEye9)GetProcAddress(module, "WxrModSubmitEye9");
		pPresent = (PFN_Present)GetProcAddress(module, "WxrModPresent");
		pShutdown = (PFN_Shutdown)GetProcAddress(module, "WxrModShutdown");
		pEyeFromHmd = (PFN_EyeFromHmd)GetProcAddress(module, "WxrModEyeFromHmd");
		pStatus = (PFN_Status)GetProcAddress(module, "WxrModStatus");
		pFovShare = (PFN_FovShare)GetProcAddress(module, "WxrModFovShare");
		if (!pInit9 || !pSubmitEye9 || !pPresent || !pShutdown || !pEyeFromHmd)
		{
			Logger::log << "[WxrDirect] this wxr_mod.dll has no D3D9 support: using the game window" << std::endl;
			pInit9 = nullptr;
			return false;
		}
		return true;
	}
}

void WxrDirect::SubmitEye(IDirect3DDevice9* device, int eye, IDirect3DSurface9* surface, const int* rect, const Pose& pose)
{
	if (!bTriedInit)
	{
		bTriedInit = true;
		bReady = Load() && pInit9(device);
		Logger::log << "[WxrDirect] direct frames " << (bReady ? "available" : "not available") << std::endl;
		if (!bReady && pStatus)
		{
			Logger::log << "[WxrDirect] reason: " << pStatus() << std::endl;
		}
	}
	if (!bReady || !surface)
	{
		return;
	}

	if (!bLoggedFov)
	{
		Logger::log << "[WxrDirect] eye FOV " << pose.fovX << " x " << pose.fovY << " degrees" << std::endl;
		bLoggedFov = true;
	}

	wxr_mod_eye out;
	pEyeFromHmd(pose.orientation, pose.position, pose.ipd, pose.fovX, pose.fovY, eye, &out);
	LARGE_INTEGER before, after;
	QueryPerformanceCounter(&before);
	pSubmitEye9(eye, surface, reinterpret_cast<const int32_t*>(rect), &out);
	QueryPerformanceCounter(&after);
	statHelperSeconds += Seconds(before, after);
	bSubmitted = true;
}

bool WxrDirect::Present()
{
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	if (statFrames == 0)
	{
		statStart = now;
	}
	statFrames++;
	const double elapsed = Seconds(statStart, now);
	if (elapsed >= 5.0)
	{
		Logger::log << "[WxrDirect] " << ((statFrames - 1) / elapsed) << " fps, " << (statHelperSeconds * 1000.0 / (statFrames - 1)) << " ms a frame in the helper" << (bReady ? "" : " (not in use)") << std::endl;
		statStart = now;
		statFrames = 1;
		statHelperSeconds = 0.0;
	}

	if (!bReady || !bSubmitted)
	{
		return false;
	}
	bSubmitted = false;

	LARGE_INTEGER before, after;
	QueryPerformanceCounter(&before);
	int shown = pPresent();
	QueryPerformanceCounter(&after);
	statHelperSeconds += Seconds(before, after);
	if (shown != lastShown)
	{
		Logger::log << "[WxrDirect] " << (shown ? "the headset is showing direct frames" : "the headset is showing the game window") << std::endl;
		lastShown = shown;
	}
	return shown != 0;
}

bool WxrDirect::IsShowing()
{
	return bReady && lastShown == 1;
}

float WxrDirect::FovShare()
{
	if (!bReady || !pFovShare)
	{
		return 1.0f;
	}
	const float share = pFovShare();
	if (share < 1.0f && !bLoggedShare)
	{
		bLoggedShare = true;
		Logger::log << "[WxrDirect] temporal foveation: narrow frames at " << share << " of the full view" << std::endl;
	}
	return share;
}

void WxrDirect::Shutdown()
{
	if (bReady)
	{
		pShutdown();
		Logger::log << "[WxrDirect] shut down" << std::endl;
	}
	// The next SubmitEye starts again with the device as it is then
	bReady = false;
	bTriedInit = false;
	bSubmitted = false;
	lastShown = -1;
}
