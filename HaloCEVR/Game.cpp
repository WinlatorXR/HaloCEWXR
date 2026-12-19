#include "WinSock2.h"
#include "Game.h"
#include "Logger.h"
#include "Hooking/Hooks.h"
#include "Helpers/DX9.h"
#include "Helpers/RenderTarget.h"
#include "Helpers/Renderer.h"
#include "Helpers/Camera.h"
#include "Helpers/Menus.h"
#include "Helpers/Objects.h"
#include "Helpers/Maths.h"
#include "Helpers/Cutscene.h"

#ifdef EMULATE_VR
//#include "VR/VREmulator.h"
#else
#include "VR/WinXrApi.h"
#endif
#include "VR/WxrDirect.h"

#if USE_PROFILER
#include <algorithm>
#endif

#include "UI/UIRenderer.h"
#include "Helpers/Version.h"

namespace
{
	bool IsMPPlayerTable()
	{
		PlayerTable& table = Helpers::GetPlayerTable();
		return table.currentSize > 1 || table.count > 1;
	}

	uint16_t GetNetworkServerType()
	{
		// Resolve Halo's network role directly from the retail executable.
		static Offset serverTypeOffset = {
			"RoomScaleServerType",
			0x000000,
			"0f bf 2d ?? ?? ?? ?? e8 ?? ?? ?? ?? 39 1d ?? ?? ?? ?? 75 05",
			0,
			0
		};
		static volatile const uint16_t* serverTypeAddress = nullptr;
		static bool bAttemptedResolution = false;

		if (!bAttemptedResolution)
		{
			bAttemptedResolution = true;
			if (SigScanner::UpdateOffset(serverTypeOffset, false) >= 0)
			{
				serverTypeAddress =
					*reinterpret_cast<volatile const uint16_t**>(serverTypeOffset.Address + 3);
			}
		}

		return serverTypeAddress ? *serverTypeAddress : 0xFFFF;
	}
}

void Game::Init()
{
	Logger::log << "[Game] HaloCEVR initialising..." << std::endl;

#if USE_PROFILER
	profiler.Init();
#endif

	SetupConfigs();

	CreateConsole();

	PatchGame();

	Logger::log << "[Game] Found Game Type: " << Helpers::GetGameTypeString() << std::endl;
	Logger::log << "[Game] Found Game Version: " << Helpers::GetVersionString() << std::endl;

	bIsCustom = std::strcmp("halor", Helpers::GetGameTypeString()) != 0;

#ifdef EMULATE_VR
	//vr = new VREmulator();
#else
	vr = new WinXrApi();

	SetCursorPos(0, 0);
	ShowCursor(FALSE);
#endif

	vr->Init();

	Game::instance.bLeftHanded = Game::instance.c_LeftHanded->Value();
	inputHandler.RegisterInputs();

	backBufferWidth = vr->GetViewWidth();
	backBufferHeight = vr->GetViewHeight();

	bHasShutdown = false;

	Logger::log << "[Game] HaloCEVR initialised" << std::endl;
}

void Game::Shutdown()
{
	//Don't allow shutdown for WinlatorXR
	return;

	if (bHasShutdown)
	{
		return;
	}
	bHasShutdown = true;

	Logger::log << "[Game] HaloCEVR shutting down..." << std::endl;

	vr->Shutdown();

#if USE_PROFILER
	profiler.Shutdown();
#endif

	MH_STATUS hookStatus = MH_DisableHook(MH_ALL_HOOKS);

	if (hookStatus != MH_OK)
	{
		Logger::log << "[Game] Could not remove hooks: " << MH_StatusToString(hookStatus) << std::endl;
	}

	hookStatus = MH_Uninitialize();

	if (hookStatus != MH_OK)
	{
		Logger::log << "[Game] Could not uninitialise MinHook: " << MH_StatusToString(hookStatus) << std::endl;
	}

	if (c_ShowConsole && c_ShowConsole->Value())
	{
		if (consoleOut)
		{
			fclose(consoleOut);
		}
		FreeConsole();
	}
}

void Game::OnInitDirectX()
{
	Logger::log << "[Game] Game has finished DirectX initialisation" << std::endl;

	if (!Helpers::GetDirect3DDevice9())
	{
		Logger::err << "Couldn't get game's direct3d device" << std::endl;
		return;
	}

	HWND window = GetActiveWindow();

	RECT rc;
	GetWindowRect(window, &rc);

	bool fullScreenDisplay = true;

	if (fullScreenDisplay) {
		rc.left -= rc.left;
		rc.top -= rc.top;

		int screenWidth = GetSystemMetrics(SM_CXSCREEN);
		int screenHeight = GetSystemMetrics(SM_CYSCREEN);
		rc.right = screenWidth;
		rc.bottom = screenHeight;
	}

	// Modify window style
	LONG_PTR style = GetWindowLongPtr(window, GWL_STYLE);
	style &= ~(WS_THICKFRAME | WS_BORDER | WS_CAPTION);
	SetWindowLongPtr(window, GWL_STYLE, style);

	// Update window position and size
	SetWindowPos(window, HWND_TOP,
		rc.left, rc.top,
		rc.right - rc.left, rc.bottom - rc.top,
		SWP_FRAMECHANGED);

	SetForegroundWindow(window);

	// Ideally these values would be in a 4:3 ratio, but this causes the mouse position to stop aligning correctly
	overlayWidth = static_cast<UINT>(max(vr->GetViewHeight(), vr->GetViewWidth()) * c_UIOverlayRenderScale->Value());
	if (overlayWidth < 640) { // Clamp low to 640px so user can't degrade/break the config UI 
		overlayWidth = 640;
	}
	overlayHeight = overlayWidth;

	vr->OnGameFinishInit();

	uiSurface = vr->GetUISurface();
	crosshairSurface = vr->GetCrosshairSurface();

	scopeSurfaces[0] = vr->GetScopeSurface();
	scopeTextures[0] = vr->GetScopeTexture();

	D3DSURFACE_DESC desc;
	scopeSurfaces[0]->GetDesc(&desc);

	CreateTextureAndSurface(desc.Width, desc.Height, desc.Usage, desc.Format, &scopeSurfaces[1], &scopeTextures[1]);
	//WinlatorXR get rid of second zoom
	CreateTextureAndSurface(desc.Width, desc.Height, desc.Usage, desc.Format, &scopeSurfaces[2], &scopeTextures[2]);
	//CreateTextureAndSurface(desc.Width / 2, desc.Height / 2, desc.Usage, desc.Format, &scopeSurfaces[2], &scopeTextures[2]);

	uiRenderer = new UIRenderer();

	uiRenderer->Init(Helpers::GetDirect3DDevice9());

	settingsMenu = new SettingsMenu();

	//!!! WinlatorXR specific code change !!!
	//settingsMenu->CreateMenus();
}

void Game::PreDrawFrame(struct Renderer* renderer, float deltaTime)
{
	VR_PROFILE_SCOPE(Game_PreDrawFrame);

	FovShare = WxrDirect::FovShare();

	lastDeltaTime = deltaTime;

	renderState = ERenderState::UNKNOWN;

	bool bIsLoading = Helpers::IsCampaignLoading();

	if (bWasLoading && !bIsLoading)
	{
		bNeedsRecentre = true;
	}
	bWasLoading = bIsLoading;

	//CalcFPS(deltaTime);

	//WinlatorXR change
	vr->SetMouseVisibility(false); //Helpers::IsMouseVisible());
	vr->UpdatePoses();

	UpdateCrosshairAndScope();

	StoreRenderTargets();

	sRect* window = Helpers::GetWindowRect();
	window->top = 0;
	window->left = 0;
	window->right = vr->GetViewWidth();
	window->bottom = vr->GetViewHeight();

	VR_PROFILE_START(Game_PreDrawFrame_ClearSurfaces);
	// Clear UI surfaces
	IDirect3DSurface9* currentSurface = nullptr;
	Helpers::GetDirect3DDevice9()->GetRenderTarget(0, &currentSurface);
	Helpers::GetDirect3DDevice9()->SetRenderTarget(0, uiSurface);
	Helpers::GetDirect3DDevice9()->Clear(0, NULL, D3DCLEAR_TARGET, D3DCOLOR_ARGB(0, 0, 0, 0), 1.0f, 0);
	Helpers::GetDirect3DDevice9()->SetRenderTarget(0, crosshairSurface);
	Helpers::GetDirect3DDevice9()->Clear(0, NULL, D3DCLEAR_TARGET, D3DCOLOR_ARGB(0, 0, 0, 0), 1.0f, 0);
	Helpers::GetDirect3DDevice9()->SetRenderTarget(0, scopeSurfaces[0]);
	Helpers::GetDirect3DDevice9()->Clear(0, NULL, D3DCLEAR_TARGET, D3DCOLOR_ARGB(255, 0, 0, 0), 1.0f, 0);
	Helpers::GetDirect3DDevice9()->SetRenderTarget(0, currentSurface);
	currentSurface->Release();
	VR_PROFILE_STOP(Game_PreDrawFrame_ClearSurfaces);

	frustum1 = renderer->frustum;
	frustum2 = renderer->frustum2;

	if (bNeedsRecentre)
	{
		bNeedsRecentre = false;
		vr->Recentre();
	}

	UnitDynamicObject* Player = static_cast<UnitDynamicObject*>(Helpers::GetLocalPlayer());
	if (Player)
	{
		bool bNewShowViewModel = Player->parent.id != 0xffff;

		if (bNewShowViewModel != bShowViewModel)
		{
			// Self modifying code is the best code
			Hooks::P_KeepViewModelVisible(bNewShowViewModel);

			bShowViewModel = bNewShowViewModel;
		}
		bInVehicle = bNewShowViewModel;
		bHasWeapon = Player->weapon.id != 0xffff;
	}

	if (c_ShowRoomCentre->Value())
	{
		VR_PROFILE_SCOPE(Game_PreDrawFrame_DrawRoomCentre);

		Vector3 position = Helpers::GetCamera().position;
		position.z -= 0.62f;
		Vector3 upVector(0.0f, 0.0f, 1.0f);
		Vector3 forwardVector(1.0f, 0.0f, 0.0f);

		inGameRenderer.DrawPolygon(position, upVector, forwardVector, 8, MetresToWorld(0.25f), D3DCOLOR_ARGB(50, 85, 250, 239), false);

	}

#if 0
	// Debug draw controller position (why, oh why, does steamvr make getting a consistent controller position/orientation so hard?)
	Matrix4 controller = vr->GetControllerTransform(ControllerRole::Right);

	Matrix3 handRotation3;

	for (int i = 0; i < 3; i++)
	{
		handRotation3.setColumn(i, &controller.get()[i * 4]);
	}

	Vector3 worldPos = Helpers::GetCamera().position;

	inGameRenderer.DrawCoordinate(controller * Vector3(0.0f, 0.0f, 0.0f) * MetresToWorld(1.0f) + worldPos, handRotation3, 0.05f, false);

	for (int i = 0; i < 31; i++)
	{
		Matrix4 bone = vr->GetControllerBoneTransform(ControllerRole::Right, i);

		for (int i = 0; i < 3; i++)
		{
			handRotation3.setColumn(i, &bone.get()[i * 4]);
		}

		inGameRenderer.DrawCoordinate(bone * Vector3(0.0f, 0.0f, 0.0f) * MetresToWorld(1.0f) + worldPos, handRotation3, i == 1 ? 0.05f : 0.005f, false);
	}

	controller = vr->GetControllerTransform(ControllerRole::Right);

	for (int i = 0; i < 3; i++)
	{
		handRotation3.setColumn(i, &controller.get()[i * 4]);
	}

	inGameRenderer.DrawCoordinate(controller * Vector3(0.0f, 0.0f, 0.0f) * MetresToWorld(1.0f) + worldPos, handRotation3, 0.05f, false);
#endif

	vr->PreDrawFrame(renderer, deltaTime);
}

