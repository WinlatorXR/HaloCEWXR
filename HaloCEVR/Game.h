#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include "Config/Config.h"
#include "VR/IVR.h"
#include "Helpers/Renderer.h"
#include "Helpers/RenderTarget.h"
#include "Helpers/Objects.h"
#include "Maths/Vectors.h"
#include "WeaponHandler.h"
#include "InputHandler.h"
#include "InGameRenderer.h"
#include "Profiler.h"
#include "UI/UIRenderer.h"
#include "UI/SettingsMenu.h"

enum class ERenderState { UNKNOWN, LEFT_EYE, RIGHT_EYE, GAME, SCOPE};

class Game
{
public:
	static Game instance;

	void Init();
	void Shutdown();

	void OnInitDirectX();
	void PreDrawFrame(struct Renderer* renderer, float deltaTime);
	void PreDrawEye(struct Renderer* renderer, float deltaTime, int eye);
	void PostDrawEye(struct Renderer* renderer, float deltaTime, int eye);
	bool PreDrawScope(struct Renderer* renderer, float deltaTime);
	void PostDrawScope(struct Renderer* renderer, float deltaTime);
	void PreDrawMirror(struct Renderer* renderer, float deltaTime);
	void PostDrawMirror(struct Renderer* renderer, float deltaTime);
	void PostDrawFrame(struct Renderer* renderer, float deltaTime);
	Vector3 GetSmoothedInput() const;

	bool PreDrawHUD();
	void PostDrawHUD();

	bool PreDrawMenu();
	void PostDrawMenu();

	bool PreDrawLoading(int param1, struct Renderer* renderer);
	void PostDrawLoading(int param1, struct Renderer* renderer);

	bool PreDrawCrosshair(short* anchorLocation);
	void PostDrawCrosshair();

	void PreDrawImage(void* param1, void* param2);
	void PostDrawImage(void* param1, void* param2);

	void UpdateViewModel(HaloID& id, struct Vector3* pos, struct Vector3* facing, struct Vector3* up, struct TransformQuat* BoneTransforms, struct Transform* OutBoneTransforms);
	void PreFireWeapon(HaloID& WeaponID, short param2);
	void PostFireWeapon(HaloID& WeaponID, short param2);
	void PreThrowGrenade(HaloID& playerID);
	void PostThrowGrenade(HaloID& playerID);
	bool GetCalculatedHandPositions(Matrix4& controllerTransform, Vector3& dominantHandPos, Vector3& offHand); 
	void ReloadStart(HaloID param1, short param2, bool param3);
	void ReloadEnd(short param1, HaloID param2);

	void UpdateInputs();
	void CalculateSmoothedInput();
	void UpdateAltRoomscaleMode(); //For alternative roomscale movement method from LivingFray mod

	void UpdateCamera(float& yaw, float& pitch);
	void SetMousePosition(int& x, int& y);
	void UpdateMouseInfo(struct MouseInfo* mouseInfo);

	void SetViewportScale(struct Viewport* viewport);

	bool GetDrawMirror() const { return mirrorSource == ERenderState::GAME && c_DrawMirror->Value(); }

	ERenderState GetRenderState() const { return renderState; }

	float GetScopeSize() const { return c_ScopeScale->Value(); }

	float MetresToWorld(float m) const;
	float WorldToMetres(float w) const;

	//Size of a single eye image. Identical to the view size unless SBS is active,
	//in which case the width is halved and the height is untouched
	UINT GetEyeViewWidth() const;
	UINT GetEyeViewHeight() const;

	bool GetWorldWeaponAim(Vector3& outPosition, Vector3& outAim, Vector3& upDir) const;

	bool IsMultiplayerSession() const;
	bool IsJoinedMultiplayerClient() const;

	inline IVR* GetVR() const { return vr; }

	UINT backBufferWidth = 600;
	UINT backBufferHeight = 600;

	// HACK: Some places it is hard to get the delta time (e.g. updating the camera)
	// Using the last known delta time should be good enough
	float lastDeltaTime = 0.0f;

	bool bNeedsRecentre = true;
	bool bUseTwoHandAim = false;
	bool bIsFiring = false;
	bool bIsReloading = false;
	bool bLeftHanded = false;

