#pragma once
#include <vector>
#include <string>
#include "ColliderBase.h"

class ColliderModel : public ColliderBase
{
public:

	// コンストラクタ
	ColliderModel(
		TAG tag, const std::vector<TAG>& targetTags,
		const Transform*, int partTag = 0);

	// デストラクタ
	~ColliderModel(void)override = default;

	// 指定された文字を含むフレームを衝突判定から除外
	void AddExcludeFrameId(const std::wstring& name);

	// 衝突判定から除外するフレームをクリアする
	void ClearExcludeFrame(void);

	// 除外フレーム判定
	bool IsExcludeFrame(int frameIdx) const;

	// 指定された文字を含むフレームを衝突判定対象とする
	void AddTargetFrameId(const std::wstring& name);

	// 衝突判定の対象するフレームをクリアする
	void ClearTargetFrame(void);

	// 対象フレーム判定
	bool IsTargetFrame(int frameIdx) const;

	// 衝突判定
	bool IsHit(const ColliderBase& other) const override;
	bool IsHitWith(const ColliderCapsule& other) const override;
	bool IsHitWith(const ColliderSphere& other) const override;
	bool IsHitWith(const ColliderLine& other) const override;

	// 押し戻し・押し上げ計算
	bool TryCalcPushCapsule(
		const ColliderCapsule& capsule, const VECTOR& pos, VECTOR& outPos,
		int maxTryCnt, float pushDistance, bool isExclude, bool isTarget) const override;
	bool TryCalcPushLine(
		const ColliderLine& line, float currentPosY, VECTOR& outPos,
		float pushDistance, bool isExclude, bool isTarget) const override;
	bool TryCalcCameraPushBack(
		const ColliderSphere& sphere, const VECTOR& startPos, const VECTOR& cameraPos, VECTOR& outPos,
		int maxTryCnt, float pushDistance, bool isExclude, bool isTarget) const override;

protected:

	// 衝突判定から除外するフレーム番号
	std::vector<int> excludeFrameIds_;

	// 衝突判定の対象とするフレーム番号
	std::vector<int> targetFrameIds_;

	// デバッグ用描画
	void DrawDebug(int)override {}

};