void Game::PreDrawEye(Renderer* renderer, float deltaTime, int eye)
{
	VR_PROFILE_SCOPE(Game_PreDrawEye);

	renderState = eye == 0 ? ERenderState::LEFT_EYE : ERenderState::RIGHT_EYE;

	renderer->frustum = frustum1;
	renderer->frustum2 = frustum2;

	vr->UpdateCameraFrustum(&renderer->frustum, eye);
	vr->UpdateCameraFrustum(&renderer->frustum2, eye);

	//Stereo SBS only: each eye renders into a half-width surface, so both window viewport rects
	//have to be eye-sized. The game derives the projection aspect from WindowViewport itself
	//(SetCameraMatrices reads left/right/top/bottom), so the fov angle must NOT be touched here -
	//it is an angle in radians (FOVTotal from fov.txt). An earlier revision overwrote it with
	//eyeWidth/eyeHeight, an aspect ratio, which is what collapsed the Stereo FOV.
	//Both frustums need the rect - overriding only one is the easy mistake here
	if (bEnableSBSRendering)
	{
		short eyeWidth = static_cast<short>(GetEyeViewWidth());
		short eyeHeight = static_cast<short>(GetEyeViewHeight());

		sRect& window = renderer->frustum.WindowViewport;
		window.top = 0;
		window.left = 0;
		window.right = eyeWidth;
		window.bottom = eyeHeight;

		sRect& window2 = renderer->frustum2.WindowViewport;
		window2.top = 0;
		window2.left = 0;
		window2.right = eyeWidth;
		window2.bottom = eyeHeight;
	}

	RenderTarget* primaryRenderTarget = Helpers::GetRenderTargets();

	primaryRenderTarget[0].renderSurface = vr->GetRenderSurface(eye);
	primaryRenderTarget[0].renderTexture = vr->GetRenderTexture(eye);
	primaryRenderTarget[0].width = GetEyeViewWidth();
	primaryRenderTarget[0].height = GetEyeViewHeight();

	inGameRenderer.ExtractMatrices(renderer);
}


void Game::PostDrawEye(struct Renderer* renderer, float deltaTime, int eye)
{
	VR_PROFILE_SCOPE(Game_PostDrawEye);

	if (Helpers::IsLoading() || Helpers::IsCampaignLoading())
	{
		Helpers::GetDirect3DDevice9()->Clear(0, NULL, D3DCLEAR_TARGET, D3DCOLOR_ARGB(0, 0, 0, 0), 1.0f, 0);
	}

	// !!! WinlatorXR specific code change !!!
	//inGameRenderer.OpenXRFrameID = Game::instance.OpenXRFrameID;

	//Stereo SBS is a single frame, not an alternating-eye sequence, so the eye marker stays 0
	//even if the AER toggle happens to be flipped on
	if (bEnableSBSRendering) {
		RenderEyeValue = 0;
	}
	else if (bEnableAltEyeRendering) {
		if (bAltEyeRender) {
			//inGameRenderer.RenderEyeValue = 255;
			//Game::instance.
			RenderEyeValue = 255;
		}
		else {
			//inGameRenderer.RenderEyeValue = 128;
			//Game::instance.
			RenderEyeValue = 0;
		}
	}
	else {
		//inGameRenderer.RenderEyeValue = 0;
		//Game::instance.
		RenderEyeValue = 0;
	}

	inGameRenderer.Render(Helpers::GetDirect3DDevice9());
}

bool Game::PreDrawScope(Renderer* renderer, float deltaTime)
{
	VR_PROFILE_SCOPE(Game_PreDrawScope);

	bScopeRenderedThisFrame = false;

	UnitDynamicObject* player = static_cast<UnitDynamicObject*>(Helpers::GetLocalPlayer());

	if (!player || player->zoom == -1)
	{
		return false;
	}

	renderState = ERenderState::SCOPE;

	renderer->frustum = frustum1;
	renderer->frustum2 = frustum2;

	Vector3 aimPos, aimDir, upDir;

	weaponHandler.GetWorldWeaponAim(aimPos, aimDir, upDir);

	if (!Game::instance.c_LockScopeRoll->Value())
	{
		upDir = Vector3(0.0f, 0.0f, 1.0f);
		upDir = aimDir.cross(upDir);
		upDir = upDir.cross(aimDir);
	}

	renderer->frustum.position = aimPos;
	renderer->frustum2.position = aimPos;
	renderer->frustum.facingDirection = aimDir;
	renderer->frustum2.facingDirection = aimDir;
	renderer->frustum.upDirection = upDir;
	renderer->frustum2.upDirection = upDir;

	//Stereo SBS only: the scope is rendered once and composited into both halves of the SBS frame,
	//so its render target and viewports are sized to the half-width eye rather than the full
	//800x600. The scope itself stays monoscopic in both eyes, which costs perspective accuracy
	//but saves the entire scope render pass
	const bool bSbsScope = bEnableSBSRendering;

	const int scopeW = bSbsScope ? (int)GetEyeViewWidth() : vr->GetScopeWidth();
	const int scopeH = bSbsScope ? (int)GetEyeViewHeight() : vr->GetScopeHeight();

	RenderTarget* primaryRenderTarget = Helpers::GetRenderTargets();

	primaryRenderTarget[0].renderSurface = scopeSurfaces[0];
	primaryRenderTarget[0].renderTexture = scopeTextures[0];
	primaryRenderTarget[0].width = scopeW;
	primaryRenderTarget[0].height = scopeH;
	primaryRenderTarget[1].renderSurface = scopeSurfaces[1];
	primaryRenderTarget[1].renderTexture = scopeTextures[1];
	primaryRenderTarget[1].width = scopeW;
	primaryRenderTarget[1].height = scopeH;
	primaryRenderTarget[2].renderSurface = scopeSurfaces[2];
	primaryRenderTarget[2].renderTexture = scopeTextures[2];
	primaryRenderTarget[2].width = scopeW;
	primaryRenderTarget[2].height = scopeH;


	sRect* windowMain = Helpers::GetWindowRect();
	windowMain->top = 0;
	windowMain->left = 0;
	windowMain->right = scopeW;
	windowMain->bottom = scopeH;

	{
		sRect& window = renderer->frustum.WindowViewport;
		window.top = 0;
		window.left = 0;
		window.right = scopeW;
		window.bottom = scopeH;

		sRect& window2 = renderer->frustum2.WindowViewport;
		window2.top = 0;
		window2.left = 0;
		window2.right = scopeW;
		window2.bottom = scopeH;
	}

	bScopeRenderedThisFrame = true;

	return true;
}

