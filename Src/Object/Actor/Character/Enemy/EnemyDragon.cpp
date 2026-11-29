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
#include "../../../../Libs/ImGui/imgui.h"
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
	// ロボット自身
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
	// FBX内のアニメーション設定
	int type = -1;

	type = static_cast<int>(ANIM_TYPE::IDLE);
	animationController_->AddInFbx(type, ANIM_SPEED_IDLE, type);

	type = static_cast<int>(ANIM_TYPE::WALK);
	animationController_->AddInFbx(type, ANIM_SPEED_WALK, type);

	type = static_cast<int>(ANIM_TYPE::CHARGE);
	animationController_->AddInFbx(type, ANIM_SPEED_CHARGE, type);

	type = static_cast<int>(ANIM_TYPE::FLYING);
	animationController_->AddInFbx(type, ANIM_SPEED_FLYING, type);

	type = static_cast<int>(ANIM_TYPE::BREATH_ATTACK);
	animationController_->AddInFbx(type, ANIM_SPEED_BREATH_ATTACK, type);

	type = static_cast<int>(ANIM_TYPE::HOVER);
	animationController_->AddInFbx(type, ANIM_SPEED_HOVER, type);

	type = static_cast<int>(ANIM_TYPE::TAKEOFF);
	animationController_->AddInFbx(type, ANIM_SPEED_TAKEOFF, type);

	type = static_cast<int>(ANIM_TYPE::LANDING);
	animationController_->AddInFbx(type, ANIM_SPEED_LANDING, type);

	type = static_cast<int>(ANIM_TYPE::DIE);
	animationController_->AddInFbx(type, ANIM_SPEED_DIE, type);

	type = static_cast<int>(ANIM_TYPE::FLYING_ATTACK);
	animationController_->AddInFbx(type, ANIM_SPEED_FLYING_ATTACK, type);

	type = static_cast<int>(ANIM_TYPE::ROAR);
	animationController_->AddInFbx(type, ANIM_SPEED_ROAR, type);

	type = static_cast<int>(ANIM_TYPE::MELEE_ATTACK);
	animationController_->AddInFbx(type, ANIM_SPEED_MELEE_ATTACK, type);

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

	// 無敵タイマー更新
	if (isInvincible_) {
		invincibleTimer_ -= scnMng_.GetDeltaTime();
		if (invincibleTimer_ <= 0.0f) {
			isInvincible_ = false;
			invincibleTimer_ = 0.0f;
		}
	}

	bool isAction = false;
	if(state_ == STATE::CHARGE
		|| state_ == STATE::MELEE_ATTACK)
	{
		isAction = true;
	}

	int capsuleType = static_cast<int>(ColliderBase::SHAPE::CAPSULE);
	if (ownColliders_.count(capsuleType) > 0)
	{
		for (const auto& col : ownColliders_.at(capsuleType))
		{
			auto colliderCapsule = std::dynamic_pointer_cast<ColliderCapsule>(col);
			if (colliderCapsule)
			{
				colliderCapsule->SetIsAction(isAction);
			}
		}
	}

	// 状態別更新
	stateUpdate_();

	/*UpdateDebugImGui();*/

	// ボーン追従と攻撃判定の有効／無効制御
	if (ownColliders_.count(capsuleType) > 0)
	{
		const auto& cols = ownColliders_.at(capsuleType);
		int cnt = 0;
		for (const auto& col : cols) {
			if (col->GetTag() != ColliderBase::TAG::ENEMY)continue;

			auto colliderCapsule = std::dynamic_pointer_cast<ColliderCapsule>(col);
			if (colliderCapsule && cnt < std::size(ENEMY_CAPSULE_FRAMES))
			{
				int topFrame = ENEMY_CAPSULE_FRAMES[cnt].top;
				int downFrame = ENEMY_CAPSULE_FRAMES[cnt].down;

				VECTOR tFramePos = MV1GetFramePosition(transform_.modelId, topFrame);
				VECTOR dFramePos = MV1GetFramePosition(transform_.modelId, downFrame);

				if (colliderCapsule->GetPartTag() == static_cast<int>(PART_TAG::BODY)) {
					colliderCapsule->SetRadius(BODY_RADIUS);
					tFramePos.y += BODY_COL_OFFSET_Y;
					dFramePos.y += BODY_COL_OFFSET_Y;
				}
				else if (colliderCapsule->GetPartTag() == static_cast<int>(PART_TAG::NECK)
					|| colliderCapsule->GetPartTag() == static_cast<int>(PART_TAG::TAIL)) {
					colliderCapsule->SetRadius(NECK_TAIL_RADIUS);
					tFramePos.y += NECK_TAIL_COL_OFFSET_Y;
					dFramePos.y += NECK_TAIL_COL_OFFSET_Y;
				}

				colliderCapsule->SetLocalPosTop(tFramePos);
				colliderCapsule->SetLocalPosDown(dFramePos);

				// 攻撃中でない場合、頭や手などの攻撃判定を不用意に発動させない制御例
				if (colliderCapsule->GetPartTag() == static_cast<int>(PART_TAG::HEAD)) {
					// 噛みつき・突進中のみ頭部判定を有効化
					colliderCapsule->SetIsCollider(!isInvincible_);
				}
				cnt++;
			}
		}
	}

	SetFrameUserLocalPos(LOCK_POS, LOCK_FRAME_NO);

	// 2つの武器を毎フレーム更新
		// 武器
	for (const auto& weapon : weapons_) {
		weapon->Update();
	}
}

