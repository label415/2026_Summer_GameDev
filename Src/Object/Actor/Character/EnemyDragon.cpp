#include <DxLib.h>
#include "../../../Utility/AsoUtility.h"
#include "../../../Utility/CollisionUtility.h"
#include "../../../Manager/Common/ResourceManager.h"
#include "../../../Manager/Common/SoundManager.h"
#include "../../../Manager/Common/SceneManager.h"
#include "../../Common/AnimationController.h"
#include "../../Common/Collider/ColliderLine.h"
#include "../../Common/Collider/ColliderCapsule.h"
#include "../../Common/Collider/ColliderModel.h"
#include "../../Common/Collider/ColliderSphere.h"
#include "../../Common/Collider/ColliderBase.h"
#include "../../../Utility/ModelFrameUtility.h"
#include "../../../Common/Quaternion.h"
#include "../Weapon/WeaponBreath.h"
#include "../Weapon/WeaponBase.h"
#include "../Weapon/WeaponFireball.h"
#include "../../../Application.h"
#include "../../../Manager/Common/EffectManager.h"
#include "EnemyDragon.h"

EnemyDragon::EnemyDragon(void)
	: CharacterBase()
	, attribute_(ATTRIBUTE::NONE)
	, attackCnt_(0.0f)
	, step_(0.0f)
	, preMoveDir_(AsoUtility::VECTOR_ZERO)
{
}

void EnemyDragon::Load(void)
{
	// ドラゴンモデルの非同期読み込みを要求
	resMng_.Load(ResourceManager::SRC::MODEL_ENEMY_DRAGON);

	// 2つの武器を初期化時に生成
	VECTOR defaultDir = transform_.GetForward();

	auto weaponBreath = std::make_unique<WeaponBreath>(transform_, defaultDir, FRAME_NO_MOUTH);
	weapons_.push_back(std::move(weaponBreath));

	auto weaponFireball = std::make_unique<WeaponFireball>(transform_, defaultDir, FRAME_NO_MOUTH);
	weapons_.push_back(std::move(weaponFireball));

	LoadWeapons();
}

void EnemyDragon::InitResource(void)
{
	// 読み込み済みドラゴンモデルを複製設定
	transform_.SetModel(
		resMng_.LoadModelDuplicate(ResourceManager::SRC::MODEL_ENEMY_DRAGON));
}

