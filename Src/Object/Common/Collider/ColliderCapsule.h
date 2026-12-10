#pragma once
#include "ColliderBase.h"

class Transform;

class ColliderCapsule : public ColliderBase
{
public:

	// カプセル情報
	struct Parame
	{
		VECTOR localPosTop = { 0.0f, 0.0f, 0.0f };
		VECTOR localPosDown = { 0.0f, 0.0f, 0.0f };
		float radius = 0.0f;
	};

	// コンストラクタ
	ColliderCapsule(
		TAG tag,
		const std::vector<TAG>& targetTags,
		const Transform* follow,
		const VECTOR& localPosTop,
		const VECTOR& localPosDown,
		float radius, int partTag = 0);

	// デストラクタ
	~ColliderCapsule(void)override = default;

	// 親Transformからの相対位置を取得
	const VECTOR& GetLocalPosTop(void) const { return parame_.localPosTop; }
	const VECTOR& GetLocalPosDown(void) const { return parame_.localPosDown; }

	// 親Transformからの相対位置をセット
	void SetLocalPosTop(const VECTOR& pos) { parame_.localPosTop = pos; }
	void SetLocalPosDown(const VECTOR& pos) { parame_.localPosDown = pos; }

	// ワールド座標を取得
	VECTOR GetPosTop(void) const { return GetRotPos(parame_.localPosTop); }
	VECTOR GetPosDown(void) const { return GetRotPos(parame_.localPosDown); }
	// 半径
	float GetRadius(void) const { return parame_.radius; }
	void SetRadius(float radius) { parame_.radius = radius; }

	// 高さ
	float GetHeight(void) const { return parame_.localPosTop.y; }

	// カプセルの中心座標
	const VECTOR& GetCenterPos(void) const override;

	// 衝突判定
	bool IsHit(const ColliderBase& other) const override;
	bool IsHitWith(const ColliderCapsule& other) const override;
	bool IsHitWith(const ColliderSphere& other) const override;
	bool IsHitWith(const ColliderModel& other) const override;
	bool CalcPushCapsuleAgainst(
		const ColliderBase& other, const VECTOR& pos, VECTOR& outPos,
		int maxTryCnt, float pushDistance, bool isExclude, bool isTarget) const override;
	VECTOR CalcPushCapsuleFrom(const ColliderCapsule& other) const override;

protected:

	// デバッグ用描画
	void DrawDebug(int color)override;

private:

	// カプセル情報
	Parame parame_;

	// デバッグ描画用定数
	static constexpr int DEBUG_SPHERE_DIV_NUM = 5;
	static constexpr float DEBUG_CENTER_SPHERE_RADIUS = 5.0f;
	static constexpr int DEBUG_CENTER_SPHERE_DIV_NUM = 10;

};