void Game::PostDrawScope(Renderer* renderer, float deltaTime)
{
	VR_PROFILE_SCOPE(Game_PostDrawScope);

	RestoreRenderTargets();

	//Stereo SBS only: the mask has to be cut to the half-width eye size, not the full 800x600,
	//or the circle overflows the scope surface and the composite is wrong
	const bool bSbsScope = bEnableSBSRendering;

	const int scopeW = bSbsScope ? (int)GetEyeViewWidth() : vr->GetScopeWidth();
	const int scopeH = bSbsScope ? (int)GetEyeViewHeight() : vr->GetScopeHeight();

	Vector2 innerSize = Vector2(0.0f, 0.0f);
	Vector2 size = Vector2(static_cast<float>(scopeW), static_cast<float>(scopeH));
	Vector2 centre = size / 2;
	int sides = 32;
	float radius = size.y * 0.25f;
	D3DCOLOR color = D3DCOLOR_ARGB(255, 0, 0, 0);

	scopeRenderer.ExtractMatrices(renderer);

	//Sniper scope is a rounded square, so we need to separate the quadrants and change the radius
	/*if (weaponHandler.IsSniperScope())
	{
		radius = size.y * 0.03125f;
		const float scopeWidth = 0.605f * size.x - radius * 2.0f;
		const float scopeHeight = 0.505f * size.y - radius * 2.0f;
		innerSize = Vector2(scopeWidth, scopeHeight);
	}*/

	scopeRenderer.DrawInvertedShape2D(centre, innerSize, size, sides, radius, color);

	scopeRenderer.Render(Helpers::GetDirect3DDevice9());
	scopeRenderer.PostRender();

	//DIAGNOSTIC: which surface actually receives the scope composite. scopeSurfaces[0] is the
	//fork's bookkeeping target, but PreDrawScope never binds it via SetRenderTarget, so this
	//reports where the mask really lands. Read this line on the first zoom in Stereo
	if (bEnableSBSRendering)
	{
		IDirect3DSurface9* boundSurface = nullptr;
		Helpers::GetDirect3DDevice9()->GetRenderTarget(0, &boundSurface);

		D3DSURFACE_DESC boundDesc = {};
		if (boundSurface)
		{
			boundSurface->GetDesc(&boundDesc);
		}

		D3DSURFACE_DESC scopeDesc = {};
		scopeSurfaces[0]->GetDesc(&scopeDesc);

		Logger::log << "[ScopeSBS] target " << scopeW << "x" << scopeH
			<< " | scopeSurface0=" << scopeDesc.Width << "x" << scopeDesc.Height
			<< " | boundRT0=" << boundDesc.Width << "x" << boundDesc.Height
			<< " | boundIsScopeSurface0=" << (boundSurface == scopeSurfaces[0] ? "YES" : "no")
			<< std::endl;

		if (boundSurface)
		{
			boundSurface->Release();
		}
	}

}

void Game::PreDrawMirror(struct Renderer* renderer, float deltaTime)
{
	VR_PROFILE_SCOPE(Game_PreDrawMirror);

	renderState = ERenderState::GAME;

	renderer->frustum = frustum1;
	renderer->frustum2 = frustum2;

	RestoreRenderTargets();

	sRect* windowMain = Helpers::GetWindowRect();
	windowMain->top = 0;
	windowMain->left = 0;
	windowMain->right = Helpers::GetRenderTargets()[0].width;
	windowMain->bottom = Helpers::GetRenderTargets()[0].height;

	inGameRenderer.ExtractMatrices(renderer);
}

void Game::PostDrawMirror(struct Renderer* renderer, float deltaTime)
{
	VR_PROFILE_SCOPE(Game_PostDrawMirror);

	// Do something here to copy the image into the backbuffer correctly

	inGameRenderer.ClearRenderTargets();
	inGameRenderer.Render(Helpers::GetDirect3DDevice9());
}

void Game::PostDrawFrame(struct Renderer* renderer, float deltaTime)
{
	VR_PROFILE_START(Game_PostDrawFrame);

	RestoreRenderTargets();
	vr->PostDrawFrame(renderer, deltaTime);
	inGameRenderer.PostRender();

	sRect* windowMain = Helpers::GetWindowRect();
	windowMain->top = 0;
	windowMain->left = 0;
	windowMain->right = Helpers::GetRenderTargets()[0].width;
	windowMain->bottom = Helpers::GetRenderTargets()[0].height;

	if (c_DrawMirror->Value() && mirrorSource != ERenderState::GAME)
	{
		VR_PROFILE_SCOPE(Game_PostDrawFrame_Mirror);

		int sWidth = vr->GetViewWidth();
		int sHeight = vr->GetViewHeight();

		float sourceAspect = static_cast<float>(sWidth) / static_cast<float>(sHeight);

		int dWidth = Helpers::GetRenderTargets()[0].width;
		int dHeight = Helpers::GetRenderTargets()[0].height;

		IDirect3DSurface9* currentSurface = nullptr;
		Helpers::GetDirect3DDevice9()->GetRenderTarget(0, &currentSurface);
		Helpers::GetDirect3DDevice9()->SetRenderTarget(0, Helpers::GetRenderTargets()[0].renderSurface);
		Helpers::GetDirect3DDevice9()->Clear(0, NULL, D3DCLEAR_TARGET, D3DCOLOR_ARGB(0, 0, 0, 0), 1.0f, 0);
		Helpers::GetDirect3DDevice9()->SetRenderTarget(0, currentSurface);
		currentSurface->Release();

		if (bEnableSBSRendering)
		{
			//Each eye surface is exactly half the backbuffer wide and the full height, so the
			//two dest rects tile the backbuffer exactly. No aspect letterboxing is needed and
			//none is wanted: the halves are the right size whatever container ratio was picked.
			//Both blits carry the same frame ID, since the red pixel is written per eye pass
			//from one OpenXRFrameID read in PreDrawFrame
			RECT leftRect{};
			leftRect.left = 0;
			leftRect.top = 0;
			leftRect.right = dWidth / 2;
			leftRect.bottom = dHeight;

			RECT rightRect{};
			rightRect.left = dWidth / 2;
			rightRect.top = 0;
			rightRect.right = dWidth;
			rightRect.bottom = dHeight;

			Helpers::GetDirect3DDevice9()->StretchRect(vr->GetRenderSurface(0), nullptr, Helpers::GetRenderTargets()[0].renderSurface, &leftRect, D3DTEXF_LINEAR);
			Helpers::GetDirect3DDevice9()->StretchRect(vr->GetRenderSurface(1), nullptr, Helpers::GetRenderTargets()[0].renderSurface, &rightRect, D3DTEXF_LINEAR);

			//Stereo SBS only: composite the scope over both halves. The scope was rendered once
			//into scopeSurfaces[0] at half-width, so this is two 1:1 blits of an already-rendered
			//surface rather than a second scope pass - the monoscopic cost is the perspective
			//error of showing the same zoom to both eyes, not any extra geometry or fill work.
			//Gated on bScopeRenderedThisFrame because scopeSurfaces[0] is cleared to opaque black
			//every frame, so blitting it while not zoomed would black out the screen
			if (bScopeRenderedThisFrame)
			{
				Helpers::GetDirect3DDevice9()->StretchRect(scopeSurfaces[0], nullptr, Helpers::GetRenderTargets()[0].renderSurface, &leftRect, D3DTEXF_NONE);
				Helpers::GetDirect3DDevice9()->StretchRect(scopeSurfaces[0], nullptr, Helpers::GetRenderTargets()[0].renderSurface, &rightRect, D3DTEXF_NONE);

				//Stereo SBS only: the two scope blits just covered the 10x10 frame-sync red pixel
				//that InGameRenderer draws at each eye's top-left, and the runtime reads the frame
				//ID out of that corner. Re-copy both corners from the eye surfaces to put them
				//back. D3DTEXF_NONE matters here - a filtered blit would interpolate the encoded
				//frame ID bytes and the corner sample would come back as noise. Only done while
				//zoomed, since that is the only case the scope blit destroys them
				RECT redPixelSrc{};
				redPixelSrc.left = 0;
				redPixelSrc.top = 0;
				redPixelSrc.right = 10;
				redPixelSrc.bottom = 10;

				RECT redPixelLeft{};
				redPixelLeft.left = 0;
				redPixelLeft.top = 0;
				redPixelLeft.right = 10;
				redPixelLeft.bottom = 10;

				RECT redPixelRight{};
				redPixelRight.left = dWidth / 2;
				redPixelRight.top = 0;
				redPixelRight.right = dWidth / 2 + 10;
				redPixelRight.bottom = 10;

				Helpers::GetDirect3DDevice9()->StretchRect(vr->GetRenderSurface(0), &redPixelSrc, Helpers::GetRenderTargets()[0].renderSurface, &redPixelLeft, D3DTEXF_NONE);
				Helpers::GetDirect3DDevice9()->StretchRect(vr->GetRenderSurface(1), &redPixelSrc, Helpers::GetRenderTargets()[0].renderSurface, &redPixelRight, D3DTEXF_NONE);
			}
		}
		else
		{
			//Remove the black borders for WinlatorXR
			int trueWidth = sWidth; //640
			int trueHeight = sHeight; //480

			float destAspect = static_cast<float>(trueWidth) / static_cast<float>(trueHeight);

			RECT destRect{};

			if (sourceAspect > destAspect)
			{
				destRect.left = 0;
				destRect.right = dWidth;

				float scale = destAspect / sourceAspect;

				int scaledSize = static_cast<int>(0.5f * (1.0f - scale) * dHeight);

				destRect.top = scaledSize;
				destRect.bottom = dHeight - scaledSize;
			}
			else
			{
				destRect.top = 0;
				destRect.bottom = dHeight;

				float scale = sourceAspect / destAspect;

				int scaledSize = static_cast<int>(0.5f * (1.0f - scale) * dWidth);

				destRect.left = scaledSize;
				destRect.right = dWidth - scaledSize;
			}


			int eye = 0; //mirrorSource == ERenderState::LEFT_EYE ? 0 : 1;

			if (bAltEyeRender) {
				eye = 1;
			}
			else {
				eye = 0;
			}

			Helpers::GetDirect3DDevice9()->StretchRect(vr->GetRenderSurface(eye), nullptr, Helpers::GetRenderTargets()[0].renderSurface, &destRect, D3DTEXF_LINEAR);
		}

		//WinlatorXR direct frames: the window picture just finished above goes to the headset as
		//it is, with the head pose it was rendered from. Taking it from the window keeps the HUD,
		//scope and SBS layout exactly as they are shown without direct frames. Nothing happens
		//here when WinlatorXR can't take direct frames, and the window is shown as before
		WxrDirect::Pose pose;
		float verticalFov = 0.0f;
		if (vr->GetRenderedHeadPose(pose.orientation, pose.position, pose.ipd, verticalFov))
		{
			IDirect3DDevice9* device = Helpers::GetDirect3DDevice9();
			IDirect3DSurface9* window = Helpers::GetRenderTargets()[0].renderSurface;
			const int width = Helpers::GetRenderTargets()[0].width;
			const int height = Helpers::GetRenderTargets()[0].height;

			//The headset has to be told the FOV each image was really rendered with, or it is shown
			//stretched. The camera gets a vertical angle and the horizontal one follows from the
			//shape of the eye image (half the window in SBS)
			const float eyeWidth = static_cast<float>(bEnableSBSRendering ? width / 2 : width);
			const float toDegrees = 180.0f / 3.14159265f;
			pose.fovY = verticalFov * toDegrees;
			pose.fovX = 2.0f * atanf(tanf(verticalFov / 2.0f) * eyeWidth / static_cast<float>(height)) * toDegrees;

			//A change of mode starts direct frames again, or an eye the new mode no longer sends
			//(the right one, going back to mono) would keep showing its last image
			static int lastDirectMode = -1;
			const int directMode = bEnableSBSRendering ? 2 : (bEnableAltEyeRendering ? 1 : 0);
			if (lastDirectMode != -1 && directMode != lastDirectMode)
			{
				WxrDirect::Shutdown();
			}
			lastDirectMode = directMode;

			if (bEnableSBSRendering)
			{
				const int leftHalf[4] = { 0, 0, width / 2, height };
				const int rightHalf[4] = { width / 2, 0, width - width / 2, height };
				WxrDirect::SubmitEye(device, 0, window, leftHalf, pose);
				WxrDirect::SubmitEye(device, 1, window, rightHalf, pose);
			}
			else if (bEnableAltEyeRendering)
			{
				//AER: only the eye drawn this frame; the other keeps its last image. Once the headset
				//takes direct frames AER goes off (it left one eye frozen there), from the next frame
				WxrDirect::SubmitEye(device, bAltEyeRender ? 1 : 0, window, nullptr, pose);
				if (WxrDirect::IsShowing())
				{
					bEnableAltEyeRendering = false;
				}
			}
			else
			{
				//Mono: one middle view, shown to both eyes
				pose.ipd = 0.0f;
				WxrDirect::SubmitEye(device, 0, window, nullptr, pose);
			}
			WxrDirect::Present();
		}
	}

	if (bEnableAltEyeRendering) {
		if (bAltEyeRender)
		{
			bAltEyeRender = false;
		}
		else {
			bAltEyeRender = true;
		}
	}
	else {
		bAltEyeRender = false;
	}

	VR_PROFILE_STOP(Game_PostDrawFrame);

#if USE_PROFILER
	profiler.NewFrame();
#endif
}