void EnemyDragon::InitTransform(void)
{
	// ドラゴン本体のトランスフォーム初期化
	transform_.pos = DEFAULT_POS;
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

	bodyCapsules_.clear();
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
		bodyCapsules_.push_back(hitCapsule);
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

	struct AnimDef
	{
		ANIM_TYPE type;
		float speed;
	};
	const AnimDef animDefs[] = {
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
	for (const auto& def : animDefs)
	{
		const int type = static_cast<int>(def.type);
		animationController_->AddInFbx(type, def.speed, type);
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

	// 基底側の共通初期化・武器のロード後初期化を実行
	CharacterBase::InitPost();

	// 初期状態設定
	ChangeState(STATE::ROAR);
}

WeaponBase* EnemyDragon::FindWeapon(WeaponBase::WEAPON_TYPE type) const
{
	for (const auto& weapon : weapons_)
	{
		if (weapon && weapon->GetWeaponType() == type)
		{
			return weapon.get();
		}
	}
	return nullptr;
}

void EnemyDragon::UpdateBodyColliders(bool isAction)
{
	const size_t count = (std::min)(bodyCapsules_.size(), std::size(ENEMY_CAPSULE_FRAMES));
	for (size_t i = 0; i < count; ++i)
	{
		auto& colliderCapsule = bodyCapsules_[i];
		if (!colliderCapsule)
		{
			continue;
		}

		colliderCapsule->SetIsAction(isAction);

		VECTOR tFramePos = MV1GetFramePosition(transform_.modelId, ENEMY_CAPSULE_FRAMES[i].top);
		VECTOR dFramePos = MV1GetFramePosition(transform_.modelId, ENEMY_CAPSULE_FRAMES[i].down);

		const int partTag = colliderCapsule->GetPartTag();
		if (partTag == static_cast<int>(PART_TAG::BODY))
		{
			colliderCapsule->SetRadius(BODY_RADIUS);
			tFramePos.y += BODY_COL_OFFSET_Y;
			dFramePos.y += BODY_COL_OFFSET_Y;
		}
		else if (partTag == static_cast<int>(PART_TAG::NECK)
			|| partTag == static_cast<int>(PART_TAG::TAIL))
		{
			colliderCapsule->SetRadius(NECK_TAIL_RADIUS);
			tFramePos.y += NECK_TAIL_COL_OFFSET_Y;
			dFramePos.y += NECK_TAIL_COL_OFFSET_Y;
		}

		colliderCapsule->SetLocalPosTop(tFramePos);
		colliderCapsule->SetLocalPosDown(dFramePos);

		if (partTag == static_cast<int>(PART_TAG::HEAD))
		{
			colliderCapsule->SetIsCollider(!isInvincible_);
		}
	}
}

void EnemyDragon::UpdateProcess(void)
{
	SyncEffectPos();
	preMoveDir_ = moveDir_;
	// ターゲットの方向更新
	moveDir_ = GetTargetDir();

	// 無敵タイマー更新
	UpdateInvincibleTimer();

	// HPが尽きていれば共通で死亡状態へ遷移
	if (GetIsDead() && GetState() != STATE::DEAD && GetState() != STATE::END)
	{
		ChangeState(STATE::DEAD);
	}

	// 状態別更新
	stateUpdate_();

	// 部位カプセルの攻撃フラグ・ボーン追従座標を一括更新
	const STATE state = GetState();
	const bool isAction = (state == STATE::CHARGE || state == STATE::MELEE_ATTACK);
	UpdateBodyColliders(isAction);

	SetFrameUserLocalPos(LOCK_POS, LOCK_FRAME_NO);

	// 武器更新
	UpdateWeapons();
}

bool EnemyDragon::ShouldPushCapsule(const ColliderBase& col) const
{
	return col.GetTag() == ColliderBase::TAG::GROUND;
}

void EnemyDragon::UpdateHitCollider(void)
{
	// 移動・カプセル押し戻し・重力判定を実行
	CharacterBase::UpdateHitCollider();

	// 無敵中ならループを回す前に終了
	if (isInvincible_)
	{
		return;
	}

	float damage = 0.0f;
	VECTOR hitPos = AsoUtility::VECTOR_ZERO;

	for (const auto& col : bodyCapsules_)
	{
		if (!col || !col->GetIsCollider())
		{
			continue;
		}

		for (const auto& hit : col->GetHitColliders())
		{
			auto targetCol = hit.lock();
			if (!targetCol || !targetCol->GetIsCollider())
			{
				continue;
			}

			// プレイヤーの武器から攻撃を受けた場合
			if (targetCol->GetTag() != ColliderBase::TAG::PLAYER_WEAPON)
			{
				continue;
			}
			damage = DAMAGE_HIT_PLAYER_WEAPON;
			hitPos = col->GetCenterPos();
			break;
		}

		// すでにヒットが確定していれば外側のループも抜ける
		if (damage > 0.0f)
		{
			break;
		}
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
	// 基底クラス側の状態ID更新および初期処理を実行
	CharacterBase::ChangeState(static_cast<int>(state));
}

EnemyDragon::STATE EnemyDragon::SelectGroundState(float diff) const
{
	if (GetRand(STATE_RAND) < AI_PROB_TAKEOFF)
	{
		return STATE::TAKEOFF;
	}

	if (diff < AI_DIST_NEAR)
	{
		return (GetRand(STATE_RAND) < AI_PROB_MELEE_IN_NEAR)
			? STATE::MELEE_ATTACK
			: STATE::CHARGE;
	}

	if (diff <= AI_DIST_FAR)
	{
		const int rand = GetRand(STATE_RAND);
		if (rand < AI_PROB_PATROL_IN_MID)
		{
			return STATE::PATROL;
		}
		if (rand < AI_PROB_CHARGE_IN_MID)
		{
			return STATE::CHARGE;
		}
		return STATE::BREATH_ATTACK;
	}

	return STATE::PATROL;
}

EnemyDragon::STATE EnemyDragon::SelectAirState(float diff) const
{
	if (GetRand(STATE_RAND) < AI_PROB_LANDING)
	{
		return STATE::LANDING;
	}
	if (diff < AI_DIST_MID)
	{
		return STATE::FALLING_ATTACK;
	}
	if (diff <= AI_DIST_FAR)
	{
		return STATE::FLYING_ATTACK;
	}
	return STATE::FLYING;
}

void EnemyDragon::ChangeStateThink(void)
{
	// 思考状態へ遷移し、待機モーション再生後に距離・乱数で次行動を決定
	stateUpdate_ = std::bind(&EnemyDragon::UpdateThink, this);
	animationController_->Play(static_cast<int>(ANIM_TYPE::IDLE), true);

	if (targetPos_ == nullptr)
	{
		return;
	}

	const float diff = VSize(VSub(*targetPos_, transform_.pos));
	if (attribute_ == ATTRIBUTE::ABOVE_GROUND)
	{
		ChangeState(SelectGroundState(diff));
		return;
	}
	if (attribute_ == ATTRIBUTE::AIR)
	{
		ChangeState(SelectAirState(diff));
	}
}

void EnemyDragon::ChangeStateIdle(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateIdle, this);
	// ランダムな待機時間 (1.0f ～ 3.0f)
	step_ = STATE_MIN_WAIT_TIME + static_cast<float>(GetRand(STATE_END_RAND));
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 待機アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::IDLE), true);
}