	bool bEnableAltEyeRendering = false;
	bool bAltEyeRender = false;
	bool bEnableSBSRendering = false;

	//Stereo SBS only: set when the scope pass actually ran this frame, so PostDrawFrame knows
	//whether to composite the scope surface. scopeSurfaces[0] is cleared to opaque black every
	//frame, so blitting it unconditionally would black out the screen
	bool bScopeRenderedThisFrame = false;

	bool bCombineUseReload = false;
	bool bAlwaysTwoHand = false;
	bool bAltRoomscaleMode = false; //For alternative roomscale movement method from LivingFray mod

	Config config;

	InGameRenderer inGameRenderer;
	InGameRenderer scopeRenderer;
	UIRenderer* uiRenderer;
	SettingsMenu* settingsMenu;

	bool bDetectedChimera = false;
	Vector3 LastLookDir;

	bool bLoadedConfig = false;
	bool bSavedConfig = false;

	bool bIsCustom = false;

	UINT overlayWidth = 640;
	UINT overlayHeight = 640;

	int OpenXRFrameID = 0;
	int OpenXRFrameWait = 0;
	int RenderEyeValue = 0;
	//Temporal foveation under direct frames: the share of the full view this frame is drawn with
	float FovShare = 1.0f;

#if USE_PROFILER
	Profiler profiler;
#endif
protected:

	void CreateConsole();

	void PatchGame();

	void SetupConfigs();

	void CalcFPS(float deltaTime);
#if USE_PROFILER
	void DumpProfilerData();
#endif

	void UpdateCrosshairAndScope();
	void SetScopeTransform(Matrix4& newTransform, bool bIsVisible);

	void StoreRenderTargets();
	void RestoreRenderTargets();

	void CreateTextureAndSurface(UINT Width, UINT Height, DWORD Usage, D3DFORMAT Format, struct IDirect3DSurface9** OutSurface, struct IDirect3DTexture9** OutTexture);

	WeaponHandler weaponHandler;
	InputHandler inputHandler;

	struct FPSTracker
	{
		float timeSinceFPSUpdate = 0.0f;
		int framesSinceFPSUpdate = 0;

		int fps = 0;
	} fpsTracker;

	FILE* consoleOut = nullptr;

	IVR* vr;

	RenderTarget gameRenderTargets[8];

	struct IDirect3DSurface9* uiSurface;
	struct IDirect3DSurface9* crosshairSurface;
	struct IDirect3DSurface9* uiRealSurface;
	struct IDirect3DSurface9* crosshairRealSurface;

	struct IDirect3DSurface9* scopeSurfaces[3];
	struct IDirect3DTexture9* scopeTextures[3];

	ERenderState renderState = ERenderState::UNKNOWN;

	CameraFrustum frustum1;
	CameraFrustum frustum2;

	short realZoom = -1;
	sRect realRect;
	sRect realLoadRect;
	UINT realUIWidth;
	UINT realUIHeight;

	DWORD realAlphaFunc;
	DWORD realAlphaSrc;
	DWORD realAlphaDest;

	bool bShowViewModel = false;

	bool bInVehicle = false;
	bool bHasWeapon = true;

	ERenderState mirrorSource;

	bool bHasShutdown = true;

	bool bWasLoading = false;

	bool bIgnoreNextRoomScaleMovement = false; //For alternative roomscale movement method from LivingFray mod

	//======Configs======//
public:

