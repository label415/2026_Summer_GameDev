#include <DxLib.h>
#include "../../../../Utility/AsoUtility.h"
#include "../../../../Utility/CollisionUtility.h"
#include "../../../../Manager/Common/ResourceManager.h"
#include "../../../../Manager/Common/SoundManager.h"
#include "../../../../Manager/Common/SceneManager.h"
#include "../../../Common/AnimationController.h"
#include "../../../Common/Collider/ColliderLine.h"
#include "../../../Common/Collider/ColliderCapsule.h"
#include "../../../Common/Collider/ColliderModel.h"
#include "../../../Common/Collider/ColliderSphere.h"
#include "../../../Common/Collider/ColliderBase.h"
#include "../../../../Utility/ModelFrameUtility.h"
#include "../../../../Common/Quaternion.h"
#include "../../Weapon/WeaponBreath.h"
#include "../../Weapon/WeaponBase.h"
#include "../../Weapon/WeaponFireball.h"
#include "../../../../Application.h"
#include "../../../../Manager/Common/EffectManager.h"
#include "EnemyDragon.h"

EnemyDragon::EnemyDragon(const EnemyBase::EnemyData& data)
	: EnemyBase(data)
	, state_(STATE::NONE)
	, attribute_(ATTRIBUTE::NONE)
	, effHandle_(-1)
	, attackCnt_(0.0f)
	, step_(0.0f)
	, preMoveDir_(AsoUtility::VECTOR_ZERO)
	, isInvincible_(false)
	, invincibleTimer_(0.0f)
{
}

void EnemyDragon::InitLoad(void)
{
	// 基底クラスのリソースロード
	CharacterBase::InitLoad();

	// ドラゴンモデルの非同期読み込みを要求
	resMng_.Load(ResourceManager::SRC::MODEL_ENEMY_DRAGON);

	// 2つの武器を初期化時に生成
	VECTOR defaultDir = transform_.GetForward();

	auto weaponBreath = std::make_unique<WeaponBreath>(transform_, defaultDir, FRAME_NO_MOUTH);
	weapons_.push_back(std::move(weaponBreath));

	auto weaponFireball = std::make_unique<WeaponFireball>(transform_, defaultDir, FRAME_NO_MOUTH);
	weapons_.push_back(std::move(weaponFireball));

	for (const auto& weapon : weapons_) {
		weapon->Load();
	}
}

void EnemyDragon::InitModel(void)
{
	// 読み込み済みドラゴンモデルを複製設定
	transform_.SetModel(
		resMng_.LoadModelDuplicate(ResourceManager::SRC::MODEL_ENEMY_DRAGON));
}

void EnemyDragon::InitTransform(void)
{
	// ドラゴン自身
	transform_.scl = VScale(AsoUtility::VECTOR_ONE, SCALE);
	transform_.quaRot = Quaternion::Identity();
	transform_.quaRotLocal = Quaternion::Euler(DEFAULT_LOCAL_ROT);
	transform_.Update();
}

void EnemyDragon::InitCollider(void)
{
	// 地面衝突用ラインコライダー
	std::vector<ColliderBase::TAG> lineTargets = { ColliderBase::TAG::STAGE };
	auto groundLine = std::make_shared<ColliderLine>(
		ColliderBase::TAG::GROUND,
		lineTargets,
		&transform_,
		COL_LINE_START_LOCAL_POS,
		COL_LINE_END_LOCAL_POS
	);
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::LINE)].push_back(groundLine);

	// 各部位の当たり判定カプセル（敵本体・被弾・攻撃用）
	std::vector<ColliderBase::TAG> bodyTargets = {
		ColliderBase::TAG::PLAYER,
		ColliderBase::TAG::PLAYER_WEAPON,
		ColliderBase::TAG::STAGE
	};

	for (size_t i = 0; i < std::size(ENEMY_CAPSULE_FRAMES); i++)
	{
		auto hitCapsule = std::make_shared<ColliderCapsule>(
			ColliderBase::TAG::ENEMY,
			bodyTargets,
			&colTransform_,
			AsoUtility::VECTOR_ZERO,
			AsoUtility::VECTOR_ZERO,
			HIT_RADIUS,
			static_cast<int>(ENEMY_CAPSULE_FRAMES[i].partTag)
		);
		ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)].push_back(hitCapsule);
	}

	auto groundCapsule = std::make_shared<ColliderCapsule>(
		ColliderBase::TAG::GROUND,
		lineTargets,
		&transform_,
		COL_CAPSULE_TOP_LOCAL_POS,
		COL_CAPSULE_DOWN_LOCAL_POS,
		COL_CAPSULE_RADIUS
	);
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)].push_back(groundCapsule);
}

