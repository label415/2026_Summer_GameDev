#pragma once
#include "CharacterBase.h"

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

	// 部位のカプセルフレーム
	struct FramePair {
		// 部位タグ
		PART_TAG partTag;
		// 上部フレーム番号
		int top;
		// 下部フレーム番号
		int down;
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

	// パラメータ変数（JSON読み込み）
	VECTOR defaultPos_ = { 0.0f, 60.0f, 800.0f };
	float scale_ = 0.4f;
	VECTOR defaultLocalRot_ = { 0.0f, 180.0f * AsoUtility::DEG2RAD, 0.0f };
	float maxHeight_ = 500.0f;

	float damageHitPlayerWeapon_ = 8.0f;
	float invincibleTime_ = 1.0f;
	float takeoffSpeed_ = 690.0f;
	float speedMove_ = 10.0f;
	float speedDash_ = 20.0f;

	float animSpeedIdle_ = 30.0f;
	float animSpeedWalk_ = 30.0f;
	float animSpeedCharge_ = 50.0f;
	float animSpeedFlying_ = 30.0f;
	float animSpeedBreathAttack_ = 17.0f;
	float animSpeedHover_ = 30.0f;
	float animSpeedTakeoff_ = 30.0f;
	float animSpeedLanding_ = 30.0f;
	float animSpeedDie_ = 30.0f;
	float animSpeedFlyingAttack_ = 15.0f;
	float animSpeedRoar_ = 30.0f;
	float animSpeedMeleeAttack_ = 20.0f;
	int lockFrameNo_ = 1;
	VECTOR lockPos_ = { 0.0f, 2.0f, 0.0f };

	float aiDistNear_ = 800.0f;
	float aiDistMid_ = 1000.0f;
	float aiDistFar_ = 2000.0f;
	int aiProbTakeoff_ = 30;
	int aiProbMeleeInNear_ = 40;
	int aiProbPatrolInMid_ = 20;
	int aiProbChargeInMid_ = 60;
	int aiProbLanding_ = 20;
	int stateRand_ = 100;
	float stateMinWaitTime_ = 1.0f;
	int stateEndRand_ = 2;
	std::vector<float> attackRangeDistances_ = { 500.0f, 1000.0f, 1500.0f };

	float flyingAttackAnimStateTime_ = 90.0f;
	float flyingAttackFireStep_ = 120.0f;
	float flyingAttackEndStep_ = 180.0f;
	float breathSe2StartStep_ = 24.0f;
	float breathSe2EndStep_ = 26.0f;
	float breathAttackStartStep_ = 27.0f;
	float breathAnimLoopStart_ = 27.0f;
	float breathAnimLoopEnd_ = 30.0f;
	float breathAttackDuration_ = 2.0f;
	float breathWeaponEndStep_ = 40.0f;
	float breathAttackEndStep_ = 60.0f;
	float meleeAttackSeStartStep_ = 20.0f;
	float meleeMoveDirLockStep_ = 20.0f;
	float meleeAttackCollider_ = 22.0f;

	VECTOR colLineStartLocalPos_ = { 0.0f, 80.0f, 0.0f };
	VECTOR colLineEndLocalPos_ = { 0.0f, -10.0f, 0.0f };
	VECTOR colCapsuleTopLocalPos_ = { 0.0f, 110.0f, 300.0f };
	VECTOR colCapsuleDownLocalPos_ = { 0.0f, 110.0f, -300.0f };
	float colCapsuleRadius_ = 200.0f;
	float hitRadius_ = 50.0f;
	float bodyRadius_ = 100.0f;
	float neckTailRadius_ = 80.0f;
	float bodyColOffsetY_ = -90.0f;
	float neckTailColOffsetY_ = -50.0f;

	float seSpeedPatrol_ = 1.2f;
	int frameNoMouth_ = 28;
	VECTOR effectRoarScale_ = { 250.0f, 250.0f, 250.0f };
	VECTOR effectChargeScale_ = { 150.0f, 150.0f, 150.0f };
	VECTOR effectBloodScale_ = { 7.5f, 7.5f, 7.5f };

	// 各部位のフレーム
	static constexpr FramePair ENEMY_CAPSULE_FRAMES[] =
	{
		// 胴体
		{ PART_TAG::BODY, 1, 8 },
		// 首上
		{ PART_TAG::NECK, 10, 14 },
		// 頭
		{ PART_TAG::HEAD, 15, 30 },
		// 尻尾
		{ PART_TAG::TAIL, 117, 125 }, { PART_TAG::TAIL, 125, 132 },
		// 手
		{ PART_TAG::HAND, 75, 76 }, { PART_TAG::HAND, 37, 38 },
		// 足
		{ PART_TAG::LEG, 2, 4 }, { PART_TAG::LEG, 111, 113 }
	};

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

	// JSONからパラメータを読み込む
	void LoadParam(void);

};
