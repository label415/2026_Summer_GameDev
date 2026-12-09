#pragma once
#include <DxLib.h>
#include "../ActorBase.h"

class Transform;

class WeaponBase : public ActorBase
{
public:

	// 武器種別
	enum class WEAPON_TYPE
	{
		BLADE,
		BREATH,
		FIREBALL,
		MAX
	};

	// コンストラクタ
	WeaponBase(WEAPON_TYPE weaponType, const Transform& followTransform, int followFrameId);

	// デストラクタ
	~WeaponBase(void)override = default;

	// 更新
	void Update(void)override;

	// 衝突判定の設定
	virtual void SetCollider(void) = 0;

	// 衝突判定のクリア
	virtual void ClearCollider(void) = 0;

	// 衝突判定の終了・開始時に呼ばれる処理
	virtual void SetIsAttack(bool) {}

	// 終了フラグの設定
	virtual void SetIsEnd(bool) {}

	// 移動方向の設定
	virtual void SetMoveDir(const VECTOR&) {}

	// 発射処理
	virtual void Shot(const VECTOR&) {}

	// 武器種
	WEAPON_TYPE GetWeaponType(void) const { return weaponType_; }

protected:

	// 武器種
	WEAPON_TYPE weaponType_;

	// 追従先Transform
	const Transform& followTransform_;

	// 追従先のフレームに対する相対座標
	VECTOR localPos_;

	// 追従先のフレームに対する相対回転
	VECTOR localRot_;

	// 追従対象のフレームID
	int followFrameId_;

};