void EnemyDragon::ChangeStateRoar(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateRoar, this);
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 咆哮エフェクト再生
	effHandle_ = EffectManager::GetInstance().PlayEffect(
		EffectManager::EFFECT_ID::ROAR,
		MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH),
		AsoUtility::VECTOR_ZERO,
		EFFECT_ROAR_SCALE);

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ROAR);

	// 咆哮アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::ROAR), false);
}

void EnemyDragon::ChangeStateCharge(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateCharge, this);
	movePow_ = AsoUtility::VECTOR_ZERO;

	// ランダムな待機時間 (1.0f ～ 3.0f)
	step_ = STATE_MIN_WAIT_TIME + static_cast<float>(GetRand(STATE_END_RAND));

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ROAR);

	// 咆哮アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::ROAR), false);
}

void EnemyDragon::ChangeStatePatrol(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdatePatrol, this);
	movePow_ = AsoUtility::VECTOR_ZERO;

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_WALK, true);
	SoundManager::GetInstance().SetSpeed(SoundManager::SOUND_ID::ENEMY_WALK, SE_SPEED_PATROL);

	// 歩行アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::WALK), true);
}

void EnemyDragon::ChangeStateFlying(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFlying, this);
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 飛行アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::FLYING), true);
}

void EnemyDragon::ChangeStateFallingAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFallingAttack, this);
	attackCnt_ = 0.0f;

	// 落下攻撃アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::FLYING_ATTACK), false);
	animationController_->SetStep(FLYING_ATTACK_ANIM_STATE_TIME);
}

void EnemyDragon::ChangeStateFlyingAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFlyingAttack, this);
	attackCnt_ = 0.0f;

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_AIR_BREATH1);

	// 空中火球攻撃アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::FLYING_ATTACK), false);
	animationController_->SetStep(FLYING_ATTACK_ANIM_STATE_TIME);
}

void EnemyDragon::ChangeStateBreathAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateBreathAttack, this);
	attackCnt_ = 0.0f;

	if (targetPos_ != nullptr)
	{
		VECTOR dir = VNorm(VSub(*targetPos_, transform_.pos));
		if (WeaponBase* weaponBreath = FindWeapon(WeaponBase::WEAPON_TYPE::BREATH))
		{
			weaponBreath->ClearCollider();
			weaponBreath->SetMoveDir(dir);
		}
	}

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_BREATH1);
	animationController_->Play(static_cast<int>(ANIM_TYPE::BREATH_ATTACK), false);
}

void EnemyDragon::ChangeStateMeleeAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateMeleeAttack, this);

	// 噛みつき攻撃アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::MELEE_ATTACK), false);
}

void EnemyDragon::ChangeStateHover(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateHover, this);
	// ランダムな待機時間 (1.0f ～ 3.0f)
	step_ = STATE_MIN_WAIT_TIME + static_cast<float>(GetRand(STATE_END_RAND));
	movePow_ = AsoUtility::VECTOR_ZERO;

	// ホバリングアニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::HOVER), true);
}

void EnemyDragon::ChangeStateTakeOff(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateTakeOff, this);

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_AIR, true);
	animationController_->Play(static_cast<int>(ANIM_TYPE::TAKEOFF), false);
}

void EnemyDragon::ChangeStateLanding(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateLanding, this);

	// 着地アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::LANDING), false);
}

