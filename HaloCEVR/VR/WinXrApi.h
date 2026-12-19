#pragma once
#include "WinXrApiUDP.h"
#include "IVR.h"
#include <wtypes.h>
#include <d3d9.h>


class WinXrApi : public IVR
{
public:
	// Start Interface IVR
	void Init();
	void OnGameFinishInit();
	void Shutdown();
	void UpdatePoses();
	void PreDrawFrame(struct Renderer* renderer, float deltaTime);
	void PostDrawFrame(struct Renderer* renderer, float deltaTime);

	void UpdateCameraFrustum(struct CameraFrustum* frustum, int eye);

	int GetViewWidth();
	int GetViewHeight();
	float GetViewWidthStretch() { return 1.0f; }
	float GetViewHeightStretch() { return 1.0f; }
	float GetAspect() { return 1.0f; }
	int GetScopeWidth() { return 800; }
	int GetScopeHeight() { return 600; }
	void Recentre();
	void SetLocationOffset(Vector3 newOffset);
	Vector3 GetLocationOffset();
	void SetYawOffset(float newOffset);
	float GetYawOffset();
	Matrix4 GetHMDTransform(bool bRenderPose = false);
	Matrix4 GetControllerTransform(ControllerRole role, bool bRenderPose = false);
	Matrix4 GetRawControllerTransform(ControllerRole role, bool bRenderPose = false);
	Matrix4 GetControllerBoneTransform(ControllerRole role, int bone, bool bRenderPose = false);
	Vector3 GetControllerVelocity(ControllerRole role, bool bRenderPose = false);
	bool TryGetControllerFacing(ControllerRole role, Vector3& outDirection);
	struct IDirect3DSurface9* GetRenderSurface(int eye);
	struct IDirect3DTexture9* GetRenderTexture(int eye);
	struct IDirect3DSurface9* GetUISurface();
	struct IDirect3DSurface9* GetCrosshairSurface();
	struct IDirect3DSurface9* GetScopeSurface();
	struct IDirect3DTexture9* GetScopeTexture();
	void SetMouseVisibility(bool bIsVisible) {}
	void SetCrosshairTransform(class Matrix4& newTransform);
	void UpdateInputs();
	InputBindingID RegisterBoolInput(std::string set, std::string action);
	InputBindingID RegisterVector2Input(std::string set, std::string action);
	bool GetBoolInput(InputBindingID id);
	bool GetBoolInput(InputBindingID id, bool& bHasChanged);
	Vector2 GetVector2Input(InputBindingID id);
	Vector2 GetMousePos() { return Vector2(0.0f, 0.0f); }
	bool GetMouseDown() { return false; }
	void ShowKeyboard(const std::string& textBuffer);
	bool IsKeyboardVisible();
	void HideKeyboard();
	std::string GetKeyboardInput();
	std::string GetDeviceName();
	void SendHapticVibration(float lControllerStrength, float rControllerStrength);
	float IPDVal;
	float FOVH;
	float FOVV;
	float FOVTotal = 1.0472f;
	Vector4 QuaternionMultiply(const Vector4& q1, const Vector4& q2);
	Vector4 ScaleQuaternionRotation(Vector4 q1, float scale);
	Matrix4 RotationFromDirection(Vector3 direction);
	Vector3 HMDPos;
	Vector3 LHandPos;
	Vector3 RHandPos;
	Vector4 HMDQuat;
	Vector4 LHandQuat;
	Vector4 RHandQuat;
	Vector2 LThumbstick;
	Vector2 RThumbstick;
	bool LTrigger = false;
	bool LGrip = false;
	bool LClick = false;
	bool RTrigger = false;
	bool RGrip = false;
	bool RClick = false;
	bool L_X = false;
	bool L_Y = false;
	bool R_A = false;
	bool R_A_Once = false;
	bool R_B = false;
	bool R_B_Once = false;
	bool L_Menu = false;
	bool R_ThumbDown = false;
	bool R_ThumbUp = false;
	bool L_ThumbDown = false;
	bool L_ThumbUp = false;
	bool UpsideDownHandsFix = false;
	bool NonVRMode = false;
	float NonVRScaleViewAng = 2.0f;
	bool IsImmersiveMode = true;
	bool flipThumbsticks = false;
	bool GetRenderedHeadPose(float orientation[4], float position[3], float& ipd, float& fovX, float& fovY);
	// End Interface IVR
	~WinXrApi();

protected:
	void CreateSharedTarget();

