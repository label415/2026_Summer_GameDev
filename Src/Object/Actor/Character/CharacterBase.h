#pragma once
#include <functional>
#include <map>
#include "../../Common/AnimationController.h"
#include "../Weapon/WeaponBase.h"
#include "../ActorBase.h"

class CharacterBase :
	public ActorBase
{
public:

	// コンストラクタ
	CharacterBase(void);

	// デストラクタ
	~CharacterBase(void)override = default;

	// 更新
	void Update(void)override;

	// 描画
	void Draw(void)override;

	// 解放
	void Release(void)override;

	// 追尾対象の設定
	void SetTargetPos(const VECTOR* targetTrans) { targetPos_ = targetTrans; }

	// 追尾対象の取得
	const VECTOR* GetTargetPos(void) const { return targetPos_; }

	// 無敵状態かどうかを取得
	bool GetIsInvincible(void) const { return isInvincible_; }

	// 死亡演出タイム取得
	float GetDeathAnimTime(void) const { return deathAnimationTime_; }

	// 現在の状態ID取得
	int GetState(void) const { return state_; }

	// 所有武器一覧取得
	const std::vector<std::unique_ptr<WeaponBase>>& GetWeapons(void) const { return weapons_; }

	// HPモデル情報取得・操作
	float GetHp(void) const { return hp_; }
	float GetMaxHp(void) const { return maxHp_; }
	float GetHpRate(void) const { return (maxHp_ > 0.0f && hp_ > 0.0f) ? (hp_ / maxHp_) : 0.0f; }
	bool GetIsDead(void) const { return hp_ <= 0.0f; }
	void TakeDamage(float amount);
	void HealHp(float amount);

protected:

	// デフォルト最大HP
	static constexpr float DEFAULT_MAX_HP = 100.0f;

	// 最大落下速度
	static constexpr float MAX_FALL_SPEED = -30.0f;

	// 衝突時の押し戻し試行回数
	static constexpr int CNT_TRY_COLLISION = 20;
	// 衝突時の押し戻し量
	static constexpr float COLLISION_BACK_DIS = 1.0f;

	// 回転の球面線形補間率
	static constexpr float ROT_SLERP_RATE = 0.2f;
	// 落下判定の内積しきい値
	static constexpr float FALL_DOT_THRESHOLD = 0.9f;
	// 地面押し上げオフセット量
	static constexpr float GROUND_PUSH_UP_OFFSET = 2.0f;

	// 死亡時のフェード進行速度
	static constexpr float DIE_FADE_SPEED = 0.3f;
	// 死亡ステート完了し終了遷移する閾値
	static constexpr float DIE_END_THRESHOLD = 1.8f;

	// HPモデル値
	float hp_;
	float maxHp_;

	// 再生中エフェクトハンドル
	int effHandle_;

	// 無敵状態管理
	bool isInvincible_;
	float invincibleTimer_;

	// 死亡演出時間
	float deathAnimationTime_;

	// アニメーションコントローラ
	std::unique_ptr<AnimationController> animationController_;

	// 武器
	std::vector<std::unique_ptr<WeaponBase>> weapons_;

	// 現在の状態ID
	int state_;

	// 状態遷移初期処理・更新ハンドラ
	std::map<int, std::function<void(void)>> stateChanges_;
	std::function<void(void)> stateUpdate_;

	// 追尾対象のTransform
	const VECTOR* targetPos_;

	// 移動方向
	VECTOR moveDir_;

	// 移動量
	VECTOR movePow_;

	// 移動前の座標
	VECTOR prevPos_;

	// ジャンプ量
	VECTOR jumpPow_;

	// 移動スピード
	float moveSpeed_;

	// ジャンプの入力受付時間
	float stepJump_;

	// ジャンプ判定
	bool isJump_;

	// 初期化後の共通後処理
	void InitPost(void)override;

	// 登録済み状態へ遷移し、初期処理を実行
	void ChangeState(int state);

	// 更新処理（派生クラス個別）
	virtual void UpdateProcess(void) = 0;

	// 更新後処理（派生クラス個別）
	virtual void UpdateProcessPost(void) {}

	// 所有武器の一括読み込み・更新
	void LoadWeapons(void);
	void UpdateWeapons(void);

	// 再生中エフェクトの座標同期・停止
	void SyncEffectPos(void) const;
	void StopEffect(void);

	// 無敵タイマーの減算更新
	void UpdateInvincibleTimer(void);

	// 死亡演出フェード時間の進行（終了閾値超過でtrue）
	bool AdvanceDeathFade(void);

	// 移動方向に応じた遅延回転
	void DelayRotate(void);

	// 重力計算
	void CalcGravityPow(void);

	// ターゲット方向の取得
	VECTOR GetTargetDir(void);

	// 移動・衝突応答更新
	void UpdateHitCollider(void)override;

	// 落下中かどうか判定
	bool IsFalling(void) const;

	// カプセル押し戻し対象か判定
	virtual bool ShouldPushCapsule(const ColliderBase&) const { return true; }

	// 重力による地面衝突判定
	void CollisionGravity(void);

	// カプセル衝突判定
	virtual void CollisionCapsule(void);

	// キャラクター移動量の無効
	void SetFrameUserLocalPos(VECTOR localPos, int frameNo);

};