bool Game::PreDrawHUD()
{
	VR_PROFILE_SCOPE(Game_PreDrawHUD);

	// Only render UI once per frame
	if (GetRenderState() != ERenderState::LEFT_EYE && GetRenderState() != ERenderState::RIGHT_EYE)
	{
		// Remove zoom effect from game view
		if (GetRenderState() == ERenderState::GAME)
		{
			short* zoom = &Helpers::GetInputData().zoomLevel;
			realZoom = *zoom;
			*zoom = -1;
		}

		// ...but try to avoid breaking the game view (for now at least)
		return GetRenderState() == ERenderState::GAME || GetRenderState() == ERenderState::SCOPE;
	}

	short* zoom = &Helpers::GetInputData().zoomLevel;
	realZoom = *zoom;
	*zoom = -1;

	Helpers::GetDirect3DDevice9()->GetRenderTarget(0, &uiRealSurface);
	Helpers::GetDirect3DDevice9()->SetRenderTarget(0, uiSurface);
	uiRealSurface = Helpers::GetRenderTargets()[1].renderSurface;
	Helpers::GetRenderTargets()[1].renderSurface = uiSurface;
	realUIWidth = Helpers::GetRenderTargets()[1].width;
	realUIHeight = Helpers::GetRenderTargets()[1].height;
	Helpers::GetRenderTargets()[1].width = overlayWidth;
	Helpers::GetRenderTargets()[1].height = overlayHeight;

	sRect* windowMain = Helpers::GetCurrentRect();
	realRect = *windowMain;

	windowMain->top = 0;
	windowMain->left = 0;
	windowMain->right = overlayWidth;
	windowMain->bottom = overlayHeight;

	return true;
}

void Game::PostDrawHUD()
{
	VR_PROFILE_SCOPE(Game_PostDrawHUD);

	// Only render UI once per frame
	if (GetRenderState() != ERenderState::LEFT_EYE && GetRenderState() != ERenderState::RIGHT_EYE)
	{
		// Remove zoom effect from game view
		if (GetRenderState() == ERenderState::GAME)
		{
			short* zoom = &Helpers::GetInputData().zoomLevel;
			*zoom = realZoom;
		}

		return;
	}

	short* zoom = &Helpers::GetInputData().zoomLevel;
	*zoom = realZoom;

	sRect* windowMain = Helpers::GetCurrentRect();
	*windowMain = realRect;

	Helpers::GetRenderTargets()[1].width = realUIWidth;
	Helpers::GetRenderTargets()[1].height = realUIHeight;

	Helpers::GetRenderTargets()[1].renderSurface = uiRealSurface;
	Helpers::GetDirect3DDevice9()->SetRenderTarget(0, uiRealSurface);

}

bool Game::PreDrawMenu()
{
	VR_PROFILE_SCOPE(Game_PreDrawMenu);

	// Only render UI once per frame
	if (GetRenderState() != ERenderState::LEFT_EYE && GetRenderState() != ERenderState::RIGHT_EYE)
	{
		// ...but try to avoid breaking the game view (for now at least)
		return GetRenderState() == ERenderState::GAME;
	}

	Helpers::GetDirect3DDevice9()->GetRenderTarget(0, &uiRealSurface);
	Helpers::GetDirect3DDevice9()->SetRenderTarget(0, uiSurface);
	uiRealSurface = Helpers::GetRenderTargets()[1].renderSurface;
	Helpers::GetRenderTargets()[1].renderSurface = uiSurface;

	return true;
}

void Game::PostDrawMenu()
{
	VR_PROFILE_SCOPE(Game_PostDrawMenu);

	// Only render UI once per frame
	if (GetRenderState() != ERenderState::LEFT_EYE && GetRenderState() != ERenderState::RIGHT_EYE)
	{
		return;
	}

	if (Helpers::IsMouseVisible())
	{
		uiRenderer->Render();
	}

	Helpers::GetRenderTargets()[1].renderSurface = uiRealSurface;
	Helpers::GetDirect3DDevice9()->SetRenderTarget(0, uiRealSurface);

	if (Helpers::IsMouseVisible()) {
		HWND window = GetActiveWindow();

		RECT rc;
		GetWindowRect(window, &rc);

		bool fullScreenDisplay = true;

		if (fullScreenDisplay) {
			rc.left -= rc.left;
			rc.top -= rc.top;

			int screenWidth = GetSystemMetrics(SM_CXSCREEN);
			int screenHeight = GetSystemMetrics(SM_CYSCREEN);
			rc.right = screenWidth;
			rc.bottom = screenHeight;
		}

		// Modify window style
		LONG_PTR style = GetWindowLongPtr(window, GWL_STYLE);
		style &= ~(WS_THICKFRAME | WS_BORDER | WS_CAPTION);
		SetWindowLongPtr(window, GWL_STYLE, style);

		// Update window position and size
		SetWindowPos(window, HWND_TOP,
			rc.left, rc.top,
			rc.right - rc.left, rc.bottom - rc.top,
			SWP_FRAMECHANGED);
	}
}

D3DVIEWPORT9 currentViewport;
bool Game::PreDrawLoading(int param1, struct Renderer* renderer)
{
	VR_PROFILE_SCOPE(Game_PreDrawLoading);

	// Only render UI once per frame
	if (GetRenderState() != ERenderState::LEFT_EYE && GetRenderState() != ERenderState::RIGHT_EYE)
	{
		// ...but try to avoid breaking the game view (for now at least)
		return GetRenderState() == ERenderState::GAME;
	}

	uiRealSurface = Helpers::GetRenderTargets()[1].renderSurface;
	Helpers::GetRenderTargets()[1].renderSurface = uiSurface;

	return true;
}

void Game::PostDrawLoading(int param1, struct Renderer* renderer)
{
	VR_PROFILE_SCOPE(Game_PostDrawLoading);

	// Only render UI once per frame
	if (GetRenderState() != ERenderState::LEFT_EYE && GetRenderState() != ERenderState::RIGHT_EYE)
	{
		return;
	}

	Helpers::GetRenderTargets()[1].renderSurface = uiRealSurface;
}