void EnemyDragon::ChangeStateDead(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateDead, this);

	// 死亡アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::DIE), false);
}

void EnemyDragon::UpdateThink(void)
{
}

void EnemyDragon::UpdateIdle(void)
{
	step_ -= scnMng_.GetDeltaTime();
	if (step_ < 0.0f)
	{
		ChangeState(STATE::THINK);
	}
}

void EnemyDragon::UpdateRoar(void)
{
	EffectManager::GetInstance().SetPos(
		effHandle_,
		MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH));

	if (animationController_->GetIsEnd())
	{
		attribute_ = ATTRIBUTE::ABOVE_GROUND;
		ChangeState(STATE::THINK);
	}
}

void EnemyDragon::UpdateCharge(void)
{
	StopEffect();
	ChangeState(STATE::IDLE);
	SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_WALK);
}

void EnemyDragon::FireFireballAtTarget(void)
{
	if (targetPos_ == nullptr)
	{
		return;
	}

	VECTOR mouthPos = MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH);
	VECTOR dir = VNorm(VSub(*targetPos_, mouthPos));
	if (WeaponBase* weaponFireball = FindWeapon(WeaponBase::WEAPON_TYPE::FIREBALL))
	{
		weaponFireball->Shot(dir);
	}
}

void EnemyDragon::UpdateApproachTarget(float speed, STATE nextState)
{
	step_ -= scnMng_.GetDeltaTime();
	moveSpeed_ = speed;
	movePow_ = VScale(moveDir_, moveSpeed_);

	if (targetPos_ == nullptr)
	{
		return;
	}

	const int rand = GetRand(STATE_END_RAND);
	const float diff = VSize(VSub(*targetPos_, transform_.pos));
	if (diff <= ATTACK_RANGE_DISTANCES[rand])
	{
		ChangeState(nextState);
		if (nextState == STATE::IDLE)
		{
			SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_WALK);
		}
	}
}

void EnemyDragon::UpdatePatrol(void)
{
	UpdateApproachTarget(SPEED_MOVE, STATE::IDLE);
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
		FireFireballAtTarget();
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
	UpdateApproachTarget(SPEED_MOVE, STATE::HOVER);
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
		attackCnt_ = 1.0f;
		FireFireballAtTarget();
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

	WeaponBase* weaponBreath = FindWeapon(WeaponBase::WEAPON_TYPE::BREATH);

	// 終了ステップより前の時だけ攻撃ループを行う
	if (currentStep >= BREATH_ATTACK_START_STEP && currentStep < BREATH_WEAPON_END_STEP)
	{
		if (attackCnt_ <= BREATH_ATTACK_DURATION)
		{
			animationController_->SetSpecificTime(BREATH_ANIM_LOOP_START, BREATH_ANIM_LOOP_END, true);
			attackCnt_ += SceneManager::GetInstance().GetDeltaTime();
			if (weaponBreath)
			{
				weaponBreath->SetIsAttack(true);
			}
		}
		else
		{
			animationController_->SetSpecificTime(0.0f, 0.0f, false);
		}
	}
	else if (currentStep >= BREATH_WEAPON_END_STEP)
	{
		// ステップ40以降になったらブレスの根元を縮め始める
		if (weaponBreath)
		{
			weaponBreath->SetIsEnd(true);
		}
	}

	// モーション終了で待機状態へ遷移
	if (currentStep >= BREATH_ATTACK_END_STEP || animationController_->GetIsEnd())
	{
		if (weaponBreath)
		{
			weaponBreath->ClearCollider();
		}
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_BREATH2);
		ChangeState(STATE::IDLE);
	}
}

void EnemyDragon::UpdateMeleeAttack(void)
{
	// 噛みつきSE再生区間なら攻撃SEを鳴らす
	const float currentStep = animationController_->GetPlayAnim().step;
	if (currentStep >= MELEE_ATTACK_SE_START_STEP
		&& currentStep <= MELEE_ATTACK_COLLIDER)
	{
		SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ATTACK);
	}

	// 攻撃発生ステップ以降は向きを固定
	if (currentStep >= MELEE_MOVE_DIR_LOCK_STEP)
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
		return;
	}

	attribute_ = ATTRIBUTE::AIR;
	ChangeState(STATE::HOVER);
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

	if (animationController_->GetIsEnd() && AdvanceDeathFade())
	{
		ChangeState(STATE::END);
	}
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