void EnemyDragon::CollisionCapsule(void)
{
	// 地面判定用カプセルコライダーがなければ終了
	int capsuleType = static_cast<int>(ColliderBase::SHAPE::CAPSULE);
	if (ownColliders_.count(capsuleType) == 0)return;

	// GROUND タグのカプセルに対してステージモデルとの押し戻しを実施
	for (const auto& col : ownColliders_.at(capsuleType))
	{
		if (!col->GetIsCollider())continue;

		if (col->GetTag() != ColliderBase::TAG::GROUND)continue;

		// カプセルコライダ情報  
		std::shared_ptr<ColliderCapsule> colliderCapsule =
			std::dynamic_pointer_cast<ColliderCapsule>(col);
		if (colliderCapsule == nullptr)return;

		// 接触中のモデルコライダーから順番に押し戻し量を算出
		for (const auto& hit : col->GetHitColliders())
		{
			// モデル以外は処理を飛ばす  
			if (hit.lock()->GetShape() != ColliderBase::SHAPE::MODEL)continue;

			std::shared_ptr<ColliderModel> colliderModel =
				std::dynamic_pointer_cast<ColliderModel>(hit.lock());
			if (colliderModel == nullptr)continue;

			transform_.pos =
				CollisionUtility::CalcPushCapsuleModel(
					*colliderCapsule, *colliderModel, transform_.pos,
					CNT_TRY_COLLISION, COLLISION_BACK_DIS,
					true, false);
		}
	}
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

	const VECTOR& targetPos = *targetPos_;
	float diff = VSize(VSub(targetPos, transform_.pos));
	// 地上状態時の行動分岐
	if (attribute_ == ATTRIBUTE::ABOVE_GROUND)
	{
		// 思考
		int rand = GetRand(STATE_RAND);
		if (rand < AI_PROB_TAKEOFF) {
			ChangeState(STATE::TAKEOFF);
			return;
		}

		if (diff < AI_DIST_NEAR) {
			rand = GetRand(STATE_RAND);
			if (rand < AI_PROB_MELEE_IN_NEAR)
			{
				ChangeState(STATE::MELEE_ATTACK);
				return;
			}
			else {
				ChangeState(STATE::CHARGE);
				return;
			}
		}
		else if (diff >= AI_DIST_NEAR && diff <= AI_DIST_FAR) {
			// 思考
			rand = GetRand(STATE_RAND);
			if (rand < AI_PROB_PATROL_IN_MID)
			{
				ChangeState(STATE::PATROL);
				return;
			}
			else if (rand >= AI_PROB_PATROL_IN_MID
				&& rand < AI_PROB_CHARGE_IN_MID) {
				ChangeState(STATE::CHARGE);
				return;
			}
			else {
				ChangeState(STATE::BREATH_ATTACK);
				return;
			}
		}
		else {
			ChangeState(STATE::PATROL);
			return;
		}
	}
	if (attribute_ == ATTRIBUTE::AIR)
	{
		// 思考
		int rand = GetRand(STATE_RAND);
		if (rand < AI_PROB_LANDING) {
			ChangeState(STATE::LANDING);
		}
		else {
			if (diff < AI_DIST_MID) {
				ChangeState(STATE::FALLING_ATTACK);
				return;
			}
			else if (diff >= AI_DIST_MID && diff <= AI_DIST_FAR) {
				ChangeState(STATE::FLYING_ATTACK);
				return;
			}
			else {
				ChangeState(STATE::FLYING);
				return;
			}
		}
	}
}

