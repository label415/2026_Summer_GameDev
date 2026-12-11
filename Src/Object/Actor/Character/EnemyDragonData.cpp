#include "pch.h"
#include "../../../Manager/Common/ResourceManager.h"
#include "../../../Utility/JsonUtility.h"
#include "EnemyDragon.h"
#include "EnemyDragonData.h"

EnemyDragonData::EnemyDragonData(void)
{
	RegisterDefaults();
}

void EnemyDragonData::RegisterDefaults(void)
{
	// リソースキー
	modelKey_ = L"MODEL_ENEMY_DRAGON";

	// トランスフォーム
	transform_.defaultPos_ = { 0.0f, 60.0f, 800.0f };
	transform_.scale_ = 0.4f;
	transform_.defaultLocalRot_ = { 0.0f, 180.0f * AsoUtility::DEG2RAD, 0.0f };
	transform_.maxHeight_ = 500.0f;

	// ステータス
	status_.maxHp_ = 100.0f;
	status_.damageHitPlayerWeapon_ = 8.0f;
	status_.invincibleTime_ = 1.0f;
	status_.takeoffSpeed_ = 690.0f;
	status_.speedMove_ = 10.0f;
	status_.speedDash_ = 20.0f;

	// アニメーション
	anim_.speedIdle_ = 30.0f;
	anim_.speedWalk_ = 30.0f;
	anim_.speedCharge_ = 50.0f;
	anim_.speedFlying_ = 30.0f;
	anim_.speedBreathAttack_ = 17.0f;
	anim_.speedHover_ = 30.0f;
	anim_.speedTakeoff_ = 30.0f;
	anim_.speedLanding_ = 30.0f;
	anim_.speedDie_ = 30.0f;
	anim_.speedFlyingAttack_ = 15.0f;
	anim_.speedRoar_ = 30.0f;
	anim_.speedMeleeAttack_ = 20.0f;
	anim_.lockFrameNo_ = 1;
	anim_.lockPos_ = { 0.0f, 2.0f, 0.0f };
	UpdateAnimDefs();

	// AI
	ai_.distNear_ = 800.0f;
	ai_.distMid_ = 1000.0f;
	ai_.distFar_ = 2000.0f;
	ai_.probTakeoff_ = 30;
	ai_.probMeleeInNear_ = 40;
	ai_.probPatrolInMid_ = 20;
	ai_.probChargeInMid_ = 60;
	ai_.probLanding_ = 20;
	ai_.stateRand_ = 100;
	ai_.stateMinWaitTime_ = 1.0f;
	ai_.stateEndRand_ = 2;
	ai_.attackRangeDistances_ = { 500.0f, 1000.0f, 1500.0f };

	// 攻撃
	attack_.flyingAttackAnimStateTime_ = 90.0f;
	attack_.flyingAttackFireStep_ = 120.0f;
	attack_.flyingAttackEndStep_ = 180.0f;
	attack_.breathSe2StartStep_ = 24.0f;
	attack_.breathSe2EndStep_ = 26.0f;
	attack_.breathAttackStartStep_ = 27.0f;
	attack_.breathAnimLoopStart_ = 27.0f;
	attack_.breathAnimLoopEnd_ = 30.0f;
	attack_.breathAttackDuration_ = 2.0f;
	attack_.breathWeaponEndStep_ = 40.0f;
	attack_.breathAttackEndStep_ = 60.0f;
	attack_.meleeAttackSeStartStep_ = 20.0f;
	attack_.meleeMoveDirLockStep_ = 20.0f;
	attack_.meleeAttackCollider_ = 22.0f;

	// コライダー
	collider_.lineParam_.localPosStart = { 0.0f, 80.0f, 0.0f };
	collider_.lineParam_.localPosEnd = { 0.0f, -10.0f, 0.0f };
	collider_.capsuleParam_.localPosTop = { 0.0f, 110.0f, 300.0f };
	collider_.capsuleParam_.localPosDown = { 0.0f, 110.0f, -300.0f };
	collider_.capsuleParam_.radius = 200.0f;
	collider_.hitRadius_ = 50.0f;
	collider_.bodyRadius_ = 100.0f;
	collider_.neckTailRadius_ = 80.0f;
	collider_.bodyColOffsetY_ = -90.0f;
	collider_.neckTailColOffsetY_ = -50.0f;
	collider_.capsuleFrames_ = {
		{ static_cast<int>(EnemyDragon::PART_TAG::BODY), 1, 8 },
		{ static_cast<int>(EnemyDragon::PART_TAG::NECK), 10, 14 },
		{ static_cast<int>(EnemyDragon::PART_TAG::HEAD), 15, 30 },
		{ static_cast<int>(EnemyDragon::PART_TAG::TAIL), 117, 125 },
		{ static_cast<int>(EnemyDragon::PART_TAG::TAIL), 125, 132 },
		{ static_cast<int>(EnemyDragon::PART_TAG::HAND), 75, 76 },
		{ static_cast<int>(EnemyDragon::PART_TAG::HAND), 37, 38 },
		{ static_cast<int>(EnemyDragon::PART_TAG::LEG), 2, 4 },
		{ static_cast<int>(EnemyDragon::PART_TAG::LEG), 111, 113 },
	};

	// エフェクト・サウンド
	effectAndSound_.seSpeedPatrol_ = 1.2f;
	effectAndSound_.frameNoMouth_ = 28;
	effectAndSound_.effectRoarScale_ = { 250.0f, 250.0f, 250.0f };
	effectAndSound_.effectChargeScale_ = { 150.0f, 150.0f, 150.0f };
	effectAndSound_.effectBloodScale_ = { 7.5f, 7.5f, 7.5f };
}