	void CreateTexAndSurface(int index, UINT width, UINT height, DWORD usage, D3DFORMAT format);

	void DrawEye(struct Renderer* renderer, float deltaTime, int eye);

	Vector3 positionOffset;
	float yawOffset;

	HWND hWnd;
	struct IDirect3DDevice9* mirrorDevice = nullptr;

	struct IDirect3DSurface9* uiSurface = nullptr;
	struct IDirect3DTexture9* uiTexture = nullptr;
	struct IDirect3DSurface9* crosshairSurface = nullptr;
	struct IDirect3DTexture9* crosshairTexture = nullptr;
	struct IDirect3DSurface9* scopeSurface = nullptr;
	struct IDirect3DTexture9* scopeTexture = nullptr;
	struct IDirect3DSurface9* eyeSurface_Game[2][2];
	struct IDirect3DSurface9* eyeSurface_VR[2][2];

	struct IDirect3DTexture9* eyeTexture_Game[2][2];
	struct IDirect3DTexture9* eyeTexture_VR[2][2];

	struct Binding
	{
		std::string bindingName;
		int virtualKey = 0;
		bool bHasChanged = false;
		bool bPressed = false;
	};

	Binding bindings[14] = {
		{"Jump", VK_SPACE},
		{"SwitchGrenades", 'G'},
		{"Interact", 'E'},
		{"SwitchWeapons", VK_TAB},
		{"Melee", 'Q'},
		{"Flashlight", 'F'},
		{"Grenade", VK_RBUTTON},
		{"Fire", VK_LBUTTON},
		{"MenuBack", 'P'}, // Intentionally weird binding because we don't override this in the same way and it would conflict
		{"Crouch", VK_LCONTROL},
		{"Zoom", 'Z'},
		{"Reload", 'R'},
		{"EMU_MoveHandSwap", 'H'},
		{"TwoHandGrip", 'I'}
	};

	struct AxisBinding
	{
		int virtualKey = 0;
		int scale = 0;
		int axisId = 0;
	};

	struct Axis2D
	{
		std::string axisName;
		int indexX = 0;
		int indexY = 0;
	};

	float axes1D[4] = {
		0.0f,
		0.0f,
		0.0f,
		0.0f
	};

	Axis2D axes2D[2] =
	{
		{"Move", 0, 1},
		{"Look", 2, 3}
	};

	Matrix3 GetRotationMatrix(Matrix4& matrix)
	{
		return Matrix3(
			matrix[0], matrix[1], matrix[2],
			matrix[4], matrix[5], matrix[6],
			matrix[8], matrix[9], matrix[10]
		);
	}

	InputBindingID inputMoveHandFlat = 0;
	InputBindingID inputMoveHandVert = 0;
	InputBindingID inputMoveHandSwap = 0;
	bool bMoveHand = true;

	float hmdMoveThreshold = 0.3f;
	Vector3 playerCoords;
	Vector3 hmdCenterPos;

	Vector3 lastHMDPos;
	Vector3 lastPlayerCoords;
	Vector3 lastCenterGameCoords;
	int centerUpdateCounter = 0;
	Vector3 hmdVirtualOffset;

	bool pastFirstFrame = false;

	Vector3 mainHandOffset;
	Vector3 mainHandRot;
	bool usingVirtualLocomotion = false;
	bool wasUsingVirtualLocomotion = false;
	bool movingBody = false;

	bool bKeyboardActive = false;
	std::string keyboardBuffer;
	bool keystate[128];

	WinXrApiUDP* udpReader;

	Vector3 prevLHandPos[5];
	Vector3 prevRHandPos[5];
	int lastPosFrame = 0;
	int maxPosBuffer = 1;

	std::string hmdMake;
	std::string hmdModel;

	//The HMD values of the latest packet as WinlatorXR sent them, for direct frames
	float rawHMDQuat[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float rawHMDPos[3] = { 0.0f, 0.0f, 0.0f };
	bool hasRawHMD = false;

	//FOV Horizontal and Vertical values adjustments:
	// FOVH = (fovVarA * xr_FOVH) + fovVarB
	// FOVV = (fovVarC * xr_FOVV) + fovVarD
	float fovVarA = 1.0f;
	float fovVarB = 0.0f;
	float fovVarC = 1.0f;
	float fovVarD = 0.0f;
	float fovVarE = 104.5f;
	float fovVarF = 104.5f;
};

