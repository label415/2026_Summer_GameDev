#pragma once
#include <memory>
#include <vector>
#include <DxLib.h>
#include "../../../Utility/AsoUtility.h"

class Transform;
class ColliderCapsule;
class ColliderSphere;
class ColliderLine;
class ColliderModel;

class ColliderBase
{
public:

	// 形状
	enum class SHAPE
	{
		NONE,
		LINE,
		SPHERE,
		CAPSULE,
		MODEL,
		BOX
	};

	// 衝突種別
	enum class TAG
	{
		NONE,
		STAGE,
		PLAYER,
		CAMERA,
		ENEMY,
		VIEW_RANGE,
		PLAYER_WEAPON,
		ENEMY_WEAPON,
		GROUND
	};

	// コンストラクタ
	ColliderBase(
		SHAPE shape, TAG tag,
		const std::vector<TAG>& targetTags,
		const Transform* follow,
		int partTag = 0);

	// デストラクタ
	virtual ~ColliderBase(void) = default;

	// 描画
	void Draw(void);

	// 追従先の取得
	const Transform* GetFollow(void) const { return follow_; }

	// 追従先の再設定
	void SetFollow(const Transform* follow) { follow_ = follow; }

	// 形状
	SHAPE GetShape(void) const { return shape_; }

	// 衝突種別
	TAG GetTag(void) const { return tag_; }

	// 各部位衝突種別
	int GetPartTag(void)const { return partTag_; }

	// 当たり判定フラグを設定する
	void SetIsCollider(bool isCollider) { isCollider_ = isCollider; }

	// 当たり判定フラグを取得
	bool GetIsCollider(void)const { return isCollider_; }

	// 行動フラグを設定
	void SetIsAction(bool isAction){ isAction_ = isAction; }

	// 行動フラグを取得
	bool GetIsAction(void)const { return isAction_; }

	// 当たり判定対象タグの判定
	bool IsTargetTag(TAG tag) const
	{
		return std::find(
			targetTags_.begin(),
			targetTags_.end(),
			tag) != targetTags_.end();
	}

	// 衝突したコライダーの解放
	void ClearHitCollider(void);

	// 衝突したコライダーを登録
	void SetHitCollider(std::weak_ptr<ColliderBase> hitCollider)
	{
		hitCollider_.push_back(hitCollider);
	}

	// 衝突したコライダーの取得
	const std::vector<std::weak_ptr<ColliderBase>>& GetHitColliders(void) const { return hitCollider_; }

	// 中心座標を取得
	virtual const VECTOR& GetCenterPos(void) const;

	// ダブルディスパッチによる衝突判定
	virtual bool IsHit(const ColliderBase& other) const = 0;
	virtual bool IsHitWith(const ColliderCapsule&) const { return false; }
	virtual bool IsHitWith(const ColliderSphere&) const { return false; }
	virtual bool IsHitWith(const ColliderLine&) const { return false; }
	virtual bool IsHitWith(const ColliderModel&) const { return false; }

	// ポリモーフィックな押し戻し・押し上げ計算
	virtual bool CalcPushUpAgainst(
		const ColliderBase&, float, VECTOR&,
		float, bool, bool) const { return false; }
	virtual bool CalcPushCapsuleAgainst(
		const ColliderBase&, const VECTOR&, VECTOR&,
		int, float, bool, bool) const { return false; }
	virtual bool TryCalcPushCapsule(
		const ColliderCapsule&, const VECTOR&, VECTOR&,
		int, float, bool, bool) const { return false; }
	virtual bool TryCalcPushLine(
		const ColliderLine&, float, VECTOR&,
		float, bool, bool) const { return false; }
	virtual bool TryCalcCameraPushBack(
		const ColliderSphere&, const VECTOR&, const VECTOR&, VECTOR&,
		int, float, bool, bool) const { return false; }
	virtual VECTOR CalcPushCapsuleFrom(const ColliderCapsule&) const { return AsoUtility::VECTOR_ZERO; }

protected:

	// デバッグ表示の色
	static constexpr int COLOR_VALID = 0xff0000;
	static constexpr int COLOR_INVALID = 0xaaaaaa;

	// 衝突判定対象とするタグ一覧
	std::vector<TAG> targetTags_;

	// 追従先
	const Transform* follow_;

	// 形状
	SHAPE shape_;

	// 衝突種別
	TAG tag_;

	// 各部位のタグ番号
	int partTag_;

	// 有効フラグ
	bool isCollider_;

	// 行動フラグ
	bool isAction_;

	// 衝突した当たり判定
	std::vector<std::weak_ptr<ColliderBase>> hitCollider_;

	// ローカル座標をワールド座標に変換
	VECTOR GetRotPos(const VECTOR& localPos) const;

	// デバッグ用描画
	virtual void DrawDebug(int color) = 0;

};
