#pragma once
#include "CharacterBase.h"
#include "EnemyDragonData.h"

class ColliderCapsule;

class EnemyDragon : public CharacterBase
{
public:

	// 状態
	enum class STATE
	{
		NONE,			// 何もなし
		THINK,			// 思考
		IDLE,			// 待機
		ROAR,			// 咆哮
		CHARGE,			// 突進
		PATROL,			// 探索
		FLYING,			// 飛行中
		FALLING_ATTACK, // 落下攻撃
		FLYING_ATTACK,	// 空中火球攻撃
		BREATH_ATTACK,	// 地上ブレス
		MELEE_ATTACK,	// 噛みつき攻撃
		HOVER,			// 空中停止
		TAKEOFF,		// 上昇
		LANDING,		// 降下
		DEAD,			// 死亡
		END				// 終了
	};

	// 行動属性
	enum class ATTRIBUTE
	{
		NONE,
		ABOVE_GROUND,
		AIR
	};

	// アニメーション種別
	enum class ANIM_TYPE
	{
		ROAR = 1,
		IDLE = 8,
		WALK = 13,
		CHARGE = 13,
		FLYING = 5,
		FALLING_ATTACK = 2,
		FLYING_ATTACK = 6,
		BREATH_ATTACK = 4,
		MELEE_ATTACK = 2,
		HOVER = 7,
		LANDING = 11,
		TAKEOFF = 12,
		DIE = 3
	};

	// 各部位のタグ
	enum class PART_TAG
	{
		HEAD,
		TAIL,
		BODY,
		HAND,
		LEG,
		NECK,
	};

	// コンストラクタ
	EnemyDragon(void);

	// デストラクタ
	~EnemyDragon(void)override = default;

	// ロード
	void Load(void)override;

	// 状態取得
	STATE GetState(void) const { return static_cast<STATE>(state_); }

protected:

	// ロード完了後のモデル複製・設定
	void InitResource(void)override;

	// 大きさ、回転、座標の初期化
	void InitTransform(void)override;

	// コライダー初期化
	void InitCollider(void)override;

	// アニメーション初期化
	void InitAnimation(void)override;

	// その他初期化
	void InitPost(void)override;

	// 毎フレームの主更新処理
	void UpdateProcess(void)override;

	// 地面とのカプセル押し戻し対象判定
	bool ShouldPushCapsule(const ColliderBase& col) const override;

	// 当たり判定衝突時の更新処理
	void UpdateHitCollider(void)override;

private:

	// パラメータデータ
	EnemyDragonData data_;

	// 選択距離の最大インデックス
	// ボスの選択距離定数は attackRangeDistances_ へ移動

	// 属性
	ATTRIBUTE attribute_;

	// 攻撃時間
	float attackCnt_;

	// 更新ステップ
	float step_;

	// 行動遷移
	void ChangeState(STATE state);

	// 各ステート初期化ハンドラ
	void ChangeStateNone(void);
	void ChangeStateThink(void);
	void ChangeStateIdle(void);
	void ChangeStateRoar(void);
	void ChangeStateCharge(void);
	void ChangeStatePatrol(void);
	void ChangeStateFlying(void);
	void ChangeStateFallingAttack(void);
	void ChangeStateFlyingAttack(void);
	void ChangeStateBreathAttack(void);
	void ChangeStateMeleeAttack(void);
	void ChangeStateHover(void);
	void ChangeStateTakeOff(void);
	void ChangeStateLanding(void);
	void ChangeStateDead(void);
	void ChangeStateEnd(void);

	// 各ステート更新ハンドラ
	void UpdateNone(void) {}
	void UpdateThink(void);
	void UpdateIdle(void);
	void UpdateRoar(void);
	void UpdateCharge(void);
	void UpdatePatrol(void);
	void UpdateFallingAttack(void);
	void UpdateFlying(void);
	void UpdateFlyingAttack(void);
	void UpdateBreathAttack(void);
	void UpdateMeleeAttack(void);
	void UpdateHover(void);
	void UpdateTakeOff(void);
	void UpdateLanding(void);
	void UpdateDead(void);
	void UpdateEnd(void);

	// コライダートランスフォーム
	Transform colTransform_;

	// 各部位の当たり判定カプセル（ボーン追従更新用）
	std::vector<std::shared_ptr<ColliderCapsule>> bodyCapsules_;

	// 前回の移動方向
	VECTOR preMoveDir_;

	// 被ダメージ適用処理
	void ApplyDamage(const VECTOR& hitPos, float damageAmount);

	// 部位カプセルのボーン座標・攻撃判定更新
	void UpdateBodyColliders(bool isAction);

	// 地上・空中の次状態選択
	STATE SelectGroundState(float diff) const;
	STATE SelectAirState(float diff) const;

	// 口元からターゲット方向へ火球を発射
	void FireFireballAtTarget(void);

	// ターゲットへの接近移動と距離による状態遷移
	void UpdateApproachTarget(float speed, STATE nextState);

	// 指定種別の武器を取得
	WeaponBase* FindWeapon(WeaponBase::WEAPON_TYPE type) const;

};