bool Game::PreDrawCrosshair(short* anchorLocation)
{
	VR_PROFILE_SCOPE(Game_PreDrawCrosshair);

	// Draw things normally for the scope
	if (GetRenderState() == ERenderState::SCOPE)
	{
		return true;
	}

	crosshairRealSurface = Helpers::GetRenderTargets()[1].renderSurface;
	if (anchorLocation && *anchorLocation == 4) // Centre = 4
	{
		if (realZoom != -1)
		{
			return false;
		}
		Helpers::GetRenderTargets()[1].renderSurface = crosshairSurface;
		Helpers::GetDirect3DDevice9()->SetRenderTarget(0, crosshairSurface);
	}

	return true;
}

void Game::PostDrawCrosshair()
{
	VR_PROFILE_SCOPE(Game_PostDrawCrosshair);

	// Draw things normally for the scope
	if (GetRenderState() == ERenderState::SCOPE)
	{
		return;
	}

	Helpers::GetRenderTargets()[1].renderSurface = crosshairRealSurface;
	Helpers::GetDirect3DDevice9()->SetRenderTarget(0, crosshairRealSurface);
}

void Game::PreDrawImage(void* param1, void* param2)
{
	VR_PROFILE_SCOPE(Game_PreDrawImage);

	Helpers::GetDirect3DDevice9()->GetRenderState(D3DRS_ALPHAFUNC, &realAlphaFunc);
	Helpers::GetDirect3DDevice9()->GetRenderState(D3DRS_SRCBLENDALPHA, &realAlphaSrc);
	Helpers::GetDirect3DDevice9()->GetRenderState(D3DRS_DESTBLENDALPHA, &realAlphaDest);

	//Logger::log << realAlphaFunc << ", " << realAlphaSrc << ", " << realAlphaDest << std::endl;

	Helpers::GetDirect3DDevice9()->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	Helpers::GetDirect3DDevice9()->SetRenderState(D3DRS_ALPHAFUNC, D3DBLENDOP_ADD);
	Helpers::GetDirect3DDevice9()->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_SRCALPHA);
	Helpers::GetDirect3DDevice9()->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_INVSRCALPHA);
}

void Game::PostDrawImage(void* param1, void* param2)
{
	VR_PROFILE_SCOPE(Game_PostDrawImage);

	DWORD tmp1, tmp2, tmp3;

	Helpers::GetDirect3DDevice9()->GetRenderState(D3DRS_ALPHAFUNC, &tmp1);
	Helpers::GetDirect3DDevice9()->GetRenderState(D3DRS_SRCBLENDALPHA, &tmp2);
	Helpers::GetDirect3DDevice9()->GetRenderState(D3DRS_DESTBLENDALPHA, &tmp3);

	//Logger::log << tmp1 << ", " << tmp2 << ", " << tmp3 << std::endl;

	Helpers::GetDirect3DDevice9()->SetRenderState(D3DRS_ALPHAFUNC, realAlphaFunc);
	Helpers::GetDirect3DDevice9()->SetRenderState(D3DRS_SRCBLENDALPHA, realAlphaSrc);
	Helpers::GetDirect3DDevice9()->SetRenderState(D3DRS_DESTBLENDALPHA, realAlphaDest);
}

void Game::UpdateViewModel(HaloID& id, Vector3* pos, Vector3* facing, Vector3* up, TransformQuat* BoneTransforms, Transform* OutBoneTransforms)
{
	VR_PROFILE_SCOPE(Game_UpdateViewModel);
	weaponHandler.UpdateViewModel(id, pos, facing, up, BoneTransforms, OutBoneTransforms);

	//Based on code by TheKrisSodroski
	if (Game::instance.bIsReloading || !Game::instance.bIsFiring) {
		vr->SendHapticVibration(0.0f, 0.0f);
	}

	if (Game::instance.bIsFiring)
	{
		weaponHandler.HandlePlasmaPistolCharge();
	}

}

void Game::PreFireWeapon(HaloID& weaponID, short param2)
{
	VR_PROFILE_SCOPE(Game_PreFireWeapon);
	weaponHandler.PreFireWeapon(weaponID, param2);
}

void Game::PostFireWeapon(HaloID& weaponID, short param2)
{
	VR_PROFILE_SCOPE(Game_PostFireWeapon);
	weaponHandler.PostFireWeapon(weaponID, param2);
}

void Game::PreThrowGrenade(HaloID& playerID)
{
	VR_PROFILE_SCOPE(Game_PreThrowGrenade);
	weaponHandler.PreThrowGrenade(playerID);
}

void Game::PostThrowGrenade(HaloID& playerID)
{
	VR_PROFILE_SCOPE(Game_PostThrowGrenade);
	weaponHandler.PostThrowGrenade(playerID);
}

void Game::UpdateInputs()
{
	VR_PROFILE_SCOPE(Game_UpdateInputs);
	inputHandler.UpdateInputs(bInVehicle);

	UpdateAltRoomscaleMode();

#if USE_PROFILER
	static bool bWasPressed = false;

	bool bPressed = GetAsyncKeyState(VK_F5) & 0x8000;

	if (bPressed && !bWasPressed)
	{
		DumpProfilerData();
	}

	bWasPressed = bPressed;
#endif
}

void Game::CalculateSmoothedInput()
{
	VR_PROFILE_SCOPE(Game_CalculateSmoothedInput);
	inputHandler.CalculateSmoothedInput();
}

void Game::UpdateAltRoomscaleMode()
{
	//For alternative roomscale movement method, using newer code from the upstream LivingFray mod project
	VR_PROFILE_SCOPE(Game_UpdateRoomScaleMovement);

	if (!bAltRoomscaleMode)
	{
		return;
	}

	UnitDynamicObject* Player = static_cast<UnitDynamicObject*>(Helpers::GetLocalPlayer());

	const bool bNoPlayer = Player == nullptr;
	const bool bInCutscene = Helpers::GetCutsceneData()->bInCutscene;

	// Restrict roomscale movement to normal movement (there's probably an elegant way to determine if the player can move, but I haven't RE'd it)
	if (bNoPlayer || bInCutscene || bInVehicle)
	{
		bIgnoreNextRoomScaleMovement = true;
		return;
	}

	// Calculate real-world offset from last frame
	Vector3 headPos = vr->GetHMDTransform(true) * Vector3(0.0f, 0.0f, 0.0f);

	// Convert to game units
	Vector3 desiredOffset = headPos * MetresToWorld(1.0f);
	desiredOffset.z = 0.0f;

	const float Rotation = vr->GetYawOffset() * (3.141593f / 180.0f);

#if 0
	inGameRenderer.DrawPolygon(Player->position + desiredOffset, Vector3(0.0f, 0.0f, 1.0f), Vector3(1.0f, 0.0f, 0.0f), 4, MetresToWorld(0.25f), D3DCOLOR_ARGB(50, 85, 250, 239), false);
#endif

	// Directly adjust position, collisions are handled later in the tick
	if (!bIgnoreNextRoomScaleMovement)
	{
		Player->position += desiredOffset;
	}
	bIgnoreNextRoomScaleMovement = false;

	{
		// Rotate desiredOffset by yaw offset
		const float cosAngle = std::cos(Rotation);
		const float sinAngle = std::sin(Rotation);
		const float newX = desiredOffset.x * cosAngle - desiredOffset.y * sinAngle;
		const float newY = desiredOffset.x * sinAngle + desiredOffset.y * cosAngle;
		desiredOffset.x = newX;
		desiredOffset.y = newY;
	}

	// Move the camera offset backwards to recentre the player
	vr->SetLocationOffset(desiredOffset * WorldToMetres(1.0f) + vr->GetLocationOffset());
}

bool Game::GetCalculatedHandPositions(Matrix4& controllerTransform, Vector3& dominantHandPos, Vector3& offHand)
{
	VR_PROFILE_SCOPE(Game_GetCalculatedHandPositions);
	return inputHandler.GetCalculatedHandPositions(controllerTransform, dominantHandPos, offHand);
}

void Game::ReloadStart(HaloID param1, short param2, bool param3)
{
	VR_PROFILE_SCOPE(Game_ReloadStart);
	WeaponDynamicObject* weaponObject = static_cast<WeaponDynamicObject*>((Helpers::GetDynamicObject(param1)));

	Weapon& weapon = weaponObject->weaponData[param2];

	HaloID PlayerID;
	if (weaponObject && Helpers::GetLocalPlayerID(PlayerID) && PlayerID == weaponObject->parent)
	{
		// Reload function gets called whenever the player tries to reload, if reloadstate is 1 then a reload was actually triggered
		if (weapon.reloadState == 1)
		{
			bIsReloading = true;
			//Logger::log << "Reload Start (" << param1 << ", " << param2 << ", " << param3 << ")" << std::endl;
		}
	}
}

void Game::ReloadEnd(short param1, HaloID param2)
{
	VR_PROFILE_SCOPE(Game_ReloadEnd);
	bIsReloading = false;
	//Logger::log << "Reload End" << std::endl;
}

Vector3 Game::GetSmoothedInput() const
{
	return inputHandler.smoothedPosition;
}

void Game::UpdateCamera(float& yaw, float& pitch)
{
	VR_PROFILE_SCOPE(Game_UpdateCamera);

	// Don't bother simulating inputs if we aren't actually in vr
#ifdef EMULATE_VR
	return;
#endif

	if (bInVehicle && !bHasWeapon)
	{
		inputHandler.UpdateCameraForVehicles(yaw, pitch);
	}
	else
	{
		inputHandler.UpdateCamera(yaw, pitch);
	}
}

