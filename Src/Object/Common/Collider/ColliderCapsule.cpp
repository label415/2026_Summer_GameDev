#include <DxLib.h>
#include "../../../Utility/AsoUtility.h"
#include "../../../Utility/CollisionUtility.h"
#include "../../Common/Transform.h"
#include "ColliderSphere.h"
#include "ColliderModel.h"
#include "ColliderCapsule.h"

ColliderCapsule::ColliderCapsule(
	TAG tag, const std::vector<TAG>& targetTags, const Transform* follow,
	const VECTOR& localPosTop, const VECTOR& localPosDown,
	float radius, int partTag)
	: ColliderBase(SHAPE::CAPSULE, tag, targetTags, follow, partTag)
	, localPosTop_(localPosTop)
	, localPosDown_(localPosDown)
	, radius_(radius)
	, center_(AsoUtility::VECTOR_ZERO)
{
}

const VECTOR& ColliderCapsule::GetCenterPos(void) const
{
	// 上下の座標から中心座標を計算
	VECTOR top = GetPosTop();
	VECTOR down = GetPosDown();
	VECTOR diff = VSub(top, down);
	center_ = VAdd(down, VScale(diff, AsoUtility::HALF));
	return center_;
}

VECTOR& ColliderCapsule::GetCenter(void)
{
	GetCenterPos();
	return center_;
}

bool ColliderCapsule::IsHit(const ColliderBase& other) const
{
	return other.IsHitWith(*this);
}

bool ColliderCapsule::IsHitWith(const ColliderCapsule& other) const
{
	return CollisionUtility::IsHit(other, *this);
}

bool ColliderCapsule::IsHitWith(const ColliderSphere& other) const
{
	return CollisionUtility::IsHit(*this, other);
}

bool ColliderCapsule::IsHitWith(const ColliderModel& other) const
{
	return CollisionUtility::IsHit(*this, other);
}

bool ColliderCapsule::CalcPushCapsuleAgainst(
	const ColliderBase& other, const VECTOR& pos, VECTOR& outPos,
	int maxTryCnt, float pushDistance, bool isExclude, bool isTarget) const
{
	return other.TryCalcPushCapsule(*this, pos, outPos, maxTryCnt, pushDistance, isExclude, isTarget);
}

VECTOR ColliderCapsule::CalcPushCapsuleFrom(const ColliderCapsule& other) const
{
	return CollisionUtility::CalcPushCapsuleCapsule(other, *this);
}

void ColliderCapsule::DrawDebug(int color)
{
	// 上の球体
	VECTOR pos1 = GetPosTop();
	DrawSphere3D(pos1, radius_, DEBUG_SPHERE_DIV_NUM, color, color, false);

	// 下の球体
	VECTOR pos2 = GetPosDown();
	DrawSphere3D(pos2, radius_, DEBUG_SPHERE_DIV_NUM, color, color, false);

	if (follow_ != nullptr)
	{
		// 球体を繋ぐ4方向の線を描画
		const VECTOR dirs[] = {
			follow_->GetRight(),
			follow_->GetLeft(),
			follow_->GetForward(),
			follow_->GetBack()
		};
		for (const auto& dir : dirs)
		{
			VECTOR s = VAdd(pos1, VScale(dir, radius_));
			VECTOR e = VAdd(pos2, VScale(dir, radius_));
			DrawLine3D(s, e, color);
		}
	}

	// カプセルの中心
	DrawSphere3D(GetCenterPos(), DEBUG_CENTER_SPHERE_RADIUS, DEBUG_CENTER_SPHERE_DIV_NUM, color, color, true);
}
