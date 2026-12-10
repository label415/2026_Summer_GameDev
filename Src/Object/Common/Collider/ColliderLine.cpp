#include "pch.h"
#include "../../../Utility/AsoUtility.h"
#include "../../../Utility/CollisionUtility.h"
#include "../../Common/Transform.h"
#include "ColliderModel.h"
#include "ColliderLine.h"

ColliderLine::ColliderLine(
	TAG tag, const std::vector<TAG>& targetTags, const Transform* follow,
	const VECTOR& localPosStart, const VECTOR& localPosEnd, int partTag)
	: ColliderBase(SHAPE::LINE, tag, targetTags, follow, partTag)
	, parame_{ localPosStart, localPosEnd }
{
}

VECTOR ColliderLine::GetPosStart(void) const
{
	// 追従先が設定されていれば、ローカル座標をワールド座標に変換して返す
	if (follow_ != nullptr)
	{
		return GetRotPos(parame_.localPosStart);
	}
	return parame_.localPosStart;
}

VECTOR ColliderLine::GetPosEnd(void) const
{
	// 追従先が設定されていれば、ローカル座標をワールド座標に変換して返す
	if (follow_ != nullptr)
	{
		return GetRotPos(parame_.localPosEnd);
	}
	return parame_.localPosEnd;
}

bool ColliderLine::IsHit(const ColliderBase& other) const
{
	return other.IsHitWith(*this);
}

bool ColliderLine::IsHitWith(const ColliderModel& other) const
{
	return CollisionUtility::IsHit(*this, other);
}

bool ColliderLine::CalcPushUpAgainst(
	const ColliderBase& other, float currentPosY, VECTOR& outPos,
	float pushDistance, bool isExclude, bool isTarget) const
{
	return other.TryCalcPushLine(*this, currentPosY, outPos, pushDistance, isExclude, isTarget);
}

void ColliderLine::DrawDebug(int color)
{
	VECTOR s = GetPosStart();
	VECTOR e = GetPosEnd();
	// 線分を描画
	DrawLine3D(s, e, color);
	// 始点・終点を球体で補助表示
	DrawSphere3D(s, RADIUS, DIV_NUM, color, color, true);
	DrawSphere3D(e, RADIUS, DIV_NUM, color, color, true);
}
