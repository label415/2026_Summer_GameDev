#pragma once
#include "CharacterBase.h"

class Camera;
class WeaponBase;
class ColliderCapsule;
class ColliderLine;

class Player : public CharacterBase
{
public:

	// アニメーションタイプ
	enum class ANIM_TYPE
	{
		IDLE,
		RUN,
		FAST_RUN,
		ROLLING,
		ATTACK_1,
		ATTACK_2,
		ATTACK_3,
		EVASION,
		DOWN,
		UP,
		RECOVERY,
	};

	// プレイヤー状態
	enum class STATE
	{
		NONE,
		IDLE,
		RUN,
		FAST_RUN,
		ATTACK,
		EVASION,
		DOWN,
		UP,
		RECOVERY,
		DIE,
		END,
	};

	// 攻撃コンボ状態
	enum class STATE_ATTACK_COMBO
	{
		COMBO_1,
		COMBO_2,
		COMBO_3,
		MAX
	};

	// 攻撃コンボ制御
	struct AttackCombo
	{
		// アニメーション種別
		ANIM_TYPE animType = ANIM_TYPE::IDLE;
		// コンボ受付開始ステップ
		float stepInputStart = 0.0f;
		// コンボ受付終了ステップ
		float stepInputEnd = 0.0f;
		// 衝突判定開始ステップ
		float stepCollisionStart = 0.0f;
		// 衝突判定終了ステップ
		float stepCollisionEnd = 0.0f;
		// アニメーション割り込みステップ
		float stepInterrupt = 0.0f;
		// 移動入力時の移動速度
		float moveSpeed = 0.0f;
		// 次のコンボ状態
		STATE_ATTACK_COMBO nextCombo = STATE_ATTACK_COMBO::MAX;
		// 次のコンボに必要なアクション
		std::function<bool(void)> actionNextCombo = nullptr;
		// 次のコンボに繋げるか
		bool isNextCombo = false;
		// ノックバックするか
		bool isKnockBack = false;
		// 追加の初期処理
		std::function<void(void)> extraInit = nullptr;
		// 追加の更新処理
		std::function<void(void)> extraUpdate = nullptr;
		// 追加の割込条件
		std::function<bool(AttackCombo&)> isExtraInterrupt = nullptr;
		// 追加の終了条件
		std::function<bool(void)> isExtraEnd = nullptr;

		// コンボ受付有効ステップ
		bool IsValidCombo(float animStep) const
		{
			return animStep > stepInputStart
				&& animStep < stepInputEnd;
		}

		// 衝突判定有効ステップ
		bool IsValidCollision(float animStep) const
		{
			return animStep > stepCollisionStart
				&& animStep < stepCollisionEnd;
		}

		// 割り込み有効ステップ
		bool IsValidInterrupt(float animStep) const
		{
			return animStep > stepInterrupt;
		}

	};

	// コンストラクタ
	Player(void);

	// デストラクタ
	~Player(void)override = default;

	// プレイヤーリソースロード
	void Load(void)override;

	// 状態を取得
	STATE GetState(void) const { return static_cast<STATE>(state_); }

	// スタミナ割合を取得（0.0f～1.0f）
	float GetStRate(void) const;

	// 回復ボトル所持数を取得
	int GetRecoveryBottleCnt(void) const { return recoveryBottleCount_; }

protected:

	// ロード完了後のモデル複製・設定
	void InitResource(void)override;

	// 大きさ、回転、座標のトランスフォーム初期化
	void InitTransform(void)override;

	// コライダー（線分・カプセル）の初期化
	void InitCollider(void)override;

	// アニメーションコントローラーの構築とアニメーション登録
	void InitAnimation(void)override;

	// ロード後のコンボパラメータや内部変数の初期化
	void InitPost(void)override;

	// プレイヤーの主更新処理
	void UpdateProcess(void)override;

	// プレイヤー更新後の後処理
	void UpdateProcessPost(void)override;

	// 当たり判定衝突時の更新処理
	void UpdateHitCollider(void)override;

private:

	// パラメータ変数（JSON読み込み）
	VECTOR initialPos_ = { 0.0f, 0.0f, -1000.0f };
	float angleAxisY_ = 180.0f;
	float avoidanceAngleAxisY_ = 100.0f;

	float maxSt_ = 100.0f;
	float minSt_ = -15.0f;
	float recoveryStSpeed_ = 20.0f;
	float consumptionStFastRun_ = 20.0f;
	float consumptionStEvasion_ = 40.0f;
	float consumptionStAttack_ = 23.0f;
	float staminaCoolTime_ = 2.0f;
	float invincibleTime_ = 2.0f;
	float healHpAmount_ = 40.0f;
	int initialRecoveryBottleCount_ = 6;
	int consumeRecoveryBottleCount_ = 1;