void EnemyDragon::InitAnimation(void)
{
	animationController_ = std::make_unique<AnimationController>(transform_.modelId);

	struct AnimSpeedEntry
	{
		ANIM_TYPE type;
		float speed;
	};

	static constexpr AnimSpeedEntry ANIM_TABLE[] =
	{
		{ ANIM_TYPE::IDLE,          ANIM_SPEED_IDLE },
		{ ANIM_TYPE::WALK,          ANIM_SPEED_WALK },
		{ ANIM_TYPE::CHARGE,        ANIM_SPEED_CHARGE },
		{ ANIM_TYPE::FLYING,        ANIM_SPEED_FLYING },
		{ ANIM_TYPE::BREATH_ATTACK, ANIM_SPEED_BREATH_ATTACK },
		{ ANIM_TYPE::HOVER,         ANIM_SPEED_HOVER },
		{ ANIM_TYPE::TAKEOFF,       ANIM_SPEED_TAKEOFF },
		{ ANIM_TYPE::LANDING,       ANIM_SPEED_LANDING },
		{ ANIM_TYPE::DIE,           ANIM_SPEED_DIE },
		{ ANIM_TYPE::FLYING_ATTACK, ANIM_SPEED_FLYING_ATTACK },
		{ ANIM_TYPE::ROAR,          ANIM_SPEED_ROAR },
		{ ANIM_TYPE::MELEE_ATTACK,  ANIM_SPEED_MELEE_ATTACK },
	};

	// FBX内のアニメーション設定
	for (const auto& entry : ANIM_TABLE)
	{
		int type = static_cast<int>(entry.type);
		animationController_->AddInFbx(type, entry.speed, type);
	}

	// 初期アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::IDLE), true);
}

void EnemyDragon::InitPost(void)
{
	// 状態遷移初期処理登録
	stateChanges_.emplace(static_cast<int>(STATE::NONE),
		std::bind(&EnemyDragon::ChangeStateNone, this));
	stateChanges_.emplace(static_cast<int>(STATE::THINK),
		std::bind(&EnemyDragon::ChangeStateThink, this));
	stateChanges_.emplace(static_cast<int>(STATE::IDLE),
		std::bind(&EnemyDragon::ChangeStateIdle, this));
	stateChanges_.emplace(static_cast<int>(STATE::PATROL),
		std::bind(&EnemyDragon::ChangeStatePatrol, this));
	stateChanges_.emplace(static_cast<int>(STATE::ROAR),
		std::bind(&EnemyDragon::ChangeStateRoar, this));
	stateChanges_.emplace(static_cast<int>(STATE::CHARGE),
		std::bind(&EnemyDragon::ChangeStateCharge, this));
	stateChanges_.emplace(static_cast<int>(STATE::FLYING),
		std::bind(&EnemyDragon::ChangeStateFlying, this));
	stateChanges_.emplace(static_cast<int>(STATE::FALLING_ATTACK),
		std::bind(&EnemyDragon::ChangeStateFallingAttack, this));
	stateChanges_.emplace(static_cast<int>(STATE::BREATH_ATTACK),
		std::bind(&EnemyDragon::ChangeStateBreathAttack, this));
	stateChanges_.emplace(static_cast<int>(STATE::FLYING_ATTACK),
		std::bind(&EnemyDragon::ChangeStateFlyingAttack, this));
	stateChanges_.emplace(static_cast<int>(STATE::MELEE_ATTACK),
		std::bind(&EnemyDragon::ChangeStateMeleeAttack, this));
	stateChanges_.emplace(static_cast<int>(STATE::HOVER),
		std::bind(&EnemyDragon::ChangeStateHover, this));
	stateChanges_.emplace(static_cast<int>(STATE::TAKEOFF),
		std::bind(&EnemyDragon::ChangeStateTakeOff, this));
	stateChanges_.emplace(static_cast<int>(STATE::LANDING),
		std::bind(&EnemyDragon::ChangeStateLanding, this));
	stateChanges_.emplace(static_cast<int>(STATE::DEAD),
		std::bind(&EnemyDragon::ChangeStateDead, this));
	stateChanges_.emplace(static_cast<int>(STATE::END),
		std::bind(&EnemyDragon::ChangeStateEnd, this));

	effHandle_ = -1;

	// 武器
	for (const auto& weapon : weapons_) {
		weapon->LoadEnd();
	}

	// 初期状態設定
	ChangeState(STATE::ROAR);
}

