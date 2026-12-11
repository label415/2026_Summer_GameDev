#include "pch.h"
#include "../../../Manager/Common/ResourceManager.h"
#include "../../../Manager/Common/SceneManager.h"
#include "../../Camera.h"
#include "../../../Manager/Common/InputManager.h"
#include "../../../Manager/Common/SoundManager.h"
#include "../../../Manager/Common/EffectManager.h"
#include "../../../Utility/AsoUtility.h"
#include "../../../Utility/CollisionUtility.h"
#include "../../../Utility/JsonUtility.h"
#include "../../../Utility/MatrixUtility.h"
#include "../../../Application.h"
#include "../../../Common/Quaternion.h"
#include "../../Common/Collider/ColliderLine.h"
#include "../../Common/Collider/ColliderCapsule.h"
#include "../../Common/Collider/ColliderSphere.h"
#include "../../Common/Collider/ColliderModel.h"
#include "../Weapon/WeaponBlade.h"
#include "Player.h"

Player::Player(void)
	: CharacterBase()
	, animLockPos_(AsoUtility::VECTOR_ZERO)
	, stRecoverTime_(0.0f)
	, st_(data_.GetParamData().maxSt)
	, recoveryBottleCount_(data_.GetParamData().initialRecoveryBottleCount)
	, isComboNext_(false)
	, stateAtkCombo_(STATE_ATTACK_COMBO::COMBO_1)
{
}

void Player::Load(void)
{
	// パラメータデータ読み込み・登録
	data_.Load();

	const auto& param = data_.GetParamData();
	maxHp_ = param.maxHp;
	hp_ = maxHp_;
	st_ = param.maxSt;
	recoveryBottleCount_ = param.initialRecoveryBottleCount;

	// 攻撃コンボデータを登録結果から構築
	atkComboData_.clear();
	for (const auto& [stateKey, comboParam] : data_.GetAtkComboData())
	{
		AttackCombo combo = {
			static_cast<ANIM_TYPE>(static_cast<int>(ANIM_TYPE::ATTACK_1) + stateKey),
			comboParam.stepInputStart,
			comboParam.stepInputEnd,
			comboParam.stepCollisionStart,
			comboParam.stepCollisionEnd,
			comboParam.stepInterrupt,
			data_.GetComboMoveSpeed(stateKey),
			static_cast<STATE_ATTACK_COMBO>(comboParam.nextCombo),
			[this](void) { return false; },
			false,
			comboParam.nextCombo == static_cast<int>(STATE_ATTACK_COMBO::MAX),
			nullptr, nullptr, nullptr, nullptr,
		};
		atkComboData_[static_cast<STATE_ATTACK_COMBO>(stateKey)] = combo;
	}

	// プレイヤーモデルの非同期読み込みを要求
	resMng_.Load(data_.GetModelKey());

	// 武器
	auto weaponBlade = std::make_unique<WeaponBlade>(transform_, data_.GetWeaponAttachFrameNo());
	weapons_.push_back(std::move(weaponBlade));
	LoadWeapons();
}

void Player::InitResource(void)
{
	// 読み込み済みプレイヤーモデルを複製設定し、アニメーターを生成
	transform_.SetModel(resMng_.LoadModelDuplicate(data_.GetModelKey()));

	animationController_ = std::make_unique<AnimationController>(transform_.modelId);
}

void Player::InitTransform(void)
{
	const auto& trans = data_.GetTransformData();
	// トランスフォームの初期化
	transform_.scl = VScale(AsoUtility::VECTOR_ONE, trans.scale);
	transform_.quaRot = Quaternion::Identity();
	transform_.quaRotLocal = Quaternion::Identity();
	transform_.quaRotLocal =
		Quaternion::Mult(transform_.quaRotLocal,
			Quaternion::AngleAxis(AsoUtility::Deg2RadF(trans.angleAxisY), AsoUtility::AXIS_Y));
	transform_.pos = trans.pos;
	transform_.Update();
}