void Game::SetMousePosition(int& x, int& y)
{
	VR_PROFILE_SCOPE(Game_SetMousePosition);

	// Don't bother simulating inputs if we aren't actually in vr
#ifndef EMULATE_VR
	inputHandler.SetMousePosition(x, y);
#endif
	if (Helpers::IsMouseVisible())
	{
		uiRenderer->MoveCursor(static_cast<float>(x), static_cast<float>(y));

#ifndef EMULATE_VR
		// Stop menu hover events happening while ui is up
		if (settingsMenu->bVisible)
		{
			x = 0;
			y = 0;
		}
#endif
	}
}

void Game::UpdateMouseInfo(MouseInfo* mouseInfo)
{
	SetCursorPos(0, 0);
	ShowCursor(FALSE);

	VR_PROFILE_SCOPE(Game_UpdateMouseInfo);

	static char realLeftClickValue = 0;

	// Don't bother simulating inputs if we aren't actually in vr
#ifndef EMULATE_VR
	inputHandler.UpdateMouseInfo(mouseInfo);
#endif

	if (Helpers::IsMouseVisible() && mouseInfo->buttonState[0] == 1)
	{
		uiRenderer->Click();

#ifndef EMULATE_VR
		// Don't allow any mouse inputs to pass through to the real UI while ours is up
		if (settingsMenu->bVisible)
		{
			mouseInfo->buttonState[0] = 0;
		}
#endif
	}

	// Hack fix for closing settings menu if the player exits a menu with it open
	if (!Helpers::IsMouseVisible() && settingsMenu->bVisible)
	{
		uiRenderer->MoveCursor(0.0f, 0.0f);
		uiRenderer->Click();
	}
}

void Game::SetViewportScale(Viewport* viewport)
{
	VR_PROFILE_SCOPE(Game_SetViewportScale);
	// This appears to be broken, the code this is overriding does something very weird with the scaling
	/*
	viewport->left = -1.0f;
	viewport->right = 1.0f;
	viewport->bottom = 1.0f;
	viewport->top = -1.0f;
	*/
	viewport->left = c_TEMPViewportLeft->Value();
	viewport->right = c_TEMPViewportRight->Value();
	viewport->top = c_TEMPViewportTop->Value();
	viewport->bottom = c_TEMPViewportBottom->Value();
}

float Game::MetresToWorld(float m) const
{
	return m / 3.048f;
}

float Game::WorldToMetres(float w) const
{
	return w * 3.048f;
}

UINT Game::GetEyeViewWidth() const
{
	if (bEnableSBSRendering)
	{
		return vr->GetViewWidth() / 2;
	}
	return vr->GetViewWidth();
}

UINT Game::GetEyeViewHeight() const
{
	return vr->GetViewHeight();
}

bool Game::GetWorldWeaponAim(Vector3& outPosition, Vector3& outAim, Vector3& upDir) const
{
	return weaponHandler.GetWorldWeaponAim(outPosition, outAim, upDir);
}

bool Game::IsJoinedMultiplayerClient() const
{
	// Coop Evolved and every other joined VR session report this role. A host
	// keeps its own local-player path instead.
	return GetNetworkServerType() == 1;
}

bool Game::IsMultiplayerSession() const
{
	// Halo exposes the network role even when the host is alone and the player
	// table still contains only one entry.
	constexpr uint16_t ServerJoinedClient = 1;
	constexpr uint16_t ServerLocalHost = 2;

	const uint16_t serverType = GetNetworkServerType();
	if (serverType == ServerJoinedClient || serverType == ServerLocalHost)
	{
		return true;
	}

	// Use the player table as a fallback during network-role transitions.
	return IsMPPlayerTable();
}

void Game::CreateConsole()
{
	if (!c_ShowConsole || !c_ShowConsole->Value())
	{
		return;
	}

	AllocConsole();
	freopen_s(&consoleOut, "CONOUT$", "w", stdout);
	std::cout.clear();
}

void Game::PatchGame()
{
	VR_PROFILE_SCOPE(Game_PatchGame);
	MH_STATUS hookStatus;

	if ((hookStatus = MH_Initialize()) != MH_OK)
	{
		Logger::err << "Could not initialise MinHook: " << MH_StatusToString(hookStatus) << std::endl;
	}
	else
	{
		Logger::log << "[Game] Creating hooks" << std::endl;
		Hooks::InitHooks();
		Logger::log << "[Game] Enabling hooks" << std::endl;
		Hooks::EnableAllHooks();
	}
}

