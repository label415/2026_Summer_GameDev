#pragma once
#include "WeaponBase.h"

class Transform;
class ColliderSphere;

class WeaponFireball : public WeaponBase
{
public:

	// 攻撃エフェクト
	enum class EFFECT_TYPE
	{
		NONE,
		BULLET,
		EXPLOSION,
	};

	// コンストラクタ
	WeaponFireball(
		const Transform& followTransform,
		const VECTOR moveDir, int followFrameId);

	// デストラクタ
	~WeaponFireball(void)override = default;

	// リソースロード
	void Load(void)override {}

	// 更新
	void Update(void)override;

	// 描画
	void Draw(void)override;

	// 解放
	void Release(void)override;

	// 衝突判定の有効化・無効化
	void SetCollider(void)override;
	void ClearCollider(void)override;

	// 発射処理（向きと位置をセットして開始）
	void Shot(const VECTOR& dir)override;

protected:

	// 最小衝突判定用カプセル球体半径
	static constexpr float MIN_RADIUS = 50.0f;

	// 最大衝突判定用カプセル球体半径
	static constexpr float MAX_RADIUS = 1100.0f;

	// モデル設定
	void InitResource(void)override {}

	// 大きさ、回転、座標の初期化
	void InitTransform(void)override {}

	// 衝突判定の初期化
	void InitCollider(void)override;

	// アニメーションの初期化
	void InitAnimation(void)override {}

	// 初期化後の個別処理
	void InitPost(void)override;

private:

	// 移動スピード
	static constexpr float SPEED = 30.0f;

	// 球体半径増加量
	static constexpr float RADIUS_INCREASE = 50.0f;

	// エフェクトタイプ
	EFFECT_TYPE effectType_;

	// 再生中エフェクトハンドル
	int effHandle_;

	// 移動方向
	VECTOR moveDir_;

	// 前フレームの座標
	VECTOR prePos_;

	// 移動スピード
	float moveSpeed_;

	// 衝突判定用カプセル球体半径
	float radius_;

	// 武器コライダー
	std::shared_ptr<ColliderSphere> sphereCollider_;

	// 移動処理
	void Move(void);

	// エフェクト切り替え
	void ChangeEffect(EFFECT_TYPE effectType);

};