void Player::InitCollider(void)
{
	const auto& lineParam = data_.GetLineParam();
	// 線分コライダ
	std::vector<ColliderBase::TAG> lineTags = { ColliderBase::TAG::STAGE };
	auto colLine = std::make_shared<ColliderLine>(
		ColliderBase::TAG::GROUND,
		lineTags,
		&transform_,
		lineParam.localPosStart,
		lineParam.localPosEnd);

	// 所有コライダーへ登録
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::LINE)].push_back(colLine);

	const auto& capsuleParam = data_.GetCapsuleParam();
	// カプセルコライダ
	std::vector<ColliderBase::TAG> capsuleTags = {
		ColliderBase::TAG::ENEMY,
		ColliderBase::TAG::ENEMY_WEAPON,
		ColliderBase::TAG::STAGE
	};

	capsuleCollider_ = std::make_shared<ColliderCapsule>(
		ColliderBase::TAG::PLAYER,
		capsuleTags,
		&transform_,
		capsuleParam.localPosTop,
		capsuleParam.localPosDown,
		capsuleParam.radius);

	// 所有コライダーへ登録
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)].push_back(capsuleCollider_);
}

void Player::InitAnimation(void)
{
	// モデル内のアニメーションを登録し、待機を再生
	for (const auto& def : data_.GetAnimData())
	{
		animationController_->AddInFbx(def.type, def.speed, def.animIndex);
	}

	// 待機アニメーションを再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::IDLE));
}

void Player::InitPost(void)
{
	// 移動方向
	moveDir_ = AsoUtility::DIR_F;
	// 移動スピード
	moveSpeed_ = 0.0f;
	// 移動量
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 基底側の武器初期化・共通状態を初期化
	CharacterBase::InitPost();

	// 状態遷移初期処理テーブル登録
	stateChanges_.emplace(static_cast<int>(STATE::IDLE),
		std::bind(&Player::ChangeStateIdle, this));
	stateChanges_.emplace(static_cast<int>(STATE::RUN),
		std::bind(&Player::ChangeStateRun, this));
	stateChanges_.emplace(static_cast<int>(STATE::FAST_RUN),
		std::bind(&Player::ChangeStateFastRun, this));
	stateChanges_.emplace(static_cast<int>(STATE::ATTACK),
		std::bind(&Player::ChangeStateAttack, this));
	stateChanges_.emplace(static_cast<int>(STATE::EVASION),
		std::bind(&Player::ChangeStateEvasion, this));
	stateChanges_.emplace(static_cast<int>(STATE::DOWN),
		std::bind(&Player::ChangeStateDown, this));
	stateChanges_.emplace(static_cast<int>(STATE::UP),
		std::bind(&Player::ChangeStateUp, this));
	stateChanges_.emplace(static_cast<int>(STATE::RECOVERY),
		std::bind(&Player::ChangeStateRecovery, this));
	stateChanges_.emplace(static_cast<int>(STATE::DIE),
		std::bind(&Player::ChangeStateDie, this));
	stateChanges_.emplace(static_cast<int>(STATE::END),
		std::bind(&Player::ChangeStateEnd, this));

	// クールタイム
	stRecoverTime_ = 0.0f;

	// 攻撃コンボデータの初期化
	for (auto& [comboState, comboData] : atkComboData_)
	{
		comboData.isNextCombo = false;
	}

	// 攻撃コンボ状態の初期化
	stateAtkCombo_ = STATE_ATTACK_COMBO::COMBO_1;
	// 攻撃コンボの次の攻撃を受け付けるかどうかのフラグを初期化
	isComboNext_ = false;

	// 初期状態に遷移
	ChangeState(STATE::IDLE);
}

void Player::ChangeState(STATE state)
{
	CharacterBase::ChangeState(static_cast<int>(state));
}

bool Player::IsGroundNormalState(void) const
{
	const STATE state = GetState();
	return state == STATE::IDLE
		|| state == STATE::RUN
		|| state == STATE::FAST_RUN;
}

bool Player::CanRecoverSt(void) const
{
	const STATE state = GetState();
	return IsGroundNormalState()
		|| state == STATE::DOWN
		|| state == STATE::UP
		|| state == STATE::RECOVERY;
}

void Player::ClearWeaponColliders(void)
{
	for (const auto& weapon : weapons_)
	{
		weapon->ClearCollider();
	}
}

void Player::StopMoveSounds(void) const
{
	SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::PLAYER_WALK);
	SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::PLAYER_RUN);
}

bool Player::IsAttackInputTriggered(void) const
{
	if (st_ < 0.0f)
	{
		return false;
	}
	auto& ins = InputManager::GetInstance();
	return ins.IsClickMouseLeft()
		|| ins.IsPadBtnTrgDown(
			InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::R_TRIGGER);
}