void EnemyDragonData::UpdateAnimDefs(void)
{
	animDefs_ = {
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::IDLE),          anim_.speedIdle_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::WALK),          anim_.speedWalk_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::CHARGE),        anim_.speedCharge_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::FLYING),        anim_.speedFlying_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::BREATH_ATTACK), anim_.speedBreathAttack_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::HOVER),         anim_.speedHover_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::TAKEOFF),       anim_.speedTakeoff_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::LANDING),       anim_.speedLanding_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::DIE),           anim_.speedDie_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::FLYING_ATTACK), anim_.speedFlyingAttack_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::ROAR),          anim_.speedRoar_ },
		{ static_cast<int>(EnemyDragon::ANIM_TYPE::MELEE_ATTACK),  anim_.speedMeleeAttack_ },
	};
}

void EnemyDragonData::Load(void)
{
	const Json& root = ResourceManager::GetInstance().GetJson(L"ENEMY_DRAGON_DATA");
	if (!root.is_object())
	{
		return;
	}

	if (root.contains("transform"))
	{
		const auto& t = root["transform"];
		transform_.defaultPos_ = JsonUtility::GetVector(t, "defaultPos", transform_.defaultPos_);
		transform_.scale_ = JsonUtility::GetFloat(t, "scale", transform_.scale_);
		if (t.contains("defaultLocalRotDeg") && t["defaultLocalRotDeg"].is_object())
		{
			VECTOR deg = JsonUtility::GetVector(t, "defaultLocalRotDeg", { 0.0f, 180.0f, 0.0f });
			transform_.defaultLocalRot_ = {
				AsoUtility::Deg2RadF(deg.x),
				AsoUtility::Deg2RadF(deg.y),
				AsoUtility::Deg2RadF(deg.z)
			};
		}
		transform_.maxHeight_ = JsonUtility::GetFloat(t, "maxHeight", transform_.maxHeight_);
	}

	if (root.contains("status"))
	{
		const auto& s = root["status"];
		status_.maxHp_ = JsonUtility::GetFloat(s, "maxHp", status_.maxHp_);
		status_.damageHitPlayerWeapon_ = JsonUtility::GetFloat(s, "damageHitPlayerWeapon", status_.damageHitPlayerWeapon_);
		status_.invincibleTime_ = JsonUtility::GetFloat(s, "invincibleTime", status_.invincibleTime_);
		status_.takeoffSpeed_ = JsonUtility::GetFloat(s, "takeoffSpeed", status_.takeoffSpeed_);
		status_.speedMove_ = JsonUtility::GetFloat(s, "speedMove", status_.speedMove_);
		status_.speedDash_ = JsonUtility::GetFloat(s, "speedDash", status_.speedDash_);
	}

	if (root.contains("animation"))
	{
		const auto& a = root["animation"];
		anim_.speedIdle_ = JsonUtility::GetFloat(a, "speedIdle", anim_.speedIdle_);
		anim_.speedWalk_ = JsonUtility::GetFloat(a, "speedWalk", anim_.speedWalk_);
		anim_.speedCharge_ = JsonUtility::GetFloat(a, "speedCharge", anim_.speedCharge_);
		anim_.speedFlying_ = JsonUtility::GetFloat(a, "speedFlying", anim_.speedFlying_);
		anim_.speedBreathAttack_ = JsonUtility::GetFloat(a, "speedBreathAttack", anim_.speedBreathAttack_);
		anim_.speedHover_ = JsonUtility::GetFloat(a, "speedHover", anim_.speedHover_);
		anim_.speedTakeoff_ = JsonUtility::GetFloat(a, "speedTakeoff", anim_.speedTakeoff_);
		anim_.speedLanding_ = JsonUtility::GetFloat(a, "speedLanding", anim_.speedLanding_);
		anim_.speedDie_ = JsonUtility::GetFloat(a, "speedDie", anim_.speedDie_);
		anim_.speedFlyingAttack_ = JsonUtility::GetFloat(a, "speedFlyingAttack", anim_.speedFlyingAttack_);
		anim_.speedRoar_ = JsonUtility::GetFloat(a, "speedRoar", anim_.speedRoar_);
		anim_.speedMeleeAttack_ = JsonUtility::GetFloat(a, "speedMeleeAttack", anim_.speedMeleeAttack_);
		anim_.lockFrameNo_ = JsonUtility::GetInt(a, "lockFrameNo", anim_.lockFrameNo_);
		anim_.lockPos_ = JsonUtility::GetVector(a, "lockPos", anim_.lockPos_);
		UpdateAnimDefs();
	}

	if (root.contains("ai"))
	{
		const auto& ai = root["ai"];
		ai_.distNear_ = JsonUtility::GetFloat(ai, "distNear", ai_.distNear_);
		ai_.distMid_ = JsonUtility::GetFloat(ai, "distMid", ai_.distMid_);
		ai_.distFar_ = JsonUtility::GetFloat(ai, "distFar", ai_.distFar_);
		ai_.probTakeoff_ = JsonUtility::GetInt(ai, "probTakeoff", ai_.probTakeoff_);
		ai_.probMeleeInNear_ = JsonUtility::GetInt(ai, "probMeleeInNear", ai_.probMeleeInNear_);
		ai_.probPatrolInMid_ = JsonUtility::GetInt(ai, "probPatrolInMid", ai_.probPatrolInMid_);
		ai_.probChargeInMid_ = JsonUtility::GetInt(ai, "probChargeInMid", ai_.probChargeInMid_);
		ai_.probLanding_ = JsonUtility::GetInt(ai, "probLanding", ai_.probLanding_);
		ai_.stateRand_ = JsonUtility::GetInt(ai, "stateRand", ai_.stateRand_);
		ai_.stateMinWaitTime_ = JsonUtility::GetFloat(ai, "stateMinWaitTime", ai_.stateMinWaitTime_);
		ai_.stateEndRand_ = JsonUtility::GetInt(ai, "stateEndRand", ai_.stateEndRand_);
		if (ai.contains("attackRangeDistances") && ai["attackRangeDistances"].is_array() && !ai["attackRangeDistances"].empty())
		{
			ai_.attackRangeDistances_.clear();
			for (const auto& item : ai["attackRangeDistances"])
			{
				ai_.attackRangeDistances_.push_back(JsonUtility::ToFloat(item));
			}
		}
	}

	if (root.contains("attack"))
	{
		const auto& atk = root["attack"];
		attack_.flyingAttackAnimStateTime_ = JsonUtility::GetFloat(atk, "flyingAttackAnimStateTime", attack_.flyingAttackAnimStateTime_);
		attack_.flyingAttackFireStep_ = JsonUtility::GetFloat(atk, "flyingAttackFireStep", attack_.flyingAttackFireStep_);
		attack_.flyingAttackEndStep_ = JsonUtility::GetFloat(atk, "flyingAttackEndStep", attack_.flyingAttackEndStep_);
		attack_.breathSe2StartStep_ = JsonUtility::GetFloat(atk, "breathSe2StartStep", attack_.breathSe2StartStep_);
		attack_.breathSe2EndStep_ = JsonUtility::GetFloat(atk, "breathSe2EndStep", attack_.breathSe2EndStep_);
		attack_.breathAttackStartStep_ = JsonUtility::GetFloat(atk, "breathAttackStartStep", attack_.breathAttackStartStep_);
		attack_.breathAnimLoopStart_ = JsonUtility::GetFloat(atk, "breathAnimLoopStart", attack_.breathAnimLoopStart_);
		attack_.breathAnimLoopEnd_ = JsonUtility::GetFloat(atk, "breathAnimLoopEnd", attack_.breathAnimLoopEnd_);
		attack_.breathAttackDuration_ = JsonUtility::GetFloat(atk, "breathAttackDuration", attack_.breathAttackDuration_);
		attack_.breathWeaponEndStep_ = JsonUtility::GetFloat(atk, "breathWeaponEndStep", attack_.breathWeaponEndStep_);
		attack_.breathAttackEndStep_ = JsonUtility::GetFloat(atk, "breathAttackEndStep", attack_.breathAttackEndStep_);
		attack_.meleeAttackSeStartStep_ = JsonUtility::GetFloat(atk, "meleeAttackSeStartStep", attack_.meleeAttackSeStartStep_);
		attack_.meleeMoveDirLockStep_ = JsonUtility::GetFloat(atk, "meleeMoveDirLockStep", attack_.meleeMoveDirLockStep_);
		attack_.meleeAttackCollider_ = JsonUtility::GetFloat(atk, "meleeAttackColliderStep", attack_.meleeAttackCollider_);
	}

	if (root.contains("collider"))
	{
		const auto& col = root["collider"];
		collider_.lineParam_.localPosStart = JsonUtility::GetVector(col, "lineStartLocalPos", collider_.lineParam_.localPosStart);
		collider_.lineParam_.localPosEnd = JsonUtility::GetVector(col, "lineEndLocalPos", collider_.lineParam_.localPosEnd);
		collider_.capsuleParam_.localPosTop = JsonUtility::GetVector(col, "capsuleTopLocalPos", collider_.capsuleParam_.localPosTop);
		collider_.capsuleParam_.localPosDown = JsonUtility::GetVector(col, "capsuleDownLocalPos", collider_.capsuleParam_.localPosDown);
		collider_.capsuleParam_.radius = JsonUtility::GetFloat(col, "capsuleRadius", collider_.capsuleParam_.radius);
		collider_.hitRadius_ = JsonUtility::GetFloat(col, "hitRadius", collider_.hitRadius_);
		collider_.bodyRadius_ = JsonUtility::GetFloat(col, "bodyRadius", collider_.bodyRadius_);
		collider_.neckTailRadius_ = JsonUtility::GetFloat(col, "neckTailRadius", collider_.neckTailRadius_);
		collider_.bodyColOffsetY_ = JsonUtility::GetFloat(col, "bodyColOffsetY", collider_.bodyColOffsetY_);
		collider_.neckTailColOffsetY_ = JsonUtility::GetFloat(col, "neckTailColOffsetY", collider_.neckTailColOffsetY_);
	}

	if (root.contains("effectAndSound"))
	{
		const auto& es = root["effectAndSound"];
		effectAndSound_.seSpeedPatrol_ = JsonUtility::GetFloat(es, "seSpeedPatrol", effectAndSound_.seSpeedPatrol_);
		effectAndSound_.frameNoMouth_ = JsonUtility::GetInt(es, "frameNoMouth", effectAndSound_.frameNoMouth_);
		effectAndSound_.effectRoarScale_ = JsonUtility::GetVector(es, "effectRoarScale", effectAndSound_.effectRoarScale_);
		effectAndSound_.effectChargeScale_ = JsonUtility::GetVector(es, "effectChargeScale", effectAndSound_.effectChargeScale_);
		effectAndSound_.effectBloodScale_ = JsonUtility::GetVector(es, "effectBloodScale", effectAndSound_.effectBloodScale_);
	}
}
