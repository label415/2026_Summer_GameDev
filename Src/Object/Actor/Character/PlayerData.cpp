#include "pch.h"
#include "../../../Manager/Common/EffectManager.h"
#include "../../../Manager/Common/ResourceManager.h"
#include "../../../Utility/AsoUtility.h"
#include "../../../Utility/JsonUtility.h"
#include "Player.h"
#include "PlayerData.h"

PlayerData::PlayerData(void)
	: attackSeTriggerStep_(0.0f)
	, recoveryTriggerStep_(0.0f)
	, weaponAttachFrameNo_(0)
{
	RegisterDefaults();
}

void PlayerData::RegisterDefaults(void)
{
	// リソースキー
	modelKey_ = L"MODEL_PLAYER";

	// トランスフォーム
	transformData_.pos = { 0.0f, 0.0f, -1000.0f };
	transformData_.scale = 1.0f;
	transformData_.angleAxisY = 180.0f;
	transformData_.avoidanceAngleAxisY = 100.0f;

	// ステータス・戦闘
	paramData_.maxHp = 100.0f;
	paramData_.maxSt = 100.0f;
	paramData_.minSt = -15.0f;
	paramData_.recoverySt = 20.0f;
	paramData_.staminaCoolTime = 2.0f;
	paramData_.invincibleTime = 2.0f;
	paramData_.healHpAmount = 40.0f;
	paramData_.initialRecoveryBottleCount = 6;
	paramData_.consumeRecoveryBottleCount = 1;
	paramData_.rotTargetSlerpRate = 0.1f;
	paramData_.attackStepLerpRate = 0.2f;
	paramData_.damageEnemyBody = 20.0f;
	paramData_.damageEnemyWeapon = 35.0f;

	// スタミナ消費量
	consumptionSt[static_cast<int>(Player::STATE::FAST_RUN)] = 20.0f;
	consumptionSt[static_cast<int>(Player::STATE::EVASION)] = 40.0f;
	consumptionSt[static_cast<int>(Player::STATE::ATTACK)] = 23.0f;

	// 移動速度
	moveSpeed_[static_cast<int>(Player::STATE::RUN)] = 8.0f;
	moveSpeed_[static_cast<int>(Player::STATE::FAST_RUN)] = 12.0f;
	moveSpeed_[static_cast<int>(Player::STATE::EVASION)] = 16.0f;

	// コンボ移動速度
	comboMoveSpeed_[static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_1)] = 8.0f;
	comboMoveSpeed_[static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_2)] = 5.0f;
	comboMoveSpeed_[static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_3)] = 12.0f;

	// コンボデータ（フォールバック用）
	atkComboData_[static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_1)] = {
		20.0f, 50.0f, 15.0f, 38.0f, 55.0f, static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_2)
	};
	atkComboData_[static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_2)] = {
		15.0f, 40.0f, 18.0f, 32.0f, 50.0f, static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_3)
	};
	atkComboData_[static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_3)] = {
		0.0f, 0.0f, 26.0f, 34.0f, 95.0f, static_cast<int>(Player::STATE_ATTACK_COMBO::MAX)
	};

	// アニメーション登録一覧（フォールバック用）
	animData_ = {
		{ static_cast<int>(Player::ANIM_TYPE::ATTACK_1), 40.0f, 0 },
		{ static_cast<int>(Player::ANIM_TYPE::ATTACK_2), 40.0f, 1 },
		{ static_cast<int>(Player::ANIM_TYPE::ATTACK_3), 40.0f, 2 },
		{ static_cast<int>(Player::ANIM_TYPE::DOWN),     50.0f, 3 },
		{ static_cast<int>(Player::ANIM_TYPE::RECOVERY), 40.0f, 4 },
		{ static_cast<int>(Player::ANIM_TYPE::IDLE),     30.0f, 5 },
		{ static_cast<int>(Player::ANIM_TYPE::RUN),      25.0f, 6 },
		{ static_cast<int>(Player::ANIM_TYPE::FAST_RUN), 30.0f, 6 },
		{ static_cast<int>(Player::ANIM_TYPE::EVASION),  80.0f, 7 },
		{ static_cast<int>(Player::ANIM_TYPE::UP),      100.0f, 8 },
	};

	// 座標固定データ
	lockData_[1] = { 0, { 0.0f, 78.0f, 0.0f }, 0.7f };
	lockData_[2] = { 0, { 0.0f, 20.0f, 0.0f }, 0.7f };
	lockData_[4] = { 0, { 0.0f, 30.0f, 0.0f }, 0.7f };

	// コライダー初期値
	lineParam_.localPosStart = { 0.0f, 80.0f, 0.0f };
	lineParam_.localPosEnd = { 0.0f, -10.0f, 0.0f };
	capsuleParam_.localPosTop = { 0.0f, 110.0f, 0.0f };
	capsuleParam_.localPosDown = { 0.0f, 30.0f, 0.0f };
	capsuleParam_.radius = 20.0f;

	// エフェクトデータ
	effectData_[static_cast<int>(EffectManager::EFFECT_ID::BLOOD)] = {
		2,
		{ 0.0f, 0.0f, 0.0f },
		5.0f
	};
	effectData_[static_cast<int>(EffectManager::EFFECT_ID::HP_ABSOLUTE)] = {
		0,
		{ 0.0f, 100.0f, 0.0f },
		10.0f
	};

	// サウンド・武器フレーム
	attackSeTriggerStep_ = 10.0f;
	recoveryTriggerStep_ = 10.0f;
	weaponAttachFrameNo_ = 48;
}