void EnemyDragon::UpdateProcess(void)
{
	EffectManager::GetInstance().SetPos(effHandle_, transform_.pos);
	preMoveDir_ = moveDir_;
	// ターゲットの方向更新
	moveDir_ = GetTargetDir();

	// 死亡判定（死亡・終了ステート以外でHPが尽きていれば死亡へ遷移）
	if (state_ != STATE::DEAD && state_ != STATE::END && GetIsDead())
	{
		ChangeState(STATE::DEAD);
		return;
	}

	// 無敵タイマーと攻撃判定フラグを更新
	UpdateInvincibleTimer();
	UpdateAttackActionFlag();

	// 状態別更新
	stateUpdate_();

	// ボーン追従コライダー位置とモーション固定位置・武器を更新
	UpdateBoneColliders();
	SetFrameUserLocalPos(LOCK_POS, LOCK_FRAME_NO);
	UpdateWeapons();
}

void EnemyDragon::CollisionCapsule(void)
{
	PushCapsuleOutOfStage(ColliderBase::TAG::GROUND, true);
}

void EnemyDragon::UpdateHitCollider(void)
{
	// 無敵中ならループを回す前に終了
	if (isInvincible_)return;

	int capsuleType = static_cast<int>(ColliderBase::SHAPE::CAPSULE);
	if (ownColliders_.count(capsuleType) == 0)return;

	float damage = 0.0f;
	VECTOR hitPos = AsoUtility::VECTOR_ZERO;

	for (const auto& col : ownColliders_.at(capsuleType))
	{
		if (!col || !col->GetIsCollider())continue;

		for (const auto& hit : col->GetHitColliders())
		{
			auto targetCol = hit.lock();
			if (!targetCol || !targetCol->GetIsCollider())continue;

			// プレイヤーの武器から攻撃を受けた場合
			if (targetCol->GetTag() != ColliderBase::TAG::PLAYER_WEAPON)continue;
			damage = DAMAGE_HIT_PLAYER_WEAPON;

			// ヒットしたカプセルの中心座標を計算して保持
			auto cap = std::dynamic_pointer_cast<ColliderCapsule>(col);
			if (cap)
			{
				VECTOR diff = VSub(cap->GetPosTop(), cap->GetPosDown());
				hitPos = VAdd(cap->GetPosDown(), VScale(diff, AsoUtility::HALF));
			}
			break;
		}

		// すでにヒットが確定していれば外側のループも抜ける
		if (damage > 0.0f)break;
	}

	// ダメージが発生していればループの外で適用
	if (damage > 0.0f)
	{
		ApplyDamage(hitPos, damage);
	}
}

void EnemyDragon::ApplyDamage(const VECTOR& hitPos, float damageAmount)
{
	// HP減算と無敵時間の設定
	TakeDamage(damageAmount);
	isInvincible_ = true;
	invincibleTimer_ = INVINCIBLE_TIME;

	// 出血エフェクトの再生・座標・スケール設定
	EffectManager::GetInstance().PlayEffect(
		EffectManager::EFFECT_ID::BLOOD,
		hitPos,
		AsoUtility::VECTOR_ZERO,
		EFFECT_BLOOD_SCALE);

	// 被弾SEの再生
	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::PLAYER_WEAPON_SE2);
}

