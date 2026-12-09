#include <algorithm>
#include "../../Object/Common/Collider/ColliderBase.h"
#include "../../Object/Common/Collider/ColliderLine.h"
#include "../../Object/Common/Transform.h"
#include "CollisionManager.h"

CollisionManager::CollisionManager(void)
{
}

void CollisionManager::Update(void)
{
	activeColliders_.clear();
	stageColliders_.clear();

	// 有効期限切れを除外しつつ、有効なコライダーを1回だけlockし、結果クリアとステージキャッシュを行う
	size_t writeIdx = 0;
	for (size_t i = 0; i < colliders_.size(); ++i)
	{
		auto locked = colliders_[i].lock();
		if (!locked)
		{
			continue;
		}
		colliders_[writeIdx++] = colliders_[i];
		locked->ClearHitCollider();
		if (!locked->GetIsCollider())
		{
			continue;
		}
		activeColliders_.push_back(locked);
		if (locked->GetShape() == ColliderBase::SHAPE::MODEL
			&& locked->GetTag() == ColliderBase::TAG::STAGE)
		{
			stageColliders_.push_back(locked.get());
		}
	}
	colliders_.resize(writeIdx);

	// 有効コライダーが2未満なら衝突しない
	if (activeColliders_.size() < 2)
	{
		return;
	}

	// 総当たり判定（外側ループはlock済みshared_ptrを再利用）
	const size_t count = activeColliders_.size();
	for (size_t i = 0; i < count; ++i)
	{
		const auto& colA = activeColliders_[i];
		for (size_t j = i + 1; j < count; ++j)
		{
			const auto& colB = activeColliders_[j];

			// お互いが対象タグに含まれているか確認
			if (!CanCollide(*colA, *colB))
			{
				continue;
			}

			// 判定および結果の格納
			ResolveCollision(colA, colB);
		}
	}
}

void CollisionManager::DrawDebug(void)
{
#ifdef _DEBUG
	// デバッグ時は有効な全コライダーの形状を描画
	for (auto& collider : colliders_)
	{
		auto locked = collider.lock();
		if (locked && locked->GetIsCollider())
		{
			locked->Draw();
		}
	}
#endif
}

bool CollisionManager::CanCollide(
	const ColliderBase& a,
	const ColliderBase& b) const
{
	// どちらかの衝突対象となっているとき実行
	return a.IsTargetTag(b.GetTag())
		|| b.IsTargetTag(a.GetTag());
}

bool CollisionManager::IsPlayerVsEnemyWeapon(
	const ColliderBase& a,
	const ColliderBase& b) const
{
	return (a.GetTag() == ColliderBase::TAG::PLAYER
			&& b.GetTag() == ColliderBase::TAG::ENEMY_WEAPON)
		|| (b.GetTag() == ColliderBase::TAG::PLAYER
			&& a.GetTag() == ColliderBase::TAG::ENEMY_WEAPON);
}

void CollisionManager::ResolveCollision(
	const std::shared_ptr<ColliderBase>& colA,
	const std::shared_ptr<ColliderBase>& colB)
{
	// 抽象基底経由のダブルディスパッチで衝突判定
	if (!colA->IsHit(*colB))
	{
		return;
	}

	// プレイヤーと敵武器の接触時は壁による遮蔽チェックを行う
	if (IsPlayerVsEnemyWeapon(*colA, *colB)
		&& colA->GetFollow() != nullptr
		&& colB->GetFollow() != nullptr
		&& CheckWallOcclusion(colA->GetFollow()->pos, colB->GetFollow()->pos))
	{
		return;
	}

	// 対象タグに含まれていたら格納
	if (colA->IsTargetTag(colB->GetTag()))
	{
		colA->SetHitCollider(colB);
	}

	// 対象タグに含まれていたら格納
	if (colB->IsTargetTag(colA->GetTag()))
	{
		colB->SetHitCollider(colA);
	}
}

bool CollisionManager::CheckWallOcclusion(const VECTOR& start, const VECTOR& end)
{
	if (stageColliders_.empty())
	{
		return false;
	}

	// プレイヤーと敵の間の直線を結ぶ一時的な線コライダーを生成
	const std::vector<ColliderBase::TAG> targetTags = { ColliderBase::TAG::STAGE };
	ColliderLine tempLine(
		ColliderBase::TAG::NONE,
		targetTags, nullptr, start, end);

	// キャッシュ済みのステージコライダーとのみ交差を判定
	for (const ColliderBase* stageCol : stageColliders_)
	{
		if (tempLine.IsHit(*stageCol))
		{
			return true;
		}
	}
	return false;
}

void CollisionManager::Release(void)
{
	// 登録されているコライダー参照配列を解放
	colliders_.clear();
	activeColliders_.clear();
	stageColliders_.clear();
}
