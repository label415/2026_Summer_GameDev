#include "pch.h"
#include "../../../Utility/CollisionUtility.h"
#include "../../Common/Transform.h"
#include "ColliderCapsule.h"
#include "ColliderModel.h"
#include "ColliderSphere.h"

ColliderSphere::ColliderSphere(
	TAG tag, const std::vector<TAG>& targetTags,
	const Transform* follow, const VECTOR& localPos,
	float radius, int partTag)
	: ColliderBase(SHAPE::SPHERE, tag, targetTags, follow, partTag)
	, parame_{localPos, radius}
{
}

bool ColliderSphere::IsHit(const ColliderBase& other) const
{
	return other.IsHitWith(*this);
}

bool ColliderSphere::IsHitWith(const ColliderCapsule& other) const
{
	return CollisionUtility::IsHit(other, *this);
}

bool ColliderSphere::IsHitWith(const ColliderModel& other) const
{
	return CollisionUtility::IsHit(*this, other);
}