void EnemyDragon::ChangeState(STATE state)
{
	// 自身の状態列挙を更新し、基底クラス側の状態遷移を実行
	state_ = state;
	EnemyBase::ChangeState(static_cast<int>(state_));
}

void EnemyDragon::ChangeStateThink(void)
{
	// 思考状態へ遷移し、待機モーション再生後に距離・乱数で次行動を決定
	stateUpdate_ = std::bind(&EnemyDragon::UpdateThink, this);

	animationController_->Play(
		static_cast<int>(ANIM_TYPE::IDLE), true);

	if (!targetPos_)
	{
		ChangeState(STATE::IDLE);
		return;
	}

	const VECTOR& targetPos = *targetPos_;
	float diff = VSize(VSub(targetPos, transform_.pos));

	if (attribute_ == ATTRIBUTE::ABOVE_GROUND)
	{
		SelectGroundNextState(diff);
		return;
	}

	if (attribute_ == ATTRIBUTE::AIR)
	{
		SelectAirNextState(diff);
	}
}

void EnemyDragon::ChangeStateIdle(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateIdle, this);
	// ランダムな待機時間 (1.0f ～ 3.0f)
	step_ = STATE_WAIT_BASE_SEC + static_cast<float>(GetRand(STATE_END_RAND));
	// 移動量ゼロ
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 待機アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::IDLE), true);
}

void EnemyDragon::ChangeStateRoar(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateRoar, this);

	// 移動量ゼロ
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 咆哮エフェクト再生
	effHandle_ = EffectManager::GetInstance().PlayEffect(
		EffectManager::EFFECT_ID::ROAR,
		MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH),
		AsoUtility::VECTOR_ZERO,
		EFFECT_ROAR_SCALE);

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ROAR);

	// 咆哮アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::ROAR), false);
}

void EnemyDragon::ChangeStateCharge(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateCharge, this);

	// 移動量ゼロ
	movePow_ = AsoUtility::VECTOR_ZERO;

	// ランダムな待機時間 (1.0f ～ 3.0f)
	step_ = STATE_WAIT_BASE_SEC + static_cast<float>(GetRand(STATE_END_RAND));

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ROAR);

	// 咆哮アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::ROAR), false);
}

void EnemyDragon::ChangeStatePatrol(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdatePatrol, this);

	// 移動量ゼロ
	movePow_ = AsoUtility::VECTOR_ZERO;

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_WALK, true);
	SoundManager::GetInstance().SetSpeed(SoundManager::SOUND_ID::ENEMY_WALK, SE_SPEED_PATROL);
	// 歩行アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::WALK), true);
}

void EnemyDragon::ChangeStateFlying(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFlying, this);

	// 移動量ゼロ
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 飛行アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::FLYING), true);
}

void EnemyDragon::ChangeStateFallingAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFallingAttack, this);

	attackCnt_ = 0.0f;

	// 落下攻撃アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::FLYING_ATTACK), false);

	animationController_->SetStep(FLYING_ATTACK_ANIM_STATE_TIME);
}

void EnemyDragon::ChangeStateFlyingAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFlyingAttack, this);
	attackCnt_ = 0.0f;

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_AIR_BREATH1);

	// 空中攻撃アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::FLYING_ATTACK), false);

	animationController_->SetStep(FLYING_ATTACK_ANIM_STATE_TIME);
}

void EnemyDragon::ChangeStateBreathAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateBreathAttack, this);
	attackCnt_ = 0.0f;

	if (targetPos_)
	{
		const VECTOR& targetPos = *targetPos_;
		VECTOR dir = VNorm(VSub(targetPos, transform_.pos));

		for (const auto& weapon : weapons_)
		{
			if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::BREATH)
			{
				continue;
			}

			WeaponBreath* weaponBreath = dynamic_cast<WeaponBreath*>(weapon.get());
			if (weaponBreath)
			{
				weaponBreath->ClearCollider();
				weaponBreath->SetMoveDir(dir);
			}
		}
	}

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_BREATH1);

	animationController_->Play(static_cast<int>(ANIM_TYPE::BREATH_ATTACK), false);
}