void EnemyDragon::ChangeStateIdle(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateIdle, this);
	// ランダムな待機時間 (1.0f ? 3.0f)
	step_ = 1.0f + static_cast<float>(GetRand(STATE_END_RAND));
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

	// 待機アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::ROAR), false);
}

void EnemyDragon::ChangeStateCharge(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateCharge, this);

	// 移動量ゼロ
	movePow_ = AsoUtility::VECTOR_ZERO;

	// ランダムな待機時間 (2.0f ? 4.0f)
	step_ = 1.0f + static_cast<float>(GetRand(STATE_END_RAND));

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_ROAR);

	// 歩きアニメーション再生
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
	// 歩きアニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::WALK), true);
}

void EnemyDragon::ChangeStateFlying(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFlying, this);

	// 移動量ゼロ
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 歩きアニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::FLYING), true);
}

void EnemyDragon::ChangeStateFallingAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFallingAttack, this);

	attackCnt_ = 0.0f;

	// アニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::FLYING_ATTACK), false);

	animationController_->SetStep(FLYING_ATTACK_ANIM_STATE_TIME);
}

void EnemyDragon::ChangeStateFlyingAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateFlyingAttack, this);
	attackCnt_ = 0.0f;

	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_AIR_BREATH1);

	// 歩きアニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::FLYING_ATTACK), false);

	animationController_->SetStep(FLYING_ATTACK_ANIM_STATE_TIME);
}

void EnemyDragon::ChangeStateBreathAttack(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateBreathAttack, this);
	attackCnt_ = 0.0f;

	const VECTOR& targetPos = *targetPos_;
	VECTOR dir = VNorm(VSub(targetPos, transform_.pos));

	for (const auto& weapon : weapons_)
	{
		if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::BREATH)continue;

		WeaponBreath* weaponBreath = dynamic_cast<WeaponBreath*>(weapon.get());
		if (weaponBreath)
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

	// 歩きアニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::MELEE_ATTACK), false);
}

void EnemyDragon::ChangeStateHover(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateHover, this);

	// ランダムな待機時間 (1.0f ? 3.0f)
	step_ = 1.0f + static_cast<float>(GetRand(STATE_END_RAND));

	// 移動量ゼロ
	movePow_ = AsoUtility::VECTOR_ZERO;

	// 歩きアニメーション再生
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

	// 歩きアニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::LANDING), false);
}

void EnemyDragon::ChangeStateDead(void)
{
	stateUpdate_ = std::bind(&EnemyDragon::UpdateDead, this);

	// 歩きアニメーション再生
	animationController_->Play(
		static_cast<int>(ANIM_TYPE::DIE), false);
}

void EnemyDragon::UpdateThink(void)
{
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}
}

void EnemyDragon::UpdateIdle(void)
{
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}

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
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}

	EffectManager::GetInstance().SetPos(
		effHandle_,
		MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH));

	if (animationController_->GetIsEnd()) {
		// 待機終了
		attribute_ = ATTRIBUTE::ABOVE_GROUND;
		ChangeState(STATE::THINK);
		return;
	}
}

