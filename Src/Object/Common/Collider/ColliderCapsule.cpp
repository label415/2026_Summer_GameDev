#include <DxLib.h>
#include "../../../Utility/AsoUtility.h"
#include "../../Common/Transform.h"
#include "ColliderCapsule.h"
#include "ColliderModel.h"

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

VECTOR& ColliderCapsule::GetCenter(void)
{
	// 上下の座標から中心座標を計算
	VECTOR top = GetPosTop();
	VECTOR down = GetPosDown();
	VECTOR diff = VSub(top, down);
	center_ = VAdd(down, VScale(diff, AsoUtility::HALF));
	return center_;
}

void ColliderCapsule::DrawDebug(int color)
{
	// 上の球体
	VECTOR pos1 = GetPosTop();
	DrawSphere3D(pos1, radius_, DEBUG_SPHERE_DIV_NUM, color, color, false);

	// 下の球体
	VECTOR pos2 = GetPosDown();
	DrawSphere3D(pos2, radius_, DEBUG_SPHERE_DIV_NUM, color, color, false);

	if (!follow_)
	{
		return;
	}

	// 球体を繋ぐ線（X+, X-, Z+, Z-）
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

	// カプセルの中心
	DrawSphere3D(GetCenter(), DEBUG_CENTER_SPHERE_RADIUS, DEBUG_CENTER_SPHERE_DIV_NUM, color, color, true);
}