void EnemyDragon::ChangeStateMeleeAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateMeleeAttack, this);

	// 噛みつき攻撃アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::MELEE_ATTACK), false);
}

void EnemyDragon::ChangeStateHover(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateHover, this);

	// ランダムな待機時間 (1.0f ～ 3.0f)
	step_ = STATE_WAIT_BASE_SEC + static_cast<float>(GetRand(STATE_END_RAND));

	// 移動量ゼロ
	movePow_ = AsoUtility::VECTOR_ZERO;

	// ホバリングアニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::HOVER), true);
}

void EnemyDragon::ChangeStateTakeOff(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateTakeOff, this);

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_AIR, true);

	animationController_->Play(
		static_cast<int>(ANIM_TYPE::TAKEOFF), false);
}

void EnemyDragon::ChangeStateLanding(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateLanding, this);

	// 着地アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::LANDING), false);
}

void EnemyDragon::ChangeStateDead(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateDead, this);

	// 死亡アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::DIE), false);
}

void EnemyDragon::UpdateThink(void)
{
}

void EnemyDragon::UpdateIdle(void)
{
	step_ -= scnMng_.GetDeltaTime();
	if (step_ < 0.0f)
	{
		// 待機終了
		ChangeState(STATE::THINK);
		return;
	}
}

void EnemyDragon::UpdateRoar(void)
{
	EffectManager::GetInstance().SetPos(
		effHandle_,
		MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH));

	if (animationController_->GetIsEnd())
	{
		// 待機終了
		attribute_ = ATTRIBUTE::ABOVE_GROUND;
		ChangeState(STATE::THINK);
		return;
	}
}

void EnemyDragon::UpdateCharge(void)
{
	EffectManager::GetInstance().Stop(effHandle_);
	effHandle_ = -1;
	ChangeState(STATE::IDLE);
	SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_WALK);
}

void EnemyDragon::UpdatePatrol(void)
{
	// ターゲット方向へ向かって歩行移動
	step_ -= scnMng_.GetDeltaTime();
	moveSpeed_ = SPEED_MOVE;
	movePow_ = VScale(moveDir_, moveSpeed_);

	if (ShouldEndMoveByAttackRange())
	{
		ChangeState(STATE::IDLE);
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_WALK);
	}
}

void EnemyDragon::UpdateFallingAttack(void)
{
	// 空中高度を維持したまま落下攻撃モーションを進行
	isJump_ = true;
	transform_.pos.y = MAX_HEIGHT;
	moveDir_ = preMoveDir_;

	const float currentStep = animationController_->GetPlayAnim().step;

	// 発射ステップ到達時に口元から火球を発射
	if (currentStep >= FLYING_ATTACK_FIRE_STEP && attackCnt_ == 0.0f)
	{
		attackCnt_ = 1.0f;
		FireFireball();
	}

	// モーション終了で空中ホバリング状態へ復帰
	if (currentStep >= FLYING_ATTACK_END_STEP
		|| animationController_->GetIsEnd())
	{
		ChangeState(STATE::HOVER);
	}
}

void EnemyDragon::UpdateFlying(void)
{
	// 飛行高度を保ちつつターゲットへ接近
	isJump_ = true;
	transform_.pos.y = MAX_HEIGHT;
	step_ -= scnMng_.GetDeltaTime();
	moveSpeed_ = SPEED_MOVE;
	movePow_ = VScale(moveDir_, moveSpeed_);

	if (ShouldEndMoveByAttackRange())
	{
		ChangeState(STATE::HOVER);
	}
}