	BoolProperty* c_ShowConsole = nullptr;
	BoolProperty* c_DrawMirror = nullptr;
	IntProperty* c_MirrorEye = nullptr;
	FloatProperty* c_CrosshairDistance = nullptr;
	FloatProperty* c_CrosshairScale = nullptr;
	FloatProperty* c_MenuOverlayDistance = nullptr;
	FloatProperty* c_UIOverlayDistance = nullptr;
	FloatProperty* c_UIOverlayScale = nullptr;
	FloatProperty* c_MenuOverlayScale = nullptr;
	FloatProperty* c_UIOverlayCurvature = nullptr;
	FloatProperty* c_UIOverlayRenderScale = nullptr;
	BoolProperty* c_ShowCrosshair = nullptr;
	BoolProperty* c_SnapTurn = nullptr;
	FloatProperty* c_SnapTurnAmount = nullptr;
	FloatProperty* c_SmoothTurnAmount = nullptr;
	IntProperty* c_HandRelativeMovement = nullptr;
	FloatProperty* c_HandRelativeOffsetRotation = nullptr;
	FloatProperty* c_HorizontalVehicleTurnAmount = nullptr;
	FloatProperty* c_VerticalVehicleTurnAmount = nullptr;
	BoolProperty* c_OffhandHandFlashlight = nullptr;
	FloatProperty* c_LeftHandFlashlightDistance = nullptr;
	FloatProperty* c_RightHandFlashlightDistance = nullptr;
	BoolProperty* c_EnableWeaponHolsters = nullptr;
	FloatProperty* c_LeftShoulderHolsterActivationDistance = nullptr;
	Vector3Property* c_LeftShoulderHolsterOffset = nullptr;
	FloatProperty* c_RightShoulderHolsterActivationDistance = nullptr;
	Vector3Property* c_RightShoulderHolsterOffset = nullptr;
	Vector3Property* c_ControllerOffset = nullptr;
	Vector3Property* c_ControllerRotation = nullptr;
	FloatProperty* c_ScopeRenderScale = nullptr;
	FloatProperty* c_ScopeScale = nullptr;
	BoolProperty* c_LockScopeRoll = nullptr;
	Vector3Property* c_ScopeOffsetPistol = nullptr;
	Vector3Property* c_ScopeOffsetSniper = nullptr;
	Vector3Property* c_ScopeOffsetRocket = nullptr;
	FloatProperty* c_LeftHandMeleeSwingSpeed = nullptr;
	FloatProperty* c_RightHandMeleeSwingSpeed = nullptr;
	FloatProperty* c_CrouchHeight = nullptr;
	BoolProperty* c_ShowRoomCentre = nullptr;
	BoolProperty* c_ToggleGrip = nullptr;
	FloatProperty* c_TwoHandDistance = nullptr;
	BoolProperty* c_LeftHanded = nullptr;
	FloatProperty* c_SwapHandDistance = nullptr;
	StringProperty* c_d3d9Path = nullptr;
	FloatProperty* c_WeaponSmoothingAmountNoZoom = nullptr;
	FloatProperty* c_WeaponSmoothingAmountOneZoom = nullptr;
	FloatProperty* c_WeaponSmoothingAmountTwoZoom = nullptr;
	FloatProperty* c_TEMPViewportLeft = nullptr;
	FloatProperty* c_TEMPViewportRight = nullptr;
	FloatProperty* c_TEMPViewportTop = nullptr;
	FloatProperty* c_TEMPViewportBottom = nullptr;
	FloatProperty* c_MeleeSwingVelocitySensitivity = nullptr;
	BoolProperty* c_NonstationaryBoundary = nullptr;
	FloatProperty* c_NonstationaryWalkScale = nullptr;
	BoolProperty* c_EnableButtonMelee = nullptr;
	BoolProperty* c_EnableHaptics = nullptr;
	BoolProperty* c_DisableThumbstickMovement = nullptr;
	BoolProperty* c_DisableThumbstickRotation = nullptr;
	FloatProperty* c_PlasmaPistolHapticStrength = nullptr;
	FloatProperty* c_SniperRifleHapticStrength = nullptr;
	FloatProperty* c_PistolHapticStrength = nullptr;
	FloatProperty* c_PlasmaRifleHapticStrength = nullptr;
	FloatProperty* c_ShotgunHapticStrength = nullptr;
	FloatProperty* c_AssaultRifleHapticStrength = nullptr;
	FloatProperty* c_RocketLauncherHapticStrength = nullptr;
	FloatProperty* c_FlamethrowerHapticStrength = nullptr;
	FloatProperty* c_PlasmaCannonHapticStrength = nullptr;
	FloatProperty* c_NeedlerHapticStrength = nullptr;
	FloatProperty* c_FuelRodHapticStrength = nullptr;
	//FloatProperty* c_UnknownHapticStrength = nullptr;
};

