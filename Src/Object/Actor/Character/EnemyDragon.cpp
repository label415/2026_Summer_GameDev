#include "pch.h"
#include "../../../Utility/AsoUtility.h"
#include "../../../Utility/CollisionUtility.h"
#include "../../../Utility/JsonUtility.h"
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
	// パラメータデータ読み込み・登録
	data_.Load();
	maxHp_ = data_.GetStatus().maxHp_;
	hp_ = maxHp_;

	// ドラゴンモデルの非同期読み込みを要求
	resMng_.Load(data_.GetModelKey());

	// 2つの武器を初期化時に生成
	VECTOR defaultDir = transform_.GetForward();
	const int frameNoMouth = data_.GetEffectAndSound().frameNoMouth_;

	auto weaponBreath = std::make_unique<WeaponBreath>(transform_, defaultDir, frameNoMouth);
	weapons_.push_back(std::move(weaponBreath));

	auto weaponFireball = std::make_unique<WeaponFireball>(transform_, defaultDir, frameNoMouth);
	weapons_.push_back(std::move(weaponFireball));

	LoadWeapons();
}

void EnemyDragon::InitResource(void)
{
	// 読み込み済みドラゴンモデルを複製設定
	transform_.SetModel(
		resMng_.LoadModelDuplicate(data_.GetModelKey()));
}

void EnemyDragon::InitTransform(void)
{
	const auto& trans = data_.GetTransform();
	// ドラゴン本体のトランスフォーム初期化
	transform_.pos = trans.defaultPos_;
	transform_.scl = VScale(AsoUtility::VECTOR_ONE, trans.scale_);
	transform_.quaRot = Quaternion::Identity();
	transform_.quaRotLocal = Quaternion::Euler(trans.defaultLocalRot_);
	transform_.Update();
}

void EnemyDragon::InitCollider(void)
{
	const auto& colData = data_.GetCollider();
	// 地面衝突用ラインコライダー
	std::vector<ColliderBase::TAG> lineTargets = { ColliderBase::TAG::STAGE };
	auto groundLine = std::make_shared<ColliderLine>(
		ColliderBase::TAG::GROUND,
		lineTargets,
		&transform_,
		colData.lineParam_.localPosStart,
		colData.lineParam_.localPosEnd
	);
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::LINE)].push_back(groundLine);

	// 各部位の当たり判定カプセル（敵本体・被弾・攻撃用）
	std::vector<ColliderBase::TAG> bodyTargets = {
		ColliderBase::TAG::PLAYER,
		ColliderBase::TAG::PLAYER_WEAPON,
		ColliderBase::TAG::STAGE
	};

	bodyCapsules_.clear();
	for (const auto& framePair : colData.capsuleFrames_)
	{
		auto hitCapsule = std::make_shared<ColliderCapsule>(
			ColliderBase::TAG::ENEMY,
			bodyTargets,
			&colTransform_,
			AsoUtility::VECTOR_ZERO,
			AsoUtility::VECTOR_ZERO,
			colData.hitRadius_,
			framePair.partTag
		);
		bodyCapsules_.push_back(hitCapsule);
		ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)].push_back(hitCapsule);
	}

	auto groundCapsule = std::make_shared<ColliderCapsule>(
		ColliderBase::TAG::GROUND,
		lineTargets,
		&transform_,
		colData.capsuleParam_.localPosTop,
		colData.capsuleParam_.localPosDown,
		colData.capsuleParam_.radius
	);
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)].push_back(groundCapsule);
}