bool Player::IsEvasionInputTriggered(void) const
{
	if (st_ < 0.0f)
	{
		return false;
	}
	auto& ins = InputManager::GetInstance();
	return ins.IsTrgDown(KEY_INPUT_SPACE)
		|| ins.IsPadBtnNew(
			InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::RIGHT);
}

bool Player::IsRecoveryInputTriggered(void) const
{
	auto& ins = InputManager::GetInstance();
	return ins.IsTrgDown(KEY_INPUT_R)
		|| ins.IsPadBtnNew(
			InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::LEFT);
}

bool Player::IsDashInputHeld(void) const
{
	auto& ins = InputManager::GetInstance();
	return ins.IsNew(KEY_INPUT_LSHIFT)
		|| ins.IsPadBtnNew(
			InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);
}

bool Player::TryTransitionFromGroundInput(void)
{
	// 回復入力を最優先で判定
	if (IsRecoveryInputTriggered() && recoveryBottleCount_ > 0)
	{
		ChangeState(STATE::RECOVERY);
		return true;
	}

	// 攻撃入力判定（地上時のみ）
	if (!isJump_ && IsAttackInputTriggered())
	{
		ChangeState(STATE::ATTACK);
		return true;
	}

	// 移動入力があれば進行方向を更新（同フレームの回避方向へ反映）
	VECTOR inputDir = GetInputDirection();
	const bool hasMoveInput = !AsoUtility::EqualsVZero(inputDir);
	if (hasMoveInput)
	{
		moveDir_ = inputDir;
	}

	// 回避入力判定（地上時のみ）
	if (!isJump_ && IsEvasionInputTriggered())
	{
		ChangeState(STATE::EVASION);
		return true;
	}

	// 移動入力に応じた目標ステートへ遷移
	STATE targetState = STATE::IDLE;
	if (hasMoveInput)
	{
		targetState = (IsDashInputHeld() && stRecoverTime_ <= 0.0f)
			? STATE::FAST_RUN
			: STATE::RUN;
	}

	if (targetState != GetState())
	{
		ChangeState(targetState);
		return true;
	}
	return false;
}

void Player::ChangeStateIdle(void)
{
	stateUpdate_ = std::bind(&Player::UpdateIdle, this);
	moveSpeed_ = 0.0f;
	movePow_ = AsoUtility::VECTOR_ZERO;
	animLockPos_ = data_.GetLockData(1).lockPos;
	ClearWeaponColliders();
	StopMoveSounds();
	animationController_->Play(static_cast<int>(ANIM_TYPE::IDLE));
}

void Player::ChangeStateRun(void)
{
	stateUpdate_ = std::bind(&Player::UpdateRun, this);
	animLockPos_ = data_.GetLockData(1).lockPos;
	moveSpeed_ = data_.GetMoveSpeed(static_cast<int>(STATE::RUN));
	movePow_ = VScale(moveDir_, moveSpeed_);
	SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::PLAYER_RUN);
	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::PLAYER_WALK, true);
	animationController_->Play(static_cast<int>(ANIM_TYPE::RUN));
}

void Player::ChangeStateFastRun(void)
{
	stateUpdate_ = std::bind(&Player::UpdateFastRun, this);
	animLockPos_ = data_.GetLockData(1).lockPos;
	moveSpeed_ = data_.GetMoveSpeed(static_cast<int>(STATE::FAST_RUN));
	ConsumeSt(data_.GetConsumptionSt(static_cast<int>(STATE::FAST_RUN)) * SceneManager::GetInstance().GetDeltaTime());
	movePow_ = VScale(moveDir_, moveSpeed_);
	SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::PLAYER_WALK);
	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::PLAYER_RUN, true);
	animationController_->Play(static_cast<int>(ANIM_TYPE::FAST_RUN));
}

void Player::ChangeStateAttack(void)
{
	stateUpdate_ = std::bind(&Player::UpdateAttack, this);
	StopMoveSounds();
	moveSpeed_ = 0.0f;
	movePow_ = AsoUtility::VECTOR_ZERO;
	animLockPos_ = data_.GetLockData(1).lockPos;

	stateAtkCombo_ = STATE_ATTACK_COMBO::COMBO_1;
	auto& comboData = atkComboData_.at(stateAtkCombo_);
	comboData.isNextCombo = false;

	ConsumeSt(data_.GetConsumptionSt(static_cast<int>(STATE::ATTACK)));

	if (comboData.extraInit)
	{
		comboData.extraInit();
	}

	animationController_->Play(static_cast<int>(comboData.animType), false);
}