void EnemyDragon::UpdateFlyingAttack(void)
{
	// 飛行高度を維持し、発射タイミングに合わせて火球を射出
	isJump_ = true;
	transform_.pos.y = MAX_HEIGHT;
	moveDir_ = preMoveDir_;

	const float currentStep = animationController_->GetPlayAnim().step;

	if (currentStep >= FLYING_ATTACK_FIRE_STEP && attackCnt_ == 0.0f)
	{
		attackCnt_ = 1.0f; // 発射済み
		FireFireball();
	}

	// 発射後のモーション完了でホバリングへ遷移
	if (attackCnt_ > 0.0f
		&& (currentStep >= FLYING_ATTACK_END_STEP
			|| animationController_->GetIsEnd()))
	{
		ChangeState(STATE::HOVER);
	}
}

void EnemyDragon::UpdateBreathAttack(void)
{
	moveDir_ = preMoveDir_;
	const float currentStep = animationController_->GetPlayAnim().step;

	if (currentStep >= BREATH_SE2_START_STEP && currentStep <= BREATH_SE2_END_STEP)
	{
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_BREATH1);
		SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_BREATH2);
	}

	// 終了ステップより前の時だけ攻撃ループを行う
	if (currentStep >= BREATH_ATTACK_START_STEP && currentStep < BREATH_WEAPON_END_STEP)
	{
		if (attackCnt_ <= BREATH_ATTACK_DURATION)
		{
			animationController_->SetSpecificTime(BREATH_ANIM_LOOP_START, BREATH_ANIM_LOOP_END, true);
			attackCnt_ += SceneManager::GetInstance().GetDeltaTime();

			for (const auto& weapon : weapons_)
			{
				if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::BREATH)
				{
					continue;
				}

				auto* weaponBreath = dynamic_cast<WeaponBreath*>(weapon.get());
				if (weaponBreath)
				{
					weaponBreath->SetIsAttack(true);
				}
			}
		}
		else
		{
			animationController_->SetSpecificTime(0.0f, 0.0f, false);
		}
	}
	else if (currentStep >= BREATH_WEAPON_END_STEP)
	{
		// ブレス終了ステップ以降になったら根元を縮め始める
		for (const auto& weapon : weapons_)
		{
			if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::BREATH)
			{
				continue;
			}

			auto* weaponBreath = dynamic_cast<WeaponBreath*>(weapon.get());
			if (weaponBreath)
			{
				weaponBreath->SetIsEnd(true);
			}
		}
	}

	// モーション終了で待機状態へ遷移（判定が残っていても確実に消去する）
	if (currentStep >= BREATH_ATTACK_END_STEP || animationController_->GetIsEnd())
	{
		for (const auto& weapon : weapons_)
		{
			if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::BREATH)
			{
				continue;
			}
			weapon->ClearCollider();
		}
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_BREATH2);
		ChangeState(STATE::IDLE);
	}
}

void EnemyDragon::UpdateMeleeAttack(void)
{
	// 噛みつきSE再生区間なら攻撃SEを鳴らす
	if (animationController_->GetPlayAnim().step >= MELEE_ATTACK_SE_START_STEP
		&& animationController_->GetPlayAnim().step <= MELEE_ATTACK_COLLIDER)
	{
		SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ATTACK);
	}

	// 攻撃発生ステップ以降は向きを固定
	if (animationController_->GetPlayAnim().step >= MELEE_MOVE_DIR_LOCK_STEP)
	{
		moveDir_ = preMoveDir_;
	}

	// モーション終了で待機状態へ戻る
	if (animationController_->GetIsEnd())
	{
		ChangeState(STATE::IDLE);
	}
}

void EnemyDragon::UpdateHover(void)
{
	// 空中高度を維持してホバリングタイマーを減算
	transform_.pos.y = MAX_HEIGHT;

	step_ -= scnMng_.GetDeltaTime();
	if (step_ < 0.0f)
	{
		// 待機終了
		ChangeState(STATE::THINK);
	}
}