void EnemyDragon::InitAnimation(void)
{
	animationController_ = std::make_unique<AnimationController>(transform_.modelId);

	// FBX内のアニメーション設定
	for (const auto& def : data_.GetAnimDefs())
	{
		animationController_->AddInFbx(def.type, def.speed, def.type);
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
	const auto& colData = data_.GetCollider();
	const auto& capsuleFrames = colData.capsuleFrames_;
	const size_t count = (std::min)(bodyCapsules_.size(), capsuleFrames.size());
	for (size_t i = 0; i < count; ++i)
	{
		auto& colliderCapsule = bodyCapsules_[i];
		if (!colliderCapsule)
		{
			continue;
		}

		colliderCapsule->SetIsAction(isAction);

		VECTOR tFramePos = MV1GetFramePosition(transform_.modelId, capsuleFrames[i].top);
		VECTOR dFramePos = MV1GetFramePosition(transform_.modelId, capsuleFrames[i].down);

		const int partTag = colliderCapsule->GetPartTag();
		if (partTag == static_cast<int>(PART_TAG::BODY))
		{
			colliderCapsule->SetRadius(colData.bodyRadius_);
			tFramePos.y += colData.bodyColOffsetY_;
			dFramePos.y += colData.bodyColOffsetY_;
		}
		else if (partTag == static_cast<int>(PART_TAG::NECK)
			|| partTag == static_cast<int>(PART_TAG::TAIL))
		{
			colliderCapsule->SetRadius(colData.neckTailRadius_);
			tFramePos.y += colData.neckTailColOffsetY_;
			dFramePos.y += colData.neckTailColOffsetY_;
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

	SetFrameUserLocalPos(data_.GetAnim().lockPos_, data_.GetAnim().lockFrameNo_);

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
			damage = data_.GetStatus().damageHitPlayerWeapon_;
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
	invincibleTimer_ = data_.GetStatus().invincibleTime_;

	// 出血エフェクトの再生・座標・スケール設定
	EffectManager::GetInstance().PlayEffect(
		EffectManager::EFFECT_ID::BLOOD,
		hitPos,
		AsoUtility::VECTOR_ZERO,
		data_.GetEffectAndSound().effectBloodScale_);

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
	const auto& ai = data_.GetAi();
	if (GetRand(ai.stateRand_) < ai.probTakeoff_)
	{
		return STATE::TAKEOFF;
	}

	if (diff < ai.distNear_)
	{
		return (GetRand(ai.stateRand_) < ai.probMeleeInNear_)
			? STATE::MELEE_ATTACK
			: STATE::CHARGE;
	}

	if (diff <= ai.distFar_)
	{
		const int rand = GetRand(ai.stateRand_);
		if (rand < ai.probPatrolInMid_)
		{
			return STATE::PATROL;
		}
		if (rand < ai.probChargeInMid_)
		{
			return STATE::CHARGE;
		}
		return STATE::BREATH_ATTACK;
	}

	return STATE::PATROL;
}

EnemyDragon::STATE EnemyDragon::SelectAirState(float diff) const
{
	const auto& ai = data_.GetAi();
	if (GetRand(ai.stateRand_) < ai.probLanding_)
	{
		return STATE::LANDING;
	}
	if (diff < ai.distMid_)
	{
		return STATE::FALLING_ATTACK;
	}
	if (diff <= ai.distFar_)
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
	const auto& ai = data_.GetAi();
	// ランダムな待機時間 (1.0f ～ 3.0f)
	step_ = ai.stateMinWaitTime_ + static_cast<float>(GetRand(ai.stateEndRand_));
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 待機アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::IDLE), true);
}

void EnemyDragon::ChangeStateRoar(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateRoar, this);
	movePow_ = AsoUtility::VECTOR_ZERO;
	const auto& es = data_.GetEffectAndSound();

	// 咆哮エフェクト再生
	effHandle_ = EffectManager::GetInstance().PlayEffect(
		EffectManager::EFFECT_ID::ROAR,
		MV1GetFramePosition(transform_.modelId, es.frameNoMouth_),
		AsoUtility::VECTOR_ZERO,
		es.effectRoarScale_);

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ROAR);

	// 咆哮アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::ROAR), false);
}

void EnemyDragon::ChangeStateCharge(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateCharge, this);
	movePow_ = AsoUtility::VECTOR_ZERO;
	const auto& ai = data_.GetAi();

	// ランダムな待機時間 (1.0f ～ 3.0f)
	step_ = ai.stateMinWaitTime_ + static_cast<float>(GetRand(ai.stateEndRand_));

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ROAR);

	// 咆哮アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::ROAR), false);
}

void EnemyDragon::ChangeStatePatrol(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdatePatrol, this);
	movePow_ = AsoUtility::VECTOR_ZERO;

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_WALK, true);
	SoundManager::GetInstance().SetSpeed(SoundManager::SOUND_ID::ENEMY_WALK, data_.GetEffectAndSound().seSpeedPatrol_);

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
	animationController_->SetStep(data_.GetAttack().flyingAttackAnimStateTime_);
}

void EnemyDragon::ChangeStateFlyingAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFlyingAttack, this);
	attackCnt_ = 0.0f;

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_AIR_BREATH1);

	// 空中火球攻撃アニメーション再生
	animationController_->Play(static_cast<int>(ANIM_TYPE::FLYING_ATTACK), false);
	animationController_->SetStep(data_.GetAttack().flyingAttackAnimStateTime_);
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
	const auto& ai = data_.GetAi();
	// ランダムな待機時間 (1.0f ～ 3.0f)
	step_ = ai.stateMinWaitTime_ + static_cast<float>(GetRand(ai.stateEndRand_));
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
		MV1GetFramePosition(transform_.modelId, data_.GetEffectAndSound().frameNoMouth_));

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

	VECTOR mouthPos = MV1GetFramePosition(transform_.modelId, data_.GetEffectAndSound().frameNoMouth_);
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

	const auto& ai = data_.GetAi();
	const int rand = GetRand(ai.stateEndRand_);
	const float diff = VSize(VSub(*targetPos_, transform_.pos));
	if (diff <= ai.attackRangeDistances_[rand])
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
	UpdateApproachTarget(data_.GetStatus().speedMove_, STATE::IDLE);
}