void Player::ChangeStateEvasion(void)
{
	stateUpdate_ = std::bind(&Player::UpdateEvasion, this);
	StopMoveSounds();
	animLockPos_ = data_.GetLockData(1).lockPos;

	lastQrot_ = transform_.quaRotLocal;
	transform_.quaRotLocal =
		Quaternion::Mult(transform_.quaRotLocal,
			Quaternion::AngleAxis(
				AsoUtility::Deg2RadF(data_.GetTransformData().avoidanceAngleAxisY), AsoUtility::AXIS_Y));

	ConsumeSt(data_.GetConsumptionSt(static_cast<int>(STATE::EVASION)));
	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::PLAYER_EVASION);

	isInvincible_ = true;
	moveSpeed_ = data_.GetMoveSpeed(static_cast<int>(STATE::EVASION));
	movePow_ = VScale(moveDir_, moveSpeed_);
	animationController_->Play(static_cast<int>(ANIM_TYPE::EVASION), false);
}

void Player::ChangeStateDown(void)
{
	stateUpdate_ = std::bind(&Player::UpdateDown, this);
	StopMoveSounds();
	ClearWeaponColliders();
	moveSpeed_ = 0.0f;
	movePow_ = AsoUtility::VECTOR_ZERO;
	animLockPos_ = data_.GetLockData(2).lockPos;
	isInvincible_ = true;
	animationController_->Play(static_cast<int>(ANIM_TYPE::DOWN), false);
}

void Player::ChangeStateUp(void)
{
	stateUpdate_ = std::bind(&Player::UpdateUp, this);
	invincibleTimer_ = data_.GetParamData().invincibleTime;
	isInvincible_ = true;
	animationController_->Play(static_cast<int>(ANIM_TYPE::UP), false);
}

void Player::ChangeStateRecovery(void)
{
	stateUpdate_ = std::bind(&Player::UpdateRecovery, this);
	StopMoveSounds();
	moveSpeed_ = 0.0f;
	movePow_ = AsoUtility::VECTOR_ZERO;
	animLockPos_ = data_.GetLockData(1).lockPos;

	const auto& eff = data_.GetEffectData(static_cast<int>(EffectManager::EFFECT_ID::HP_ABSOLUTE));
	EffectManager::GetInstance().PlayEffect(
		EffectManager::EFFECT_ID::HP_ABSOLUTE,
		VGet(transform_.pos.x, transform_.pos.y
			+ eff.effectPos.y, transform_.pos.z),
		AsoUtility::VECTOR_ZERO,
		VScale(AsoUtility::VECTOR_ONE, eff.effectScale_));

	animationController_->Play(static_cast<int>(ANIM_TYPE::RECOVERY), false);
}

void Player::ChangeStateDie(void)
{
	stateUpdate_ = std::bind(&Player::UpdateDie, this);
	StopMoveSounds();
	ClearWeaponColliders();
	moveSpeed_ = 0.0f;
	movePow_ = AsoUtility::VECTOR_ZERO;
	animLockPos_ = data_.GetLockData(4).lockPos;
}

void Player::ChangeStateEnd(void)
{
	stateUpdate_ = std::bind(&Player::UpdateEnd, this);
}

void Player::UpdateIdle(void)
{
	moveSpeed_ = 0.0f;
	movePow_ = AsoUtility::VECTOR_ZERO;
	TryTransitionFromGroundInput();
}

void Player::UpdateRun(void)
{
	if (TryTransitionFromGroundInput())
	{
		return;
	}
	moveSpeed_ = data_.GetMoveSpeed(static_cast<int>(STATE::RUN));
	movePow_ = VScale(moveDir_, moveSpeed_);
}

void Player::UpdateFastRun(void)
{
	if (TryTransitionFromGroundInput())
	{
		return;
	}
	moveSpeed_ = data_.GetMoveSpeed(static_cast<int>(STATE::FAST_RUN));
	ConsumeSt(data_.GetConsumptionSt(static_cast<int>(STATE::FAST_RUN)) * SceneManager::GetInstance().GetDeltaTime());
	movePow_ = VScale(moveDir_, moveSpeed_);
}