void Game::SetupConfigs()
{
	VR_PROFILE_SCOPE(Game_SetupConfigs);

	// Window settings
	c_ShowConsole = config.RegisterBool("ShowConsole", "Create a console window at launch for debugging purposes", false);
	c_DrawMirror = config.RegisterBool("DrawMirror", "Update the desktop window display to show the current game view, rather than leaving it on the splash screen", true);
	c_MirrorEye = config.RegisterInt("MirrorEye", "VR render mode (0 = mono VR, 1 = AER, 2 = Stereo SBS)", 0);
	// UI settings
	c_CrosshairDistance = config.RegisterFloat("CrosshairDistance", "Distance in metres in front of the weapon to display the crosshair", 15.0f);
	c_MenuOverlayDistance = config.RegisterFloat("MenuOverlayDistance", "Distance in metres in front of the HMD to display the menu", 15.0f);
	c_UIOverlayDistance = config.RegisterFloat("UIOverlayDistance", "Distance in metres in front of the HMD to display the UI", 15.0f);
	c_UIOverlayScale = config.RegisterFloat("UIOverlayScale", "Width of the UI overlay in metres", 10.0f);
	c_MenuOverlayScale = config.RegisterFloat("MenuOverlayScale", "Width of the menu overlay in metres", 10.0f);
	c_CrosshairScale = config.RegisterFloat("CrosshairScale", "Width of the crosshair overlay in metres", 10.0f);
	c_UIOverlayCurvature = config.RegisterFloat("UIOverlayCurvature", "Curvature of the UI Overlay, on a scale of 0 to 1", 0.1f);
	c_UIOverlayRenderScale = config.RegisterFloat("UIOverlayRenderScale", "Resolution of the UI overlay, expressed as a proportion of the headset's render scale (e.g. 0.5 = half resolution), low values default to 640px", 0.5f);
	c_ShowCrosshair = config.RegisterBool("ShowCrosshair", "Display a floating crosshair in the world at the location you are aiming", true);
	// Control settings
	c_LeftHanded = config.RegisterBool("LeftHanded", "Make the left hand the dominant hand by default. This swaps the button bindings but doesn't swap the sticks. Left handed bindings with the sticks swapped can be found in the SteamVR overlay", false);
	c_SnapTurn = config.RegisterBool("SnapTurn", "The look input will instantly rotate the view by a fixed amount, rather than smoothly rotating", true);
	c_SnapTurnAmount = config.RegisterFloat("SnapTurnAmount", "Rotation in degrees a single snap turn will rotate the view by", 45.0f);
	c_SmoothTurnAmount = config.RegisterFloat("SmoothTurnAmount", "Rotation in degrees per second the view will turn at when not using snap turning", 90.0f);
	c_HandRelativeMovement = config.RegisterInt("HandRelativeMovement", "Movement is relative to hand orientation, rather than head, 0 = off, 1 = left, 2 = right", 0);
	c_HandRelativeOffsetRotation = config.RegisterFloat("HandRelativeOffsetRotation", "Hand direction rotational offset in degrees used for hand-relative movement", -20.0f);
	c_HorizontalVehicleTurnAmount = config.RegisterFloat("HorizontalVehicleTurnAmount", "Rotation in degrees per second the view will turn horizontally when in vehicles (<0 to invert)", 90.0f);
	c_VerticalVehicleTurnAmount = config.RegisterFloat("VerticalVehicleTurnAmount", "Rotation in degrees per second the view will turn vertically when in vehicles (<0 to invert)", 45.0f);
	c_ToggleGrip = config.RegisterBool("ToggleGrip", "When true releasing two handed weapons requires pressing the grip action again", false);
	c_TwoHandDistance = config.RegisterFloat("TwoHandDistance", "Maximum distance between both hands where the off hand grip action will enable two handed aiming (<0 for any distance)", 0.8f);
	c_SwapHandDistance = config.RegisterFloat("SwapHandDistance", "Maximum distance between both hands where the swap weapon hand grip action will swap your weapon into the opposite hand (<0 to disable)", 0.2f);
	c_OffhandHandFlashlight = config.RegisterBool("OffhandHandFlashlight", "Use your offhand for toggling the flashlight, your offhand hand is the hand not holding a weapon", true);
	c_LeftHandFlashlightDistance = config.RegisterFloat("LeftHandFlashlight", "Bringing the left hand within this distance of the head will toggle the flashlight (<0 to disable)", 0.2f);
	c_RightHandFlashlightDistance = config.RegisterFloat("RightHandFlashlight", "Bringing the right hand within this distance of the head will toggle the flashlight (<0 to disable)", 0.2f);
	c_LeftHandMeleeSwingSpeed = config.RegisterFloat("LeftHandMeleeSwingSpeed", "Minimum vertical velocity of left hand required to initiate a melee attack in m/s (<0 to disable)", 2.5f);
	c_RightHandMeleeSwingSpeed = config.RegisterFloat("RightHandMeleeSwingSpeed", "Minimum vertical velocity of right hand required to initiate a melee attack in m/s (<0 to disable)", 2.5f);
	c_CrouchHeight = config.RegisterFloat("CrouchHeight", "Minimum height to duck by in metres to automatically trigger the crouch input in game (<0 to disable)", 0.15f);
	// Hand settings
	c_ControllerOffset = config.RegisterVector3("ControllerOffset", "Offset from the controller's position used when calculating the in game hand position", Vector3(0.0f, 0.0f, 0.0f));
	c_ControllerRotation = config.RegisterVector3("ControllerRotation", "Rotation added to the controller when calculating the in game hand rotation", Vector3(0.0f, 0.0f, 0.0f));
	c_ScopeRenderScale = config.RegisterFloat("ScopeRenderScale", "Size of the scope render target, expressed as a proportion of the headset's render scale (e.g. 0.5 = half resolution)", 1.0f);
	c_ScopeScale = config.RegisterFloat("ScopeScale", "Width of the scope view in metres", 0.05f);
	c_LockScopeRoll = config.RegisterBool("LockScopeRoll", "Set to true to keep the horizon level at all times in scopes. Leaving as false causes the scope view to rotate with the gun (pre-v1.3.0 behaviour)", true);
	c_ScopeOffsetPistol = config.RegisterVector3("ScopeOffsetPistol", "Offset of the scope view relative to the pistol's location", Vector3(-0.1f, 0.0f, 0.15f));
	c_ScopeOffsetSniper = config.RegisterVector3("ScopeOffsetSniper", "Offset of the scope view relative to the pistol's location", Vector3(-0.15f, 0.0f, 0.15f));
	c_ScopeOffsetRocket = config.RegisterVector3("ScopeOffsetRocket", "Offset of the scope view relative to the pistol's location", Vector3(0.1f, 0.2f, 0.1f));
	c_WeaponSmoothingAmountNoZoom = config.RegisterFloat("UnzoomedWeaponSmoothingAmount", "Amount of smoothing applied to weapon movement when not zoomed in (0 is disabled, 2.0 is maximum, recommended around 0-0.7)", 0.0f);
	c_WeaponSmoothingAmountOneZoom = config.RegisterFloat("Zoom1WeaponSmoothingAmount", "Amount of smoothing applied to weapon movement when zoomed in once, eg zooming on the pistol (0 is disabled, 2.0 is maximum, recommended around 0.3-1.0)", 0.4f);
	c_WeaponSmoothingAmountTwoZoom = config.RegisterFloat("Zoom2WeaponSmoothingAmount", "Amount of smoothing applied to weapon movement when zoomed in twice, eg second zoom on sniper (0 is disabled, 2.0 is maximum, recommended around 0.6-1.25)", 0.6f);
	// Weapon holster settings
	c_EnableWeaponHolsters = config.RegisterBool("EnableWeaponHolsters", "When enabled Weapons can only be switched by using the 'SwitchWeapons' binding while the dominant hand is within distance of a holster", false);
	c_LeftShoulderHolsterActivationDistance = config.RegisterFloat("LeftShoulderHolsterDistance", "The 'size' of the left shoulder holster. This is the distance that the dominant hand needs to be from the holster to change weapons (<0 to disable)", 0.3f);
	c_LeftShoulderHolsterOffset = config.RegisterVector3("LeftShoulderHolsterOffset", "The (foward, left, up) Offset of the left shoulder holster relative to the headset's location", Vector3(-0.15f, 0.25f, -0.25f));
	c_RightShoulderHolsterActivationDistance = config.RegisterFloat("RightShoulderHolsterDistance", "The 'size' of the right shoulder holster. This is the distance that the dominant hand needs to be from the holster to change weapons (<0 to disable)", 0.3f);
	c_RightShoulderHolsterOffset = config.RegisterVector3("RightShoulderHolsterOffset", "The (foward, left, up) Offset of the right shoulder holster relative to the headset's location", Vector3(-0.15f, -0.25f, -0.25f));
	// Misc settings
	c_ShowRoomCentre = config.RegisterBool("ShowRoomCentre", "Draw an indicator at your feet to show where the player character is actually positioned", true);
	c_d3d9Path = config.RegisterString("CustomD3D9Path", "If set first try to load d3d9.dll from the specified path instead of from system32", "");
	c_TEMPViewportLeft = config.RegisterFloat("TEMP_ViewportLeft", "Some headsets experience warping when turning, as a workaround the viewport scaling has been exposed so users can adjust them until the warping stops", -1.0f);
	c_TEMPViewportRight = config.RegisterFloat("TEMP_ViewportRight", "Some headsets experience warping when turning, as a workaround the viewport scaling has been exposed so users can adjust them until the warping stops", 1.0f);
	c_TEMPViewportTop = config.RegisterFloat("TEMP_ViewportTop", "Some headsets experience warping when turning, as a workaround the viewport scaling has been exposed so users can adjust them until the warping stops", -1.0f);
	c_TEMPViewportBottom = config.RegisterFloat("TEMP_ViewportBottom", "Some headsets experience warping when turning, as a workaround the viewport scaling has been exposed so users can adjust them until the warping stops", 1.0f);
	// WinlatorXR specific settings
	c_MeleeSwingVelocitySensitivity = config.RegisterFloat("MeleeSwingVelocitySensitivity", "A custom swing velocity sensitivity adjustment for WinlatorXR", 3.00f);
	c_NonstationaryBoundary = config.RegisterBool("NonstationaryBoundary", "For playing in big spaces via WinlatorXR", false);
	c_NonstationaryWalkScale = config.RegisterFloat("NonstationaryWalkScale", "How much to multiply walk scale by in big space mode", 3);
	c_EnableButtonMelee = config.RegisterBool("EnableButtonMelee", "Enable using a button for melee (R Thumb Down)", true);
	c_EnableHaptics = config.RegisterBool("EnableHaptics", "Enable using haptics on WinlatorXR", true);
	c_DisableThumbstickMovement = config.RegisterBool("DisableThumbstickMovement", "Disable using thumbsticks to move, automatically enables NonstationaryBoundary", false);
	c_DisableThumbstickRotation = config.RegisterBool("DisableThumbstickRotation", "Disable using thumbsticks to turn", false);
	c_PlasmaPistolHapticStrength = config.RegisterFloat("PlasmaPistolHapticStrength", "Haptic vibration strength for firing or charging this weapon", 0.60f);
	c_SniperRifleHapticStrength = config.RegisterFloat("SniperRifleHapticStrength", "Haptic vibration strength for firing this weapon", 1.00f);
	c_PistolHapticStrength = config.RegisterFloat("PistolHapticStrength", "Haptic vibration strength for firing this weapon", 0.85f);
	c_PlasmaRifleHapticStrength = config.RegisterFloat("PlasmaRifleHapticStrength", "Haptic vibration strength for firing this weapon", 0.60f);
	c_ShotgunHapticStrength = config.RegisterFloat("ShotgunHapticStrength", "Haptic vibration strength for firing this weapon", 1.00f);
	c_AssaultRifleHapticStrength = config.RegisterFloat("AssaultRifleHapticStrength", "Haptic vibration strength for firing this weapon", 0.70f);
	c_RocketLauncherHapticStrength = config.RegisterFloat("RocketLauncherHapticStrength", "Haptic vibration strength for firing this weapon", 1.00f);
	c_FlamethrowerHapticStrength = config.RegisterFloat("FlamethrowerHapticStrength", "Haptic vibration strength for firing this weapon", 0.50f);
	c_PlasmaCannonHapticStrength = config.RegisterFloat("PlasmaCannonHapticStrength", "Haptic vibration strength for firing this weapon", 1.00f);
	c_NeedlerHapticStrength = config.RegisterFloat("NeedlerHapticStrength", "Haptic vibration strength for firing this weapon", 0.70f);
	c_FuelRodHapticStrength = config.RegisterFloat("FuelRodHapticStrength", "Haptic vibration strength for firing this weapon", 1.00f);
	//c_UnknownHapticStrength = config.RegisterFloat("UnknownHapticStrength", "Haptic vibration strength for firing any unknown weapon", 0.80f);

	bLoadedConfig = config.LoadFromFile("VR/config.txt");
	bSavedConfig = config.SaveToFile("VR/config.txt");

	if (!bLoadedConfig)
	{
		Logger::log << "[Config] First time startup, generating default config file" << std::endl;
	}

	if (!bSavedConfig)
	{
		Logger::log << "[Config] Couldn't save config file, halo is likely running as non-administrator from a protected directory" << std::endl;
	}

	// First run, but couldn't create config file
	if (!bLoadedConfig && !bSavedConfig)
	{
		Logger::err << "Could not create /VR/config.txt.\nHalo may have been installed in Program Files, to generate the config file either run halo.exe as an administrator or reinstall the game in a non-protected folder (e.g. Documents)." << std::endl;
	}

	weaponHandler.localOffset = Vector3(c_ControllerOffset->Value().x, c_ControllerOffset->Value().y, c_ControllerOffset->Value().z);
	weaponHandler.localRotation = Vector3(c_ControllerRotation->Value().x, c_ControllerRotation->Value().y, c_ControllerRotation->Value().z);

	//WinlatorXR forced
	mirrorSource = ERenderState::LEFT_EYE;

	if (c_MirrorEye->Value() == 1) {
		bEnableAltEyeRendering = true;
	}
	else {
		bEnableAltEyeRendering = false;
		bEnableSBSRendering = false;
	}

	if (c_MirrorEye->Value() == 2) {
		bEnableSBSRendering = true;
		bEnableAltEyeRendering = false;
	}
	else {
		bEnableSBSRendering = false;
	}

	if (c_HandRelativeMovement->Value() < 0) {
		bCombineUseReload = true;
	}
	else {
		bCombineUseReload = false;
	}

	/*if (c_MirrorEye->Value() == 0)
	{
		mirrorSource = ERenderState::LEFT_EYE;
	}
	else if (c_MirrorEye->Value() == 1)
	{
		mirrorSource = ERenderState::RIGHT_EYE;
	}
	else if (c_MirrorEye->Value() == 2)
	{
		Logger::log << "[Config] MirrorEye set to 'game'. This is intended for debugging, may not look correct, and will likely impact performance" << std::endl;
		mirrorSource = ERenderState::GAME;
	}
	else
	{
		Logger::log << "[Config] Invalid value for MirrorEye, defaulting to left eye" << std::endl;
		mirrorSource = ERenderState::LEFT_EYE;
	}*/

	//Logger::log << "[Config] Loaded configs" << std::endl;
}