void EnemyDragon::UpdateCharge(void)
{
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}

	EffectManager::GetInstance().Stop(effHandle_);
	effHandle_ = -1;
	ChangeState(STATE::IDLE);
	SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_WALK);
	return;

	if (animationController_->GetPlayAnim().step >= CHARGE_SE_START_STEP
		&& animationController_->GetPlayAnim().step <= CHARGE_SE_END_STEP)
	{
		SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_WALK, true);
		SoundManager::GetInstance().SetSpeed(SoundManager::SOUND_ID::ENEMY_WALK, SE_SPEED_PATROL);
	}

	if (animationController_->GetPlayAnim().step >= CHARGE_TRANS_STEP
		&& animationController_->GetPlayType() == static_cast<int>(ANIM_TYPE::ROAR))
	{
		animationController_->Play(
			static_cast<int>(ANIM_TYPE::CHARGE), true);
		float yaw = atan2f(moveDir_.x, moveDir_.z);
		float pitch = -asinf(moveDir_.y);
		VECTOR euler = { pitch, yaw, 0.0f };
		euler = VAdd(euler, VGet(0.0f, AsoUtility::Deg2RadF(0.0f), 0.0f));
		effHandle_ = EffectManager::GetInstance().PlayEffect(
			EffectManager::EFFECT_ID::CHARGE,
			MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH),
			euler, EFFECT_CHARGE_SCALE, true);
	}
	else if (animationController_->GetPlayType() == static_cast<int>(ANIM_TYPE::CHARGE)) {
		moveDir_ = preMoveDir_;
		step_ -= scnMng_.GetDeltaTime();
		moveSpeed_ = SPEED_DASH;
		movePow_ = VScale(moveDir_, moveSpeed_);

		EffectManager::GetInstance().SetPos(
			effHandle_,
			MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH));
	}
}

void EnemyDragon::UpdatePatrol(void)
{
	// HPが尽きていれば死亡状態へ遷移
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}

	// ターゲット方向へ向かって歩行移動
	step_ -= scnMng_.GetDeltaTime();
	moveSpeed_ = SPEED_MOVE;
	movePow_ = VScale(moveDir_, moveSpeed_);

	// 思考
	int rand = GetRand(STATE_END_RAND);
	const VECTOR& targetPos = *targetPos_;
	float diff = VSize(VSub(targetPos, transform_.pos));
	if (diff <= ATTACK_RANGE_DISTANCES[rand])
	{
		ChangeState(STATE::IDLE);
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_WALK);
		return;
	}
}

void EnemyDragon::UpdateFallingAttack(void)
{
	// HPが尽きていれば死亡状態へ遷移
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
		return;
	}

	// 空中高度を維持したまま落下攻撃モーションを進行
	isJump_ = true;
	transform_.pos.y = MAX_HEIGHT;
	moveDir_ = preMoveDir_;

	const float currentStep = animationController_->GetPlayAnim().step;

	// 発射ステップ到達時に口元から火球を発射
	if (currentStep >= FLYING_ATTACK_FIRE_STEP && attackCnt_ == 0.0f)
	{
		attackCnt_ = 1.0f;

		VECTOR mouthPos = MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH);
		const VECTOR& targetPos = *targetPos_;
		VECTOR dir = VNorm(VSub(targetPos, mouthPos));

		for (const auto& weapon : weapons_)
		{
			if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::FIREBALL)continue;

			auto* weaponFireball = dynamic_cast<WeaponFireball*>(weapon.get());
			if (weaponFireball)
			{
				weaponFireball->Shot(dir);
			}
		}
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
	// HPが尽きていれば死亡状態へ遷移
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}

	// 飛行高度を保ちつつターゲットへ接近
	isJump_ = true;
	transform_.pos.y = MAX_HEIGHT;
	step_ -= scnMng_.GetDeltaTime();
	moveSpeed_ = SPEED_MOVE;
	movePow_ = VScale(moveDir_, moveSpeed_);

	// 思考
	int rand = GetRand(STATE_END_RAND);
	const VECTOR& targetPos = *targetPos_;
	float diff = VSize(VSub(targetPos, transform_.pos));
	if (diff <= ATTACK_RANGE_DISTANCES[rand])
	{
		ChangeState(STATE::HOVER);
		return;
	}
}