void Player::UpdateAttackStepMove(const AttackCombo& comboData, float currentStep)
{
	if (comboData.moveSpeed <= 0.0f || currentStep >= comboData.stepCollisionStart)
	{
		return;
	}

	VECTOR inputDir = GetInputDirection();
	if (AsoUtility::EqualsVZero(inputDir))
	{
		return;
	}

	// 入力方向へ回転
	float targetAngleY = atan2f(inputDir.x, inputDir.z);
	transform_.quaRot = Quaternion::AngleAxis(targetAngleY, AsoUtility::AXIS_Y);

	// 向いた正面方向へ向かって踏み込み移動
	VECTOR forward = transform_.GetForward();
	VECTOR targetPos = VAdd(transform_.pos, VScale(forward, comboData.moveSpeed));
	transform_.pos = AsoUtility::Lerp(transform_.pos, targetPos, data_.GetParamData().attackStepLerpRate);
}

void Player::TryAdvanceAttackCombo(AttackCombo& comboData, bool isAnimEnd)
{
	if (comboData.isNextCombo && comboData.nextCombo != STATE_ATTACK_COMBO::MAX)
	{
		stateAtkCombo_ = comboData.nextCombo;
		ClearWeaponColliders();

		auto& nextData = atkComboData_.at(stateAtkCombo_);
		nextData.isNextCombo = false;

		ConsumeSt(data_.GetConsumptionSt(static_cast<int>(STATE::ATTACK)));

		if (nextData.extraInit)
		{
			nextData.extraInit();
		}

		animationController_->Play(static_cast<int>(nextData.animType), false);
		return;
	}

	if (isAnimEnd || (comboData.isExtraEnd && comboData.isExtraEnd()))
	{
		stateAtkCombo_ = STATE_ATTACK_COMBO::COMBO_1;
		comboData.isNextCombo = false;
		ChangeState(STATE::IDLE);
	}
}

void Player::UpdateAttack(void)
{
	// 現在のコンボデータを取得
	auto& comboData = atkComboData_.at(stateAtkCombo_);
	float currentStep = animationController_->GetPlayAnim().step;

	UpdateAttackStepMove(comboData, currentStep);

	if (comboData.extraUpdate)
	{
		comboData.extraUpdate();
	}

	// コンボ入力受付判定
	if (comboData.IsValidCombo(currentStep))
	{
		bool isCustomAction = comboData.actionNextCombo ? comboData.actionNextCombo() : false;
		if (IsAttackInputTriggered() || isCustomAction)
		{
			comboData.isNextCombo = true;
		}
	}

	// 衝突判定の処理
	if (comboData.IsValidCollision(currentStep))
	{
		for (const auto& weapon : weapons_)
		{
			weapon->SetCollider();
		}
	}
	else
	{
		ClearWeaponColliders();
	}

	// SE再生処理
	if (currentStep == data_.GetAttackSeTriggerStep())
	{
		SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::PLAYER_WEAPON_SE1);
	}

	// コンボ遷移チェック
	bool canInterrupt = comboData.IsValidInterrupt(currentStep);
	bool isAnimEnd = animationController_->GetIsEnd();
	if (comboData.isExtraInterrupt && comboData.isExtraInterrupt(comboData))
	{
		canInterrupt = true;
	}

	if ((canInterrupt && comboData.isNextCombo) || isAnimEnd)
	{
		TryAdvanceAttackCombo(comboData, isAnimEnd);
	}
}

void Player::UpdateEvasion(void)
{
	moveSpeed_ = data_.GetMoveSpeed(static_cast<int>(STATE::EVASION));
	movePow_ = VScale(moveDir_, moveSpeed_);

	// アニメーション完了でローカル回転を戻して待機へ復帰
	if (animationController_->GetIsEnd())
	{
		transform_.quaRotLocal = lastQrot_;
		ChangeState(STATE::IDLE);
	}
}

void Player::UpdateDown(void)
{
	isInvincible_ = true;

	EffectManager::GetInstance().SetPos(
		effHandle_,
		MV1GetFramePosition(transform_.modelId, data_.GetEffectData(static_cast<int>(EffectManager::EFFECT_ID::BLOOD)).EffectFrameNo_));

	if (animationController_->GetPlayType() == static_cast<int>(ANIM_TYPE::DOWN)
		&& animationController_->GetIsEnd())
	{
		if (GetIsDead())
		{
			ChangeState(STATE::DIE);
		}
		else
		{
			ChangeState(STATE::UP);
		}
	}
}

