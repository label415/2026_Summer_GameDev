#pragma once
#include "ColliderBase.h"

class ColliderModel;

class ColliderSphere : public ColliderBase
{
public:

	// スフィア情報
	struct Parame
	{
		VECTOR localPos = { 0.0f, 0.0f, 0.0f };
		float radius = 0.0f;
	};

	// コンストラクタ
	ColliderSphere(
		TAG tag,
		const std::vector<TAG>& targetTags,
		const Transform* follow,
		const VECTOR& localPos,
		float radius,
		int partTag = 0);

	// デストラクタ
	~ColliderSphere(void)override = default;

	// 親Transformからの相対位置を取得
	const VECTOR& GetLocalPos(void) const { return parame_.localPos; }

	// 親Transformからの相対位置をセット
	void SetLocalPos(const VECTOR& localPos) { parame_.localPos = localPos; }

	// ワールド座標を取得
	VECTOR GetPos(void) const { return GetRotPos(parame_.localPos); }

	// 半径
	float GetRadius(void) const { return parame_.radius; }

	// 半径の設定
	void SetRadius(float radius) { parame_.radius = radius; }

	// 衝突判定
	bool IsHit(const ColliderBase& other) const override;
	bool IsHitWith(const ColliderCapsule& other) const override;
	bool IsHitWith(const ColliderModel& other) const override;

protected:

	// デバッグ用描画
	void DrawDebug(int color)override { DrawSphere3D(GetPos(), GetRadius(), DIV_NUM, color, color, false); }

private:

	// デバッグ表示の球体ポリゴン分割数
	static constexpr int DIV_NUM = 6;

	// スフィア情報
	Parame parame_;

};