void EnemyDragon::UpdateTakeOff(void)
{
	// 規定高度に達するまで上昇を続け、到達後に空中状態へ移行
	isJump_ = true;
	if (transform_.pos.y <= MAX_HEIGHT)
	{
		float jumpSpeed = TAKEOFF_SPEED * scnMng_.GetDeltaTime();
		jumpPow_ = VAdd(jumpPow_, VScale(AsoUtility::DIR_U, jumpSpeed));
	}
	else
	{
		attribute_ = ATTRIBUTE::AIR;
		ChangeState(STATE::HOVER);
	}
}

void EnemyDragon::UpdateLanding(void)
{
	// 着地モーション完了で地上属性へ戻し、羽ばたきSEを停止
	if (animationController_->GetIsEnd())
	{
		attribute_ = ATTRIBUTE::ABOVE_GROUND;
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_AIR);
		ChangeState(STATE::IDLE);
	}
}

void EnemyDragon::UpdateDead(void)
{
	// 死亡アニメーション終了後にフェード進行タイマーを更新して終了状態へ遷移
	moveDir_ = preMoveDir_;

	if (animationController_->GetIsEnd())
	{
		deathAnimationTime_ += DIE_FADE_SPEED * SceneManager::GetInstance().GetDeltaTime();
		if (deathAnimationTime_ > DIE_END_THRESHOLD)
		{
			deathAnimationTime_ = DIE_END_THRESHOLD;
			ChangeState(STATE::END);
		}
	}
}

void EnemyDragon::Draw(void)
{
	// 基底クラスのモデル・武器描画を実行
	CharacterBase::Draw();
}

void EnemyDragon::Release(void)
{
	// 再生中エフェクトを停止してから基底クラスの解放処理を実行
	EffectManager::GetInstance().Stop(effHandle_);
	effHandle_ = -1;
	CharacterBase::Release();
}

void EnemyDragon::UpdateProcessPost(void)
{
	// 基底クラス側の後更新処理を実行
	EnemyBase::UpdateProcessPost();
}

void EnemyDragon::ChangeStateNone(void)
{
	// 無状態用更新ハンドラを設定
	stateUpdate_ = std::bind(&EnemyDragon::UpdateNone, this);
}

void EnemyDragon::ChangeStateEnd(void)
{
	// 終了状態用更新ハンドラを設定
	stateUpdate_ = std::bind(&EnemyDragon::UpdateEnd, this);
}

void EnemyDragon::UpdateEnd(void)
{
	// 終了状態では直前の向きを維持して待機
	moveDir_ = preMoveDir_;
}

void EnemyDragon::UpdateInvincibleTimer(void)
{
	if (!isInvincible_)
	{
		return;
	}
	invincibleTimer_ -= scnMng_.GetDeltaTime();
	if (invincibleTimer_ <= 0.0f)
	{
		isInvincible_ = false;
		invincibleTimer_ = 0.0f;
	}
}

void EnemyDragon::UpdateAttackActionFlag(void)
{
	bool isAction = (state_ == STATE::CHARGE || state_ == STATE::MELEE_ATTACK);
	int capsuleType = static_cast<int>(ColliderBase::SHAPE::CAPSULE);
	if (ownColliders_.count(capsuleType) == 0)
	{
		return;
	}

	for (const auto& col : ownColliders_.at(capsuleType))
	{
		auto colliderCapsule = std::dynamic_pointer_cast<ColliderCapsule>(col);
		if (colliderCapsule)
		{
			colliderCapsule->SetIsAction(isAction);
		}
	}
}