	float speedMove_ = 8.0f;
	float speedDash_ = 12.0f;
	float speedEvasion_ = 16.0f;


	float rotTargetSlerpRate_ = 0.1f;
	float attackStepLerpRate_ = 0.2f;



	float damageEnemyBody_ = 20.0f;
	float damageEnemyWeapon_ = 35.0f;


	// アニメーションスピード
	std::map<int, float> animSpeed_;
	int lockFrameNo_ = 0;
	VECTOR lockPos1_ = { 0.0f, 78.0f, 0.0f };
	VECTOR lockPos2_ = { 0.0f, 20.0f, 0.0f };
	VECTOR lockPos4_ = { 0.0f, 30.0f, 0.0f };
	float upLockPosYAdd_ = 0.7f;

	// コライダーのパラメータ
	ColliderCapsule::Parame capsuleParam_;
	ColliderLine::Parame lineParam_;

	float attackSeTriggerStep_ = 10.0f;
	float recoveryTriggerStep_ = 10.0f;
	int weaponAttachFrameNo_ = 48;
	int hitEffectFrameNo_ = 2;
	VECTOR effectBloodScale_ = { 5.0f, 5.0f, 5.0f };
	float effectRecoveryScale_ = 10.0f;
	float effectRecoveryOffsetY_ = 100.0f;

	// 攻撃コンボデータ
	std::map<STATE_ATTACK_COMBO, AttackCombo> atkComboData_;

	// JSONからパラメータを読み込む
	void LoadParam(void);

	// 本体カプセルコライダー
	std::shared_ptr<ColliderCapsule> capsuleCollider_;
	// 初期角度を保存
	Quaternion lastQrot_;
	// 現在の攻撃コンボ状態
	STATE_ATTACK_COMBO stateAtkCombo_;
	// 攻撃コンボの更新ステップ
	bool isComboNext_;
	// アニメーションを固定化する座標
	VECTOR animLockPos_;
	// スタミナ回復時間
	float stRecoverTime_;
	// スタミナモデル値
	float st_;
	// 回復ボトル所持数モデル値
	int recoveryBottleCount_;

	// 状態遷移
	void ChangeState(STATE state);

	// 各ステート初期処理ハンドラ
	void ChangeStateIdle(void);
	void ChangeStateRun(void);
	void ChangeStateFastRun(void);
	void ChangeStateAttack(void);
	void ChangeStateEvasion(void);
	void ChangeStateDown(void);
	void ChangeStateUp(void);
	void ChangeStateRecovery(void);
	void ChangeStateDie(void);
	void ChangeStateEnd(void);

	// 各ステート更新ハンドラ
	void UpdateIdle(void);
	void UpdateRun(void);
	void UpdateFastRun(void);
	void UpdateAttack(void);
	void UpdateEvasion(void);
	void UpdateDown(void);
	void UpdateUp(void);
	void UpdateRecovery(void);
	void UpdateDie(void);
	void UpdateEnd(void) {}

	// 地上通常状態からの入力判定とステート遷移
	bool TryTransitionFromGroundInput(void);

	// 入力判定ヘルパ
	bool IsAttackInputTriggered(void) const;
	bool IsEvasionInputTriggered(void) const;
	bool IsRecoveryInputTriggered(void) const;
	bool IsDashInputHeld(void) const;

	// 移動・走りサウンド停止
	void StopMoveSounds(void) const;

	// ダメージ処理
	void ApplyDamage(float damageAmount);
	// 無敵状態の更新処理
	void UpdateInvincible(void);
	// 入力方向を取得
	VECTOR GetInputDirection(void);
	// スタミナ消費処理
	void ConsumeSt(float delta);
	// スタミナ回復処理
	void RecoverSt(float amount);

	// 通常の地上移動・待機状態かどうか判定
	bool IsGroundNormalState(void) const;

	// スタミナ自動回復が可能な状態かどうか判定
	bool CanRecoverSt(void) const;

	// 攻撃中の踏み込み回転・移動更新
	void UpdateAttackStepMove(const AttackCombo& comboData, float currentStep);

	// コンボ遷移・終了処理
	void TryAdvanceAttackCombo(AttackCombo& comboData, bool isAnimEnd);

	// 全武器のコライダーを無効化
	void ClearWeaponColliders(void);

};
