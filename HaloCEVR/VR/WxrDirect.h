#pragma once
#include <d3d9.h>

// WinlatorXR direct frames: hands each finished eye image straight to the headset
// instead of leaving it in the game window for WinlatorXR to pick up by the red
// sync pixel. Tracking, buttons and haptics stay on the XrAPI UDP link as before.
//
// All of it goes through wxr_mod.dll, which WinlatorXR's Wine build provides. When
// that is missing, too old, or the shortcut's direct frames tick box is off,
// every call here does nothing and the game window is shown as it always was.
//
// Per frame, after the eye images are finished and before the game's Present:
//     WxrDirect::SubmitEye(device, eye, surface, rect, pose);   // once per eye drawn this frame
//     WxrDirect::Present();
namespace WxrDirect
{
	// The XrAPI packet values a frame was rendered with, unchanged
	struct Pose
	{
		float orientation[4]; // HMD quaternion x, y, z, w
		float position[3];    // HMD position, meters
		float ipd;            // meters; 0 for a single middle view (mono)
		float fovX, fovY;     // degrees: the FOV the image covers
	};

	// eye: 0 left, 1 right. rect: x, y, width, height of the eye in surface, or
	// nullptr for all of it. A mode that draws one eye per frame (AER) submits
	// just that eye; mono submits eye 0 only and it is shown to both
	void SubmitEye(IDirect3DDevice9* device, int eye, IDirect3DSurface9* surface, const int* rect, const Pose& pose);

	// Sends what was submitted. Returns true while the headset is showing it
	bool Present();

	// Whether the headset showed the last frame sent
	bool IsShowing();

	// Temporal foveation: the share of the full view's tangents to draw the next frame with,
	// 1 for the full view. Ask once a frame, before drawing it
	float FovShare();

	// Before the device is Reset or released
	void Shutdown();
}
