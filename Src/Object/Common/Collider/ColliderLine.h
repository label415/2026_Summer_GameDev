#pragma once
#include "ColliderBase.h"

class Transform;
class ColliderModel;

class ColliderLine : public ColliderBase
{
public:

	// ライン情報
	struct Parame
	{
		VECTOR localPosStart = { 0.0f, 0.0f, 0.0f };
		VECTOR localPosEnd = { 0.0f, 0.0f, 0.0f };
	};

	// コンストラクタ
	ColliderLine(
		TAG tag, const std::vector<TAG>& targetTags, const Transform* follow,
		const VECTOR& localPosStart, const VECTOR& localPosEnd, int partTag = 0);

	// デストラクタ
	~ColliderLine(void)override = default;

	// ローカル座標での設定
	void SetLocalPosStart(const VECTOR& pos) { parame_.localPosStart = pos; }
	void SetLocalPosEnd(const VECTOR& pos) { parame_.localPosEnd = pos; }

	// ローカル座標の取得
	const VECTOR& GetLocalPosStart(void) const { return parame_.localPosStart; }
	const VECTOR& GetLocalPosEnd(void) const { return parame_.localPosEnd; }
	// ワールド座標の取得
	VECTOR GetPosStart(void) const;
	VECTOR GetPosEnd(void) const;

	// ラインコライダーの長さの取得
	float GetLineLength(void) const { return VSize(VSub(GetPosEnd(), GetPosStart())); }

	// 衝突判定
	bool IsHit(const ColliderBase& other) const override;
	bool IsHitWith(const ColliderModel& other) const override;
	bool CalcPushUpAgainst(
		const ColliderBase& other, float currentPosY, VECTOR& outPos,
		float pushDistance, bool isExclude, bool isTarget) const override;

protected:

	// デバッグ用描画
	void DrawDebug(int color)override;

private:

	// デバッグ表示の球体半径
	static constexpr float RADIUS = 5.0f;

	// デバッグ表示の球体ポリゴン分割数
	static constexpr int DIV_NUM = 6;

	// ライン情報
	Parame parame_;

};