void EnemyDragon::UpdateFallingAttack(void)
{
	const auto& atk = data_.GetAttack();
	// 空中高度を維持したまま落下攻撃モーションを進行
	isJump_ = true;
	transform_.pos.y = data_.GetTransform().maxHeight_;
	moveDir_ = preMoveDir_;

	const float currentStep = animationController_->GetPlayAnim().step;

	// 発射ステップ到達時に口元から火球を発射
	if (currentStep >= atk.flyingAttackFireStep_ && attackCnt_ == 0.0f)
	{
		attackCnt_ = 1.0f;
		FireFireballAtTarget();
	}

	// モーション終了で空中ホバリング状態へ復帰
	if (currentStep >= atk.flyingAttackEndStep_
		|| animationController_->GetIsEnd())
	{
		ChangeState(STATE::HOVER);
	}
}

void EnemyDragon::UpdateFlying(void)
{
	// 飛行高度を保ちつつターゲットへ接近
	isJump_ = true;
	transform_.pos.y = data_.GetTransform().maxHeight_;
	UpdateApproachTarget(data_.GetStatus().speedMove_, STATE::HOVER);
}

void EnemyDragon::UpdateFlyingAttack(void)
{
	const auto& atk = data_.GetAttack();
	// 飛行高度を維持し、発射タイミングに合わせて火球を射出
	isJump_ = true;
	transform_.pos.y = data_.GetTransform().maxHeight_;
	moveDir_ = preMoveDir_;

	const float currentStep = animationController_->GetPlayAnim().step;

	if (currentStep >= atk.flyingAttackFireStep_ && attackCnt_ == 0.0f)
	{
		attackCnt_ = 1.0f;
		FireFireballAtTarget();
	}

	// 発射後のモーション完了でホバリングへ遷移
	if (attackCnt_ > 0.0f
		&& (currentStep >= atk.flyingAttackEndStep_
			|| animationController_->GetIsEnd()))
	{
		ChangeState(STATE::HOVER);
	}
}

void EnemyDragon::UpdateBreathAttack(void)
{
	const auto& atk = data_.GetAttack();
	moveDir_ = preMoveDir_;
	const float currentStep = animationController_->GetPlayAnim().step;

	if (currentStep >= atk.breathSe2StartStep_ && currentStep <= atk.breathSe2EndStep_)
	{
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_BREATH1);
		SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_BREATH2);
	}

	WeaponBase* weaponBreath = FindWeapon(WeaponBase::WEAPON_TYPE::BREATH);

	// 終了ステップより前の時だけ攻撃ループを行う
	if (currentStep >= atk.breathAttackStartStep_ && currentStep < atk.breathWeaponEndStep_)
	{
		if (attackCnt_ <= atk.breathAttackDuration_)
		{
			animationController_->SetSpecificTime(atk.breathAnimLoopStart_, atk.breathAnimLoopEnd_, true);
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
	else if (currentStep >= atk.breathWeaponEndStep_)
	{
		// ステップ40以降になったらブレスの根元を縮め始める
		if (weaponBreath)
		{
			weaponBreath->SetIsEnd(true);
		}
	}

	// モーション終了で待機状態へ遷移
	if (currentStep >= atk.breathAttackEndStep_ || animationController_->GetIsEnd())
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
	const auto& atk = data_.GetAttack();
	// 噛みつきSE再生区間なら攻撃SEを鳴らす
	const float currentStep = animationController_->GetPlayAnim().step;
	if (currentStep >= atk.meleeAttackSeStartStep_
		&& currentStep <= atk.meleeAttackCollider_)
	{
		SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ATTACK);
	}

	// 攻撃発生ステップ以降は向きを固定
	if (currentStep >= atk.meleeMoveDirLockStep_)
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
	transform_.pos.y = data_.GetTransform().maxHeight_;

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
	if (transform_.pos.y <= data_.GetTransform().maxHeight_)
	{
		float jumpSpeed = data_.GetStatus().takeoffSpeed_ * scnMng_.GetDeltaTime();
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