void Game::CalcFPS(float deltaTime)
{
	fpsTracker.framesSinceFPSUpdate++;
	fpsTracker.timeSinceFPSUpdate += deltaTime;

	if (fpsTracker.timeSinceFPSUpdate > 1.0f)
	{
		fpsTracker.timeSinceFPSUpdate = 0.0f;
		fpsTracker.fps = fpsTracker.framesSinceFPSUpdate;
		fpsTracker.framesSinceFPSUpdate = 0;
		Logger::log << fpsTracker.fps << std::endl;
	}
}

#if USE_PROFILER
void Game::DumpProfilerData()
{
	VR_PROFILE_SCOPE(Game_DumpProfilerData);

	// TODO: Create a better system for viewing this data (e.g. real time display/proper dedicated profile files)
	std::vector<Profiler::FrameTimings*> frameTimings;
	Game::instance.profiler.GetTimings(frameTimings);

	Logger::log << "[Profiler] Dumping last 30 seconds of profiler data..." << std::endl;

	float minFrame = FLT_MAX;
	float maxFrame = -FLT_MAX;
	float totalFrame = 0.0f;
	int numFrames = 0;

	Profiler::time_point now = std::chrono::high_resolution_clock::now();

	std::unordered_map<std::string, Profiler::Timings> totalTimes;

	for (auto it = frameTimings.rbegin(); it != frameTimings.rend(); ++it)
	{
		float ago = std::chrono::duration<float, std::milli>(now - (*it)->frameEnd).count();
		if (ago > 30.0f * 1000.0f)
		{
			break;
		}

		float duration = std::chrono::duration<float, std::milli>((*it)->frameEnd - (*it)->frameStart).count();

		minFrame = (std::min)(minFrame, duration);
		maxFrame = (std::max)(maxFrame, duration);
		totalFrame += duration;
		numFrames++;

		for (auto& kv : (*it)->timings)
		{
			const std::string& eventName = kv.first;
			const Profiler::Timings* timings = kv.second;
			/*
			Logger::log << "[Profiler] "
				<< eventName
				<< ": calls " << timings->numHits
				<< " min. " << timings->minTime
				<< " avg. " << timings->totalTime / timings->numHits
				<< " max. " << timings->maxTime
				<< std::endl;
			*/

			totalTimes[eventName].minTime = (std::min)(totalTimes[eventName].minTime, timings->minTime);
			totalTimes[eventName].maxTime = (std::max)(totalTimes[eventName].maxTime, timings->maxTime);
			totalTimes[eventName].numHits += timings->numHits;
			totalTimes[eventName].totalTime += timings->totalTime;
		}
	}

	Logger::log << "[Profiler] Frame times: min. " << minFrame << " avg. " << (totalFrame / numFrames) << " max. " << maxFrame << std::endl;
	Logger::log << "[Profiler] Total Event times: " << std::endl;

	std::vector<std::pair<std::string, Profiler::Timings>> topTimings;
	for (auto& kv : totalTimes)
	{
		topTimings.push_back(kv);
	}

	std::sort(topTimings.begin(), topTimings.end(), [](const auto& a, const auto& b)
		{
			return a.second.totalTime > b.second.totalTime;
		}
	);

	for (auto& kv : topTimings)
	{
		Logger::log << "[Profiler] "
			<< kv.first
			<< ": calls " << kv.second.numHits
			<< " min. " << kv.second.minTime
			<< " avg. " << kv.second.totalTime / kv.second.numHits
			<< " max. " << kv.second.maxTime
			<< std::endl;
	}
}
#endif

void Game::UpdateCrosshairAndScope()
{
	VR_PROFILE_SCOPE(Game_UpdateCrosshairAndScope);

	auto fixupRotation = [](Matrix4& m, Vector3& pos) {
		m.translate(-pos);
		m.rotate(90.0f, m.getUpAxis());
		m.rotate(-90.0f, m.getLeftAxis());
		m.translate(pos);
		};

	Vector3 aimPos, aimDir, upDir;

	if (bInVehicle && !bHasWeapon)
	{
		aimPos = Vector3();
		aimDir = Helpers::GetCamera().lookDir;
	}
	else
	{
		bool bHasCrosshair = weaponHandler.GetLocalWeaponAim(aimPos, aimDir, upDir);

		if (!bHasCrosshair)
		{
			return;
		}
	}

	Matrix4 overlayTransform;

	Vector3 targetPos = aimPos + aimDir * c_CrosshairDistance->Value();

	Vector3 hmdPos = vr->GetHMDTransform(true) * Vector3(0.0f, 0.0f, 0.0f);

	overlayTransform.translate(targetPos);
	overlayTransform.lookAt(hmdPos, Vector3(0.0f, 0.0f, 1.0f));

	fixupRotation(overlayTransform, targetPos);

	if (c_ShowCrosshair->Value())
	{
		vr->SetCrosshairTransform(overlayTransform);
	}
	overlayTransform.identity();

	short zoom = Helpers::GetInputData().zoomLevel;

	bool bHasScope = (zoom != -1) && weaponHandler.GetLocalWeaponScope(aimPos, aimDir, upDir);

	if (!bHasScope)
	{
		SetScopeTransform(overlayTransform, false);
		return;
	}

	overlayTransform.translate(aimPos);
	overlayTransform.lookAt(aimPos - aimDir, upDir);

	fixupRotation(overlayTransform, aimPos);

	SetScopeTransform(overlayTransform, true);
}

void Game::SetScopeTransform(Matrix4& newTransform, bool bIsVisible)
{
	VR_PROFILE_SCOPE(Game_SetScopeTransform);

	if (!bIsVisible)
	{
		return;
	}

	Vector3 scopeUp = newTransform.getForwardAxis();
	Vector3 scopeFacing = -newTransform.getLeftAxis();

	Vector3 pos = (newTransform * Vector3(0.0f, 0.0f, 0.0f)) * MetresToWorld(1.0f) + Helpers::GetCamera().position;
	Matrix3 rot;
	Vector2 size(1.0f, 0.75f);
	size *= MetresToWorld(GetScopeSize());

	newTransform.translate(-pos);
	newTransform.rotate(90.0f, newTransform.getLeftAxis());
	newTransform.rotate(-90.0f, newTransform.getUpAxis());
	newTransform.rotate(-90.0f, newTransform.getLeftAxis());

	for (int i = 0; i < 3; i++)
	{
		rot.setColumn(i, &newTransform.get()[i * 4]);
	}

	inGameRenderer.DrawPolygon(pos, scopeFacing, scopeUp, 32, MetresToWorld(GetScopeSize() * 0.5f), D3DCOLOR_ARGB(0, 0, 0, 0), false);

	float SCOPE_DEPTH = 2.0f;
	float SCOPE_INNER_SCALE = 80.0f;

	pos = pos - scopeFacing * MetresToWorld(SCOPE_DEPTH);
	size *= SCOPE_INNER_SCALE;

	inGameRenderer.DrawRenderTarget(vr->GetScopeTexture(), pos, rot, size, false, true);
}

void Game::StoreRenderTargets()
{
	VR_PROFILE_SCOPE(Game_StoreRenderTargets);

	for (int i = 0; i < 8; i++)
	{
		gameRenderTargets[i].width = Helpers::GetRenderTargets()[i].width;
		gameRenderTargets[i].height = Helpers::GetRenderTargets()[i].height;
		gameRenderTargets[i].format = Helpers::GetRenderTargets()[i].format;
		gameRenderTargets[i].renderSurface = Helpers::GetRenderTargets()[i].renderSurface;
		gameRenderTargets[i].renderTexture = Helpers::GetRenderTargets()[i].renderTexture;
	}
}

void Game::RestoreRenderTargets()
{
	VR_PROFILE_SCOPE(Game_RestoreRenderTargets);

	for (int i = 0; i < 8; i++)
	{
		Helpers::GetRenderTargets()[i].width = gameRenderTargets[i].width;
		Helpers::GetRenderTargets()[i].height = gameRenderTargets[i].height;
		Helpers::GetRenderTargets()[i].format = gameRenderTargets[i].format;
		Helpers::GetRenderTargets()[i].renderSurface = gameRenderTargets[i].renderSurface;
		Helpers::GetRenderTargets()[i].renderTexture = gameRenderTargets[i].renderTexture;
	}
}

void Game::CreateTextureAndSurface(UINT Width, UINT Height, DWORD Usage, D3DFORMAT Format, IDirect3DSurface9** OutSurface, IDirect3DTexture9** OutTexture)
{
	VR_PROFILE_SCOPE(Game_CreateTextureAndSurface);

	HRESULT result = Helpers::GetDirect3DDevice9()->CreateTexture(Width, Height, 1, Usage, Format, D3DPOOL_DEFAULT, OutTexture, nullptr);
	if (FAILED(result))
	{
		Logger::err << "[DX9] Failed to create game texture: " << result << std::endl;
		return;
	}

	result = (*OutTexture)->GetSurfaceLevel(0, OutSurface);
	if (FAILED(result))
	{
		Logger::err << "[DX9] Failed to retrieve game surface: " << result << std::endl;
		return;
	}
}