void EnemyDragon::UpdateFlyingAttack(void)
{
	// HPが尽きていれば死亡状態へ遷移
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
		return;
	}

	// 飛行高度を維持し、発射タイミングに合わせて火球を射出
	isJump_ = true;
	transform_.pos.y = MAX_HEIGHT;
	moveDir_ = preMoveDir_;

	const float currentStep = animationController_->GetPlayAnim().step;

	if (currentStep >= FLYING_ATTACK_FIRE_STEP && attackCnt_ == 0.0f)
	{
		attackCnt_ = 1.0f; // 発射済み

		VECTOR mouthPos = MV1GetFramePosition(transform_.modelId, FRAME_NO_MOUTH);
		const VECTOR& targetPos = *targetPos_;
		VECTOR dir = VNorm(VSub(targetPos, mouthPos));

		for (const auto& weapon : weapons_)
		{
			if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::FIREBALL)continue;

			auto* weaponFireball = dynamic_cast<WeaponFireball*>(weapon.get());
			if (weaponFireball)
			{
				weaponFireball->Shot(dir);
			}
		}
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
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
		return;
	}

	moveDir_ = preMoveDir_;
	const float currentStep = animationController_->GetPlayAnim().step;

	if (currentStep >= BREATH_SE2_START_STEP && currentStep <= BREATH_SE2_END_STEP)
	{
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_BREATH1);
		SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::ENEMY_BREATH2);
	}

	// ★修正：終了ステップ（40.0f）より前の時だけ攻撃ループを行うように条件を明確化
	if (currentStep >= BREATH_ATTACK_START_STEP && currentStep < BREATH_WEAPON_END_STEP)
	{
		if (attackCnt_ <= BREATH_ATTACK_DURATION) {
			animationController_->SetSpecificTime(BREATH_ANIM_LOOP_START, BREATH_ANIM_LOOP_END, true);
			attackCnt_ += SceneManager::GetInstance().GetDeltaTime();

			for (const auto& weapon : weapons_)
			{
				if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::BREATH)continue;

				auto* weaponBreath = dynamic_cast<WeaponBreath*>(weapon.get());
				if (weaponBreath)
				{
					weaponBreath->SetIsAttack(true);
				}
			}
		}
		else {
			animationController_->SetSpecificTime(0.0f, 0.0f, false);
		}
	}
	else if (currentStep >= BREATH_WEAPON_END_STEP)
	{
		// ステップ40以降になったらブレスの根元を縮め始める
		for (const auto& weapon : weapons_)
		{
			if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::BREATH)continue;

			auto* weaponBreath = dynamic_cast<WeaponBreath*>(weapon.get());
			if (weaponBreath)
			{
				weaponBreath->SetIsEnd(true);
			}
		}
	}

	// モーション終了で待機状態へ遷移（万が一判定が残っていても確実に消去する）
	if (currentStep >= BREATH_ATTACK_END_STEP || animationController_->GetIsEnd())
	{
		for (const auto& weapon : weapons_)
		{
			if (weapon->GetWeaponType() != WeaponBase::WEAPON_TYPE::BREATH)continue;
			weapon->ClearCollider();
		}
		SoundManager::GetInstance().StopSound(SoundManager::SOUND_ID::ENEMY_BREATH2);
		ChangeState(STATE::IDLE);
	}
}

void EnemyDragon::UpdateMeleeAttack(void)
{
	// HPが尽きていれば死亡状態へ遷移
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}

	// 噛みつきSE再生区間なら攻撃SEを鳴らす
	if (animationController_->GetPlayAnim().step >= MELEE_ATTACK_SE_START_STEP
		&& animationController_->GetPlayAnim().step <= MELEE_ATTACK_COLLIDER) {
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
	// HPが尽きていれば死亡状態へ遷移
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}

	// 空中高度を維持してホバリングタイマーを減算
	transform_.pos.y = MAX_HEIGHT;

	step_ -= scnMng_.GetDeltaTime();
	if (step_ < 0.0f)
	{
		// 待機終了
		ChangeState(STATE::THINK);
		return;
	}
}

void EnemyDragon::UpdateTakeOff(void)
{
	// HPが尽きていれば死亡状態へ遷移
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}

	// 規定高度に達するまで上昇を続け、到達後に空中状態へ移行
	isJump_ = true;
	if (transform_.pos.y <= MAX_HEIGHT)
	{
		float jumpSpeed = TAKEOFF_SPEED * scnMng_.GetDeltaTime();
		jumpPow_ = VAdd(jumpPow_, VScale(AsoUtility::DIR_U, jumpSpeed));
	}
	else {
		attribute_ = ATTRIBUTE::AIR;
		ChangeState(STATE::HOVER);
	}
}

void EnemyDragon::UpdateLanding(void)
{
	// HPが尽きていれば死亡状態へ遷移
	if (GetIsDead()) {
		ChangeState(STATE::DEAD);
	}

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
		if (deathAnimationTime_ > DIE_END_THRESHOLD) {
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