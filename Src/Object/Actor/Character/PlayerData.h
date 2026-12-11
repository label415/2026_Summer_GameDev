#pragma once
#include <map>
#include <string>
#include <vector>
#include "../../Common/Collider/ColliderCapsule.h"
#include "../../Common/Collider/ColliderLine.h"

class PlayerData
{
public:

	// トランスフォームデータ
	struct TransformData
	{
		// 座標
		VECTOR pos = { 0.0f, 0.0f, 0.0f };
		// 大きさ
		float scale = 0.0f;
		// 回転軸Y
		float angleAxisY = 0.0f;
	};


	// 衝突・回復時のエフェクト再生データ
	struct EffectData
	{
		// 再生エフェクト追従フレーム番号
		int EffectFrameNo_ = 0;
		// 再生エフェクト追従座標
		VECTOR effectPos = { 0.0f, 0.0f, 0.0f };
		// 再生エフェクトの大きさ
		float effectScale_ = 0.0f;
	};

	// アニメーション登録データ
	struct AnimationData
	{
		// アニメーション種別
		int type = 0;
		// アニメーション再生速度
		float speed = 0.0f;
		// モデル内アニメーションインデックス
		int animIndex = 0;
	};

	// 攻撃コンボの登録データ
	struct ComboData
	{
		// 攻撃コンボの次の状態
		float stepInputStart = 0.0f;
		// 攻撃コンボの次の状態
		float stepInputEnd = 0.0f;
		// 攻撃コンボの次の状態
		float stepCollisionStart = 0.0f;
		// 攻撃コンボの次の状態
		float stepCollisionEnd = 0.0f;
		// 攻撃コンボの次の状態
		float stepInterrupt = 0.0f;
		// 攻撃コンボの次の状態
		int nextCombo = 0;
	};

	// コンストラクタ
	PlayerData(void);

	// デストラクタ
	~PlayerData(void) = default;

	// JSONからパラメータを読み込んで登録
	void Load(void);

	// 各種データ取得
	const std::wstring& GetModelKey(void) const { return modelKey_; }
	const std::vector<AnimationData>& GetAnimData(void) const { return animData_; }
	const TransformData& GetTransformData(void) const { return transformData_; }
	const ParamData& GetParamData(void) const { return paramData_; }
	float GetMoveSpeed(int state) const;
	float GetComboMoveSpeed(int comboState) const;
	float GetConsumptionSt(int state) const;
	const LockData& GetLockData(int index) const;
	const EffectData& GetEffectData(int effectId) const;
	const ColliderCapsule::Parame& GetCapsuleParam(void) const { return capsuleParam_; }
	const ColliderLine::Parame& GetLineParam(void) const { return lineParam_; }
	float GetAttackSeTriggerStep(void) const { return attackSeTriggerStep_; }
	float GetRecoveryTriggerStep(void) const { return recoveryTriggerStep_; }
	int GetWeaponAttachFrameNo(void) const { return weaponAttachFrameNo_; }
	const std::map<int, ComboData>& GetAtkComboData(void) const { return atkComboData_; }

private:

	// モデルリソースキー
	std::wstring modelKey_;

	// アニメーション登録一覧
	std::vector<AnimationData> animData_;

	// パラメータデータ
	TransformData transformData_;

	// 最大HP
	float maxHp = 0.0f;
	// 最大スタミナ値
	float maxSt = 0.0f;
	// 最小スタミナ値
	float minSt = 0.0f;
	// スタミナ回復量
	float recoverySt = 0.0f;
	// スタミナ回復開始までの時間
	float staminaCoolTime = 0.0f;
	// 無敵時間
	float invincibleTime = 0.0f;
	// 回復ボトル回復量
	float healHpAmount = 0.0f;
	// 初期回復ボトル所持数
	int initialRecoveryBottleCount = 0;
	// 回復ボトル消費数
	int consumeRecoveryBottleCount = 0;
	// 攻撃時の回転補間率
	float rotTargetSlerpRate = 0.0f;
	// 攻撃ステップの補間率
	float attackStepLerpRate = 0.0f;
	// 敵の体に与えるダメージ
	float damageEnemyBody = 0.0f;
	// 敵の武器に与えるダメージ
	float damageEnemyWeapon = 0.0f;

	// 移動速度
	std::map<std::wstring, float> moveSpeed_;

	// スタミナ消費量
	std::map<int, float> consumptionSt;

	// エフェクトデータ
	std::map<int, EffectData> effectData_;

	// コライダーのパラメータ
	ColliderCapsule::Parame capsuleParam_;
	ColliderLine::Parame lineParam_;

	// サウンド・回復トリガーステップ
	float attackSeTriggerStep_;
	float recoveryTriggerStep_;

	// 武器のアタッチフレーム番号
	int weaponAttachFrameNo_;

	// コンボデータ
	std::map<int, ComboData> atkComboData_;

	// デフォルト値・初期登録
	void RegisterDefaults(void);

	// 固定するフレーム番号
	int lockFrameNo_;

	// 固定するY座標
	VECTOR lockPos_;

	// 回避時の回転軸Y
	float avoidanceAngleAxisY = 0.0f;
};
