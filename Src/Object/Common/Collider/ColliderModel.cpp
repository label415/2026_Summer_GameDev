#include "pch.h"
#include "../../../Utility/CollisionUtility.h"
#include "../../Common/Transform.h"
#include "ColliderCapsule.h"
#include "ColliderSphere.h"
#include "ColliderLine.h"
#include "ColliderModel.h"

namespace
{
	void CollectFrameIds(const Transform* follow, const std::wstring& name, std::vector<int>& outIds)
	{
		if (follow == nullptr)
		{
			return;
		}

		int num = MV1GetFrameNum(follow->modelId);
		for (int i = 0; i < num; i++)
		{
			std::wstring frameName = MV1GetFrameName(follow->modelId, i);
			if (frameName.find(name) != std::wstring::npos)
			{
				outIds.push_back(i);
			}
		}
	}
}

ColliderModel::ColliderModel(
	TAG tag, const std::vector<TAG>& targetTags,
	const Transform* follow, int partTag)
	: ColliderBase(SHAPE::MODEL, tag, targetTags, follow, partTag)
{
}

void ColliderModel::AddExcludeFrameId(const std::wstring& name)
{
	CollectFrameIds(follow_, name, parame_.excludeFrameIds);
}

void ColliderModel::ClearExcludeFrame(void)
{
	// 除外対象フレームIDリストをクリア
	parame_.excludeFrameIds.clear();
}

bool ColliderModel::IsExcludeFrame(int frameIdx) const
{
	return std::find(
		parame_.excludeFrameIds.begin(),
		parame_.excludeFrameIds.end(),
		frameIdx) != parame_.excludeFrameIds.end();
}

void ColliderModel::AddTargetFrameId(const std::wstring& name)
{
	CollectFrameIds(follow_, name, parame_.targetFrameIds);
}

void ColliderModel::ClearTargetFrame(void)
{
	// 判定対象フレームIDリストをクリア
	parame_.targetFrameIds.clear();
}

bool ColliderModel::IsTargetFrame(int frameIdx) const
{
	return std::find(
		parame_.targetFrameIds.begin(),
		parame_.targetFrameIds.end(),
		frameIdx) != parame_.targetFrameIds.end();
}

bool ColliderModel::IsHit(const ColliderBase& other) const
{
	return other.IsHitWith(*this);
}

bool ColliderModel::IsHitWith(const ColliderCapsule& other) const
{
	return CollisionUtility::IsHit(other, *this);
}

bool ColliderModel::IsHitWith(const ColliderSphere& other) const
{
	return CollisionUtility::IsHit(other, *this);
}

bool ColliderModel::IsHitWith(const ColliderLine& other) const
{
	return CollisionUtility::IsHit(other, *this);
}

bool ColliderModel::TryCalcPushCapsule(
	const ColliderCapsule& capsule, const VECTOR& pos, VECTOR& outPos,
	int maxTryCnt, float pushDistance, bool isExclude, bool isTarget) const
{
	outPos = CollisionUtility::CalcPushCapsuleModel(
		capsule, *this, pos, maxTryCnt, pushDistance, isExclude, isTarget);
	return true;
}

bool ColliderModel::TryCalcPushLine(
	const ColliderLine& line, float currentPosY, VECTOR& outPos,
	float pushDistance, bool isExclude, bool isTarget) const
{
	outPos = CollisionUtility::CalcPushUpLineModel(
		line, *this, currentPosY, pushDistance, isExclude, isTarget);
	return true;
}

bool ColliderModel::TryCalcCameraPushBack(
	const ColliderSphere& sphere, const VECTOR& startPos, const VECTOR& cameraPos, VECTOR& outPos,
	int maxTryCnt, float pushDistance, bool isExclude, bool isTarget) const
{
	outPos = CollisionUtility::CalcCameraPushBack(
		sphere, *this, startPos, cameraPos, maxTryCnt, pushDistance, isExclude, isTarget);
	return true;
}
