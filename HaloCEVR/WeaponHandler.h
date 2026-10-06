#pragma once
#include "Maths/Vectors.h"
#include "Maths/Matrices.h"
#include "Helpers/Objects.h"
#define DRAW_DEBUG_AIM 0

enum class WeaponType
{
	Unknown,
	Pistol,
	AssaultRifle,
	Shotgun,
	RocketLauncher,
	Sniper,
	Flamethrower,
	PlasmaPistol,
	PlasmaRifle,
	PlasmaCannon,
	Needler,
	FuelRod
};

enum class ScopedWeaponType
{
	Unknown,
	Pistol,
	Rocket,
	Sniper
};

class WeaponHandler
{
public:
	void UpdateViewModel(struct HaloID& id, struct Vector3* pos, struct Vector3* facing, struct Vector3* up, struct TransformQuat* boneTransforms, struct Transform* outBoneTransforms);
	
	void HandlePlasmaPistolCharge();

	void PreFireWeapon(HaloID& weaponID, short param2);
	void PostFireWeapon(HaloID& weaponID, short param2);
	void PreThrowGrenade(HaloID& playerID);
	void PostThrowGrenade(HaloID& playerID);

	bool GetLocalWeaponAim(Vector3& outPosition, Vector3& outAim, Vector3& upDir) const;
	bool GetWorldWeaponAim(Vector3& outPosition, Vector3& outAim, Vector3& upDir) const;
	bool GetLocalWeaponScope(Vector3& outPosition, Vector3& outAim, Vector3& upDir) const;
	bool GetWorldWeaponScope(Vector3& outPosition, Vector3& outAim, Vector3& upDir) const;

	bool IsSniperScope() const;

	Vector3 localOffset;
	Vector3 localRotation;

protected:
	void RelocatePlayer(HaloID& PlayerID);

	inline void CalculateBoneTransform(int boneIndex, struct Bone* boneArray, struct Transform& root, struct TransformQuat* boneTransforms, struct Transform& outTransform) const;
	inline void CalculateHandTransform(Vector3* pos, Matrix4& handTransform) const;
	inline void CreateEndCap(int boneIndex, const struct Bone& currentBone, struct Transform* outBoneTransforms) const;
	inline void MoveBoneToTransform(int boneIndex, const class Matrix4& newTransform, struct Transform* realTransforms, struct Transform* outBoneTransforms) const;
	inline void UpdateCache(struct HaloID& id, struct AssetData_ModelAnimations* animationData);

	inline void HandleWeaponHaptics() const;

	inline void TransformToMatrix4(struct Transform& inTransform, class Matrix4& outMatrix) const;

	inline Vector3 GetScopeLocation(ScopedWeaponType Type) const;

	Matrix4 GetDominantHandTransform() const;

	// Official Coop Evolved tags mark their visible projectiles as client-side-only
	// while Mimic also creates the authoritative server projectile. On a joined VR
	// release cache, suppress only its local projectile count during FireWeapon, and
	// restore the loaded tag immediately afterward. Rebuilt Coop caches and remote
	// players remain untouched.
	bool HandleCoopProjectileCompatibility(const HaloID& weaponTagID, short triggerIndex);
	void RestoreCoopClientProjectile();

	struct ViewModelCache
	{
		HaloID currentAsset{ 0, 0 };
		int leftWristIndex = -1;
		int rightWristIndex = -1;
		int gunIndex = -1;
		int displayIndex = -1;
		Vector3 cookedFireOffset;
		Matrix3 cookedFireRotation;
		Vector3 fireOffset;
		Vector3 gunOffset;
		Matrix3 fireRotation;
		ScopedWeaponType scopeType = ScopedWeaponType::Unknown;

		WeaponType weaponType = WeaponType::Unknown;
		float weaponVibration = 0.8f;
	} cachedViewModel;

	UnitDynamicObject* weaponFiredPlayer = nullptr;
	HaloID weaponFiredPlayerID{ 0xFFFF, 0xFFFF };
	Vector3 realPlayerPosition;
	Vector3 realPlayerAim;

	uint32_t* coopTriggerFlags = nullptr;
	int16_t* coopProjectilesPerShot = nullptr;
	uint32_t coopOriginalTriggerFlags = 0;
	int16_t coopOriginalProjectilesPerShot = 0;

	// Debug stuff for checking where bullets are coming from/going
#if DRAW_DEBUG_AIM
	mutable Vector3 lastFireLocation;
	mutable Vector3 lastFireAim;
#endif
};