void EnemyDragon::UpdateBoneColliders(void)
{
	int capsuleType = static_cast<int>(ColliderBase::SHAPE::CAPSULE);
	if (ownColliders_.count(capsuleType) == 0)
	{
		return;
	}

	const auto& cols = ownColliders_.at(capsuleType);
	int cnt = 0;
	for (const auto& col : cols)
	{
		if (col->GetTag() != ColliderBase::TAG::ENEMY)
		{
			continue;
		}

		auto colliderCapsule = std::dynamic_pointer_cast<ColliderCapsule>(col);
		if (!colliderCapsule || cnt >= static_cast<int>(std::size(ENEMY_CAPSULE_FRAMES)))
		{
			continue;
		}

		int topFrame = ENEMY_CAPSULE_FRAMES[cnt].top;
		int downFrame = ENEMY_CAPSULE_FRAMES[cnt].down;
		VECTOR tFramePos = MV1GetFramePosition(transform_.modelId, topFrame);
		VECTOR dFramePos = MV1GetFramePosition(transform_.modelId, downFrame);

		if (colliderCapsule->GetPartTag() == static_cast<int>(PART_TAG::BODY))
		{
			colliderCapsule->SetRadius(BODY_RADIUS);
			tFramePos.y += BODY_COL_OFFSET_Y;
			dFramePos.y += BODY_COL_OFFSET_Y;
		}
		else if (colliderCapsule->GetPartTag() == static_cast<int>(PART_TAG::NECK)
			|| colliderCapsule->GetPartTag() == static_cast<int>(PART_TAG::TAIL))
		{
			colliderCapsule->SetRadius(NECK_TAIL_RADIUS);
			tFramePos.y += NECK_TAIL_COL_OFFSET_Y;
			dFramePos.y += NECK_TAIL_COL_OFFSET_Y;
		}

		colliderCapsule->SetLocalPosTop(tFramePos);
		colliderCapsule->SetLocalPosDown(dFramePos);

		if (colliderCapsule->GetPartTag() == static_cast<int>(PART_TAG::HEAD))
		{
			colliderCapsule->SetIsCollider(!isInvincible_);
		}
		cnt++;
	}
}

void EnemyDragon::UpdateWeapons(void)
{
	for (const auto& weapon : weapons_)
	{
		weapon->Update();
	}
}

void EnemyDragon::FireFireball(void)
{
	if (!targetPos_)
	{
		return;
	}

	VECTOR mouthPos = MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH);
	VECTOR dir = VNorm(VSub(*targetPos_, mouthPos));

	for (const auto& weapon : weapons_)
	{
		if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::FIREBALL)
		{
			continue;
		}

		auto* weaponFireball = dynamic_cast<WeaponFireball*>(weapon.get());
		if (weaponFireball)
		{
			weaponFireball->Shot(dir);
		}
	}
}

bool EnemyDragon::ShouldEndMoveByAttackRange(void) const
{
	if (!targetPos_)
	{
		return false;
	}

	int rand = GetRand(STATE_END_RAND);
	float diff = VSize(VSub(*targetPos_, transform_.pos));
	return diff <= ATTACK_RANGE_DISTANCES[rand];
}

void EnemyDragon::SelectGroundNextState(float diff)
{
	int rand = GetRand(STATE_RAND);
	if (rand < AI_PROB_TAKEOFF)
	{
		ChangeState(STATE::TAKEOFF);
		return;
	}

	if (diff < AI_DIST_NEAR)
	{
		rand = GetRand(STATE_RAND);
		ChangeState((rand < AI_PROB_MELEE_IN_NEAR) ? STATE::MELEE_ATTACK : STATE::CHARGE);
		return;
	}

	if (diff <= AI_DIST_FAR)
	{
		rand = GetRand(STATE_RAND);
		if (rand < AI_PROB_PATROL_IN_MID)
		{
			ChangeState(STATE::PATROL);
		}
		else if (rand < AI_PROB_CHARGE_IN_MID)
		{
			ChangeState(STATE::CHARGE);
		}
		else
		{
			ChangeState(STATE::BREATH_ATTACK);
		}
		return;
	}

	ChangeState(STATE::PATROL);
}

void EnemyDragon::SelectAirNextState(float diff)
{
	int rand = GetRand(STATE_RAND);
	if (rand < AI_PROB_LANDING)
	{
		ChangeState(STATE::LANDING);
		return;
	}

	if (diff < AI_DIST_MID)
	{
		ChangeState(STATE::FALLING_ATTACK);
		return;
	}

	if (diff <= AI_DIST_FAR)
	{
		ChangeState(STATE::FLYING_ATTACK);
		return;
	}

	ChangeState(STATE::FLYING);
}