void PlayerData::Load(void)
{
	const Json& root = ResourceManager::GetInstance().GetJson(L"PLAYER_DATA");
	if (!root.is_object())
	{
		return;
	}

	if (root.contains("transform"))
	{
		const auto& t = root["transform"];
		if (t.contains("pos"))
		{
			transformData_.pos = JsonUtility::GetVector(t, "pos", transformData_.pos);
		}
		else
		{
			transformData_.pos = JsonUtility::GetVector(t, "initialPos", transformData_.pos);
		}
		transformData_.scale = JsonUtility::GetFloat(t, "scale", transformData_.scale);
		transformData_.angleAxisY = JsonUtility::GetFloat(t, "angleAxisY", transformData_.angleAxisY);
		transformData_.avoidanceAngleAxisY = JsonUtility::GetFloat(t, "avoidanceAngleAxisY", transformData_.avoidanceAngleAxisY);
	}

	if (root.contains("status"))
	{
		const auto& s = root["status"];
		paramData_.maxHp = JsonUtility::GetFloat(s, "maxHp", paramData_.maxHp);
		paramData_.maxSt = JsonUtility::GetFloat(s, "maxSt", paramData_.maxSt);
		paramData_.minSt = JsonUtility::GetFloat(s, "minSt", paramData_.minSt);
		paramData_.recoverySt = JsonUtility::GetFloat(s, "recoveryStSpeed", paramData_.recoverySt);
		consumptionSt[static_cast<int>(Player::STATE::FAST_RUN)] =
			JsonUtility::GetFloat(s, "consumptionStFastRun", GetConsumptionSt(static_cast<int>(Player::STATE::FAST_RUN)));
		consumptionSt[static_cast<int>(Player::STATE::EVASION)] =
			JsonUtility::GetFloat(s, "consumptionStEvasion", GetConsumptionSt(static_cast<int>(Player::STATE::EVASION)));
		consumptionSt[static_cast<int>(Player::STATE::ATTACK)] =
			JsonUtility::GetFloat(s, "consumptionStAttack", GetConsumptionSt(static_cast<int>(Player::STATE::ATTACK)));
		paramData_.staminaCoolTime = JsonUtility::GetFloat(s, "staminaCoolTime", paramData_.staminaCoolTime);
		paramData_.invincibleTime = JsonUtility::GetFloat(s, "invincibleTime", paramData_.invincibleTime);
		paramData_.healHpAmount = JsonUtility::GetFloat(s, "healHpAmount", paramData_.healHpAmount);
		paramData_.initialRecoveryBottleCount = JsonUtility::GetInt(s, "initialRecoveryBottleCount", paramData_.initialRecoveryBottleCount);
		paramData_.consumeRecoveryBottleCount = JsonUtility::GetInt(s, "consumeRecoveryBottleCount", paramData_.consumeRecoveryBottleCount);
	}

	if (root.contains("movement"))
	{
		const auto& m = root["movement"];
		moveSpeed_[static_cast<int>(Player::STATE::RUN)] =
			JsonUtility::GetFloat(m, "speedMove", GetMoveSpeed(static_cast<int>(Player::STATE::RUN)));
		moveSpeed_[static_cast<int>(Player::STATE::FAST_RUN)] =
			JsonUtility::GetFloat(m, "speedDash", GetMoveSpeed(static_cast<int>(Player::STATE::FAST_RUN)));
		moveSpeed_[static_cast<int>(Player::STATE::EVASION)] =
			JsonUtility::GetFloat(m, "speedEvasion", GetMoveSpeed(static_cast<int>(Player::STATE::EVASION)));
		comboMoveSpeed_[static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_1)] =
			JsonUtility::GetFloat(m, "speedCombo_1", GetComboMoveSpeed(static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_1)));
		comboMoveSpeed_[static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_2)] =
			JsonUtility::GetFloat(m, "speedCombo_2", GetComboMoveSpeed(static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_2)));
		comboMoveSpeed_[static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_3)] =
			JsonUtility::GetFloat(m, "speedCombo_3", GetComboMoveSpeed(static_cast<int>(Player::STATE_ATTACK_COMBO::COMBO_3)));
		paramData_.rotTargetSlerpRate = JsonUtility::GetFloat(m, "rotTargetSlerpRate", paramData_.rotTargetSlerpRate);
		paramData_.attackStepLerpRate = JsonUtility::GetFloat(m, "attackStepLerpRate", paramData_.attackStepLerpRate);
	}

	if (root.contains("combat"))
	{
		const auto& c = root["combat"];
		paramData_.damageEnemyBody = JsonUtility::GetFloat(c, "damageEnemyBody", paramData_.damageEnemyBody);
		paramData_.damageEnemyWeapon = JsonUtility::GetFloat(c, "damageEnemyWeapon", paramData_.damageEnemyWeapon);
	}

	if (root.contains("animation") && root["animation"].is_array())
	{
		const auto& animArray = root["animation"];
		if (!animArray.empty())
		{
			animData_.clear();
			for (const auto& item : animArray)
			{
				if (!item.is_object())
				{
					continue;
				}
				AnimationData data;
				data.type = JsonUtility::GetInt(item, "key", 0);
				data.speed = JsonUtility::GetFloat(item, "speed", 0.0f);
				data.animIndex = JsonUtility::GetInt(item, "id", 0);
				animData_.push_back(data);
			}
		}
	}

	if (root.contains("lock") && root["lock"].is_object())
	{
		const auto& l = root["lock"];
		const int lockFrameNo = JsonUtility::GetInt(l, "lockFrameNo", lockData_[1].lockFrameNo);
		const float upAdd = JsonUtility::GetFloat(l, "upLockPosYAdd", lockData_[1].upLockPosYAdd);
		lockData_[1].lockFrameNo = lockFrameNo;
		lockData_[1].lockPos = JsonUtility::GetVector(l, "lockPos1", lockData_[1].lockPos);
		lockData_[1].upLockPosYAdd = upAdd;
		lockData_[2].lockFrameNo = lockFrameNo;
		lockData_[2].lockPos = JsonUtility::GetVector(l, "lockPos2", lockData_[2].lockPos);
		lockData_[2].upLockPosYAdd = upAdd;
		lockData_[4].lockFrameNo = lockFrameNo;
		lockData_[4].lockPos = JsonUtility::GetVector(l, "lockPos4", lockData_[4].lockPos);
		lockData_[4].upLockPosYAdd = upAdd;
	}

	// 攻撃コンボデータの読み込み
	if (root.contains("combo") && root["combo"].is_array())
	{
		const auto& comboArray = root["combo"];
		if (!comboArray.empty())
		{
			atkComboData_.clear();
			for (const auto& c : comboArray)
			{
				if (!c.is_object())
				{
					continue;
				}
				const int key = JsonUtility::GetInt(c, "key", 0);
				ComboData data;
				data.stepInputStart = JsonUtility::GetFloat(c, "stepInputStart", 0.0f);
				data.stepInputEnd = JsonUtility::GetFloat(c, "stepInputEnd", 0.0f);
				data.stepCollisionStart = JsonUtility::GetFloat(c, "stepColStart", 0.0f);
				data.stepCollisionEnd = JsonUtility::GetFloat(c, "stepColEnd", 0.0f);
				data.stepInterrupt = JsonUtility::GetFloat(c, "stepInterrupt", 0.0f);
				data.nextCombo = JsonUtility::GetInt(c, "NextComboKey", static_cast<int>(Player::STATE_ATTACK_COMBO::MAX));
				atkComboData_[key] = data;
			}
		}
	}

	if (root.contains("collider"))
	{
		const auto& col = root["collider"];
		lineParam_.localPosStart = JsonUtility::GetVector(col, "lineStartLocalPos", lineParam_.localPosStart);
		lineParam_.localPosEnd = JsonUtility::GetVector(col, "lineEndLocalPos", lineParam_.localPosEnd);
		capsuleParam_.localPosTop = JsonUtility::GetVector(col, "capsuleTopLocalPos", capsuleParam_.localPosTop);
		capsuleParam_.localPosDown = JsonUtility::GetVector(col, "capsuleDownLocalPos", capsuleParam_.localPosDown);
		capsuleParam_.radius = JsonUtility::GetFloat(col, "capsuleRadius", capsuleParam_.radius);
	}

	if (root.contains("effectAndSound"))
	{
		const auto& es = root["effectAndSound"];
		attackSeTriggerStep_ = JsonUtility::GetFloat(es, "attackSeTriggerStep", attackSeTriggerStep_);
		recoveryTriggerStep_ = JsonUtility::GetFloat(es, "recoveryTriggerStep", recoveryTriggerStep_);
		weaponAttachFrameNo_ = JsonUtility::GetInt(es, "weaponAttachFrameNo", weaponAttachFrameNo_);

		auto& bloodEff = effectData_[static_cast<int>(EffectManager::EFFECT_ID::BLOOD)];
		bloodEff.EffectFrameNo_ = JsonUtility::GetInt(es, "hitEffectFrameNo", bloodEff.EffectFrameNo_);
		if (es.contains("effectBloodScale"))
		{
			VECTOR scaleVec = JsonUtility::GetVector(es, "effectBloodScale", VScale(AsoUtility::VECTOR_ONE, bloodEff.effectScale_));
			bloodEff.effectScale_ = scaleVec.x;
		}

		auto& recoveryEff = effectData_[static_cast<int>(EffectManager::EFFECT_ID::HP_ABSOLUTE)];
		recoveryEff.effectScale_ = JsonUtility::GetFloat(es, "effectRecoveryScale", recoveryEff.effectScale_);
		recoveryEff.effectPos.y = JsonUtility::GetFloat(es, "effectRecoveryOffsetY", recoveryEff.effectPos.y);
	}

	if (root.contains("WeaponFrameNo"))
	{
		weaponAttachFrameNo_ = JsonUtility::GetInt(root, "WeaponFrameNo", weaponAttachFrameNo_);
	}
}

float PlayerData::GetMoveSpeed(int state) const
{
	auto it = moveSpeed_.find(state);
	return (it != moveSpeed_.end()) ? it->second : 0.0f;
}

float PlayerData::GetComboMoveSpeed(int comboState) const
{
	auto it = comboMoveSpeed_.find(comboState);
	return (it != comboMoveSpeed_.end()) ? it->second : 0.0f;
}

float PlayerData::GetConsumptionSt(int state) const
{
	auto it = consumptionSt.find(state);
	return (it != consumptionSt.end()) ? it->second : 0.0f;
}

const PlayerData::LockData& PlayerData::GetLockData(int index) const
{
	static const LockData empty{};
	auto it = lockData_.find(index);
	return (it != lockData_.end()) ? it->second : empty;
}

const PlayerData::EffectData& PlayerData::GetEffectData(int effectId) const
{
	static const EffectData empty{};
	auto it = effectData_.find(effectId);
	return (it != effectData_.end()) ? it->second : empty;
}
