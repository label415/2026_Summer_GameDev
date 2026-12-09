#pragma once
#include <string>
#include <vector>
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
	enum class PART_TAG {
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

	// アニメーション再生速度
	static constexpr float ANIM_SPEED_IDLE = 30.0f;
	static constexpr float ANIM_SPEED_WALK = 30.0f;
	static constexpr float ANIM_SPEED_CHARGE = 50.0f;
	static constexpr float ANIM_SPEED_FLYING = 30.0f;
	static constexpr float ANIM_SPEED_BREATH_ATTACK = 17.0f;
	static constexpr float ANIM_SPEED_HOVER = 30.0f;
	static constexpr float ANIM_SPEED_TAKEOFF = 30.0f;
	static constexpr float ANIM_SPEED_LANDING = 30.0f;
	static constexpr float ANIM_SPEED_DIE = 30.0f;
	static constexpr float ANIM_SPEED_FLYING_ATTACK = 15.0f;
	static constexpr float ANIM_SPEED_ROAR = 30.0f;
	static constexpr float ANIM_SPEED_MELEE_ATTACK = 20.0f;

	// サウンドピッチ
	static constexpr float SE_SPEED_PATROL = 1.2f;

	// エフェクト定数
	static constexpr VECTOR EFFECT_ROAR_SCALE = { 250.0f, 250.0f, 250.0f };
	static constexpr VECTOR EFFECT_CHARGE_SCALE = { 150.0f, 150.0f, 150.0f };
	static constexpr VECTOR EFFECT_BLOOD_SCALE = { 7.5f, 7.5f, 7.5f };

	// AI行動判定閾値
	static constexpr float AI_DIST_NEAR = 800.0f;
	static constexpr float AI_DIST_MID = 1000.0f;
	static constexpr float AI_DIST_FAR = 2000.0f;

	// AI行動確率閾値
	static constexpr int AI_PROB_TAKEOFF = 30;
	static constexpr int AI_PROB_MELEE_IN_NEAR = 40;
	static constexpr int AI_PROB_PATROL_IN_MID = 20;
	static constexpr int AI_PROB_CHARGE_IN_MID = 60;
	static constexpr int AI_PROB_LANDING = 20;

	// 空中ブレス
	static constexpr float FLYING_ATTACK_ANIM_STATE_TIME = 90.0f;
	static constexpr float FLYING_ATTACK_FIRE_STEP = 120.0f;
	static constexpr float FLYING_ATTACK_END_STEP = 180.0f;

	// 地上ブレス
	static constexpr float BREATH_SE2_START_STEP = 24.0f;
	static constexpr float BREATH_SE2_END_STEP = 26.0f;
	static constexpr float BREATH_ATTACK_START_STEP = 27.0f;
	static constexpr float BREATH_ANIM_LOOP_START = 27.0f;
	static constexpr float BREATH_ANIM_LOOP_END = 30.0f;
	static constexpr float BREATH_ATTACK_DURATION = 2.0f;
	static constexpr float BREATH_WEAPON_END_STEP = 40.0f;
	static constexpr float BREATH_ATTACK_END_STEP = 60.0f;

	// 噛みつき攻撃
	static constexpr float MELEE_ATTACK_SE_START_STEP = 20.0f;
	static constexpr float MELEE_MOVE_DIR_LOCK_STEP = 20.0f;

	// 上昇時の上昇速度
	static constexpr float TAKEOFF_SPEED = 690.0f;

	// 口元フレーム
	static constexpr int FRAME_NO_MOUTH = 28;

	// 首・尻尾の半径
	static constexpr float NECK_TAIL_RADIUS = 80.0f;
	// 胴体コライダのY軸オフセット
	static constexpr float BODY_COL_OFFSET_Y = -90.0f;
	// 首・尻尾コライダのY軸オフセット
	static constexpr float NECK_TAIL_COL_OFFSET_Y = -50.0f;

	// プレイヤー攻撃による被ダメージ量
	static constexpr float DAMAGE_HIT_PLAYER_WEAPON = 8.0f;

	// 行動乱数
	static constexpr int STATE_RAND = 100;

	// 行動終了までの最小待機時間・乱数幅
	static constexpr float STATE_MIN_WAIT_TIME = 1.0f;
	static constexpr int STATE_END_RAND = 2;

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

	// 初期出現座標
	static constexpr VECTOR DEFAULT_POS = { 0.0f, 60.0f, 800.0f };

	// モデルの大きさ
	static constexpr float SCALE = 0.4f;
	// モデルの回転調整
	static constexpr VECTOR DEFAULT_LOCAL_ROT =
	{ 0.0f, 180.0f * AsoUtility::DEG2RAD, 0.0f };

	// 地面衝突判定用線分開始
	static constexpr VECTOR COL_LINE_START_LOCAL_POS = { 0.0f, 80.0f, 0.0f };
	// 地面衝突判定用線分終了
	static constexpr VECTOR COL_LINE_END_LOCAL_POS = { 0.0f, -10.0f, 0.0f };

	// 地面衝突判定用カプセル上部球体
	static constexpr VECTOR COL_CAPSULE_TOP_LOCAL_POS = { 0.0f, 110.0f, 300.0f };
	// 地面衝突判定用カプセル下部球体
	static constexpr VECTOR COL_CAPSULE_DOWN_LOCAL_POS = { 0.0f, 110.0f, -300.0f };
	// 地面衝突判定用カプセル球体半径
	static constexpr float COL_CAPSULE_RADIUS = 200.0f;

	// 攻撃判定用カプセル球体半径
	static constexpr float HIT_RADIUS = 50.0f;

	// 胴体衝突判定用カプセル球体半径
	static constexpr float BODY_RADIUS = 100.0f;

	// 最高高度
	static constexpr float MAX_HEIGHT = 500.0f;

	// 噛みつき攻撃判定発生時間
	static constexpr float MELEE_ATTACK_COLLIDER = 22.0f;

	// アニメーションを固定化する座標
	static constexpr VECTOR LOCK_POS = { 0.0f, 2.0f, 0.0f };

	// アニメーションを固定化するフレーム
	static constexpr int LOCK_FRAME_NO = 1;

	// 移動速度(通常)
	static constexpr float SPEED_MOVE = 10.0f;
	// 移動速度(ダッシュ)
	static constexpr float SPEED_DASH = 20.0f;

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

	// ボスの選択距離
	static constexpr float ATTACK_RANGE_DISTANCES[] = { 500.0f, 1000.0f, 1500.0f };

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

	// 被弾後の無敵時間
	static constexpr float INVINCIBLE_TIME = 1.0f;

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