void Player::UpdateUp(void)
{
	isInvincible_ = true;
	animLockPos_.y += data_.GetLockData(1).upLockPosYAdd;

	if (animationController_->GetIsEnd())
	{
		ChangeState(STATE::IDLE);
	}
}

void Player::UpdateRecovery(void)
{
	const auto& param = data_.GetParamData();
	// 回復アニメーションの特定ステップで回復処理を実行
	if (animationController_->GetPlayAnim().step == data_.GetRecoveryTriggerStep())
	{
		HealHp(param.healHpAmount);
		if (recoveryBottleCount_ > 0)
		{
			recoveryBottleCount_ -= param.consumeRecoveryBottleCount;
		}
		SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::PLAYER_HEAL);
	}

	// 回復アニメーション終了で待機状態へ遷移
	if (animationController_->GetIsEnd())
	{
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::PLAYER_HEAL);
		ChangeState(STATE::IDLE);
	}
}

void Player::UpdateDie(void)
{
	// 死亡アニメーション再生
	if (AdvanceDeathFade())
	{
		ChangeState(STATE::END);
	}
}

void Player::ApplyDamage(float damageAmount)
{
	TakeDamage(damageAmount);

	const auto& bloodEff = data_.GetEffectData(static_cast<int>(EffectManager::EFFECT_ID::BLOOD));
	effHandle_ = EffectManager::GetInstance().PlayEffect(
		EffectManager::EFFECT_ID::BLOOD,
		transform_.pos,
		AsoUtility::VECTOR_ZERO,
		VScale(AsoUtility::VECTOR_ONE, bloodEff.effectScale_));

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::PLAYER_DAMAGE);
	ChangeState(STATE::DOWN);
}

void Player::UpdateInvincible(void)
{
	// 無敵タイマーの減算処理
	UpdateInvincibleTimer();

	// 回避中・ダウン中・起き上がり復帰中・無敵時間残存中は無敵状態にする
	const STATE state = GetState();
	isInvincible_ = (isInvincible_
		|| state == STATE::EVASION
		|| state == STATE::DOWN
		|| state == STATE::UP);
}

void Player::UpdateProcess(void)
{
	// 死亡・終了状態の処理
	const STATE state = GetState();
	if (state == STATE::DIE || state == STATE::END)
	{
		stateUpdate_();
		return;
	}

	// エフェクトの位置をプレイヤーの位置に設定
	SyncEffectPos();

	const auto& param = data_.GetParamData();

	// スタミナ回復処理
	if (st_ <= param.minSt)
	{
		stRecoverTime_ = param.staminaCoolTime;
	}

	// スタミナ回復処理
	if (CanRecoverSt())
	{
		RecoverSt(param.recoverySt
			* SceneManager::GetInstance().GetDeltaTime());
	}

	// スタミナ回復クールタイムの処理
	if (stRecoverTime_ > 0.0f)
	{
		stRecoverTime_ -= SceneManager::GetInstance().GetDeltaTime();
	}

	// 状態別更新
	stateUpdate_();

	// 無敵状態更新
	UpdateInvincible();

	// 武器処理
	UpdateWeapons();

	// アニメーションの移動量を無効
	SetFrameUserLocalPos(animLockPos_, data_.GetLockData(1).lockFrameNo);
}

void Player::UpdateProcessPost(void)
{
	// ロックオン対象が未設定なら回転追従を行わない
	if (targetPos_ == nullptr)
	{
		return;
	}

	// ターゲットに向かって回転
	VECTOR targetDir = GetTargetDir();
	float targetAngleY = atan2f(targetDir.x, targetDir.z);
	Quaternion targetRot =
		Quaternion::AngleAxis(targetAngleY, AsoUtility::AXIS_Y);
	transform_.quaRot =
		Quaternion::Slerp(transform_.quaRot, targetRot, data_.GetParamData().rotTargetSlerpRate);
}

void Player::UpdateHitCollider(void)
{
	// 移動・カプセル押し戻し・重力判定を実行
	CharacterBase::UpdateHitCollider();

	// 無敵時間中は当たり判定による被ダメージ処理を行わない
	if (isInvincible_)
	{
		return;
	}

	const auto& param = data_.GetParamData();
	// 受けるダメージ量を保持する変数
	float damage = 0.0f;

	for (const auto& hitCol : capsuleCollider_->GetHitColliders())
	{
		// 当たったコライダーの情報を取得
		auto targetCol = hitCol.lock();
		if (!targetCol || !targetCol->GetIsCollider())
		{
			continue;
		}

		// コライダーの形状とタグを取得
		auto shape = targetCol->GetShape();
		auto tag = targetCol->GetTag();

		// 敵本体との当たり判定
		if (tag == ColliderBase::TAG::ENEMY
			&& shape == ColliderBase::SHAPE::CAPSULE)
		{
			// 敵本体との当たり判定
			transform_.pos = VAdd(
				transform_.pos,
				targetCol->CalcPushCapsuleFrom(*capsuleCollider_));

			// 敵本体が攻撃中の場合はダメージを適用
			if (targetCol->GetIsAction())
			{
				damage = (std::max)(damage, param.damageEnemyBody);
			}
			continue;
		}

		// タグが敵武器でないときは処理しない
		if (tag != ColliderBase::TAG::ENEMY_WEAPON)
		{
			continue;
		}

		// 敵武器との当たり判定
		if (shape == ColliderBase::SHAPE::CAPSULE
			|| shape == ColliderBase::SHAPE::SPHERE)
		{
			damage = (std::max)(damage, param.damageEnemyWeapon);
		}
	}

	// ダメージが発生していればループの外で1回だけ適用
	if (damage > 0.0f)
	{
		ApplyDamage(damage);
	}
}

VECTOR Player::GetInputDirection(void)
{
	// 入力方向の初期化
	VECTOR dir = AsoUtility::VECTOR_ZERO;
	auto& ins = InputManager::GetInstance();

	// ゲームパッドの入力を取得
	InputManager::JoypadInState padState =
		ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);
	VECTOR padDir = ins.GetDirectionXZAKey(padState.AKeyLX, padState.AKeyLY);

	// 両対応：ゲームパッド優先、無ければキーボード
	if (!AsoUtility::EqualsVZero(padDir))
	{
		// ゲームパッド入力を使用
		dir = padDir;
	}
	else
	{
		// キーボード入力（WASD）をベクトル合成
		if (ins.IsNew(KEY_INPUT_W)) { dir = VAdd(dir, AsoUtility::DIR_F); }
		if (ins.IsNew(KEY_INPUT_S)) { dir = VAdd(dir, AsoUtility::DIR_B); }
		if (ins.IsNew(KEY_INPUT_A)) { dir = VAdd(dir, AsoUtility::DIR_L); }
		if (ins.IsNew(KEY_INPUT_D)) { dir = VAdd(dir, AsoUtility::DIR_R); }

		// 斜め入力の正規化
		if (!AsoUtility::EqualsVZero(dir)) { dir = VNorm(dir); }
	}

	// 入力がない場合はゼロベクトルを返す
	if (AsoUtility::EqualsVZero(dir)) { return AsoUtility::VECTOR_ZERO; }

	// ターゲットまたはカメラ基準のワールド方向に変換
	VECTOR worldDir = AsoUtility::VECTOR_ZERO;

	if (targetPos_ != nullptr)
	{
		// ターゲットがいる場合
		VECTOR targetDir = GetTargetDir();
		float targetAngleY = atan2f(targetDir.x, targetDir.z);
		Quaternion targetRot = Quaternion::AngleAxis(targetAngleY, AsoUtility::AXIS_Y);
		worldDir = Quaternion::PosAxis(targetRot, dir);
	}
	else
	{
		// 通常時：カメラ方向を基準に変換
		Quaternion cameraRot = scnMng_.GetCamera()->GetQuaRotY();
		worldDir = Quaternion::PosAxis(cameraRot, dir);
	}
	return worldDir;
}

float Player::GetStRate(void) const
{
	const float maxSt = data_.GetParamData().maxSt;
	// 現在のスタミナ割合を 0.0f〜1.0f で返す
	if (maxSt <= 0.0f || st_ <= 0.0f) { return 0.0f; }
	return st_ / maxSt;
}

void Player::ConsumeSt(float delta)
{
	const float minSt = data_.GetParamData().minSt;
	// スタミナを消費し、下限値でクランプする
	if (st_ < minSt)
	{
		st_ = minSt;
		return;
	}
	st_ -= delta;
}

void Player::RecoverSt(float amount)
{
	const float maxSt = data_.GetParamData().maxSt;
	// スタミナを回復し、上限値でクランプする
	if (st_ > maxSt)
	{
		st_ = maxSt;
		return;
	}
	st_ += amount;
}
