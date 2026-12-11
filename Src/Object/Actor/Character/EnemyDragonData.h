#pragma once
#include <string>
#include <vector>
#include "../../../Utility/AsoUtility.h"
#include "../../Common/Collider/ColliderCapsule.h"
#include "../../Common/Collider/ColliderLine.h"

/// <summary>
/// ドラゴンのパラメータデータ定義・登録クラス
/// </summary>
class EnemyDragonData
{
public:

	// トランスフォームデータ
	struct TransformData
	{
		VECTOR defaultPos_ = { 0.0f, 0.0f, 0.0f };
		float scale_ = 0.0f;
		VECTOR defaultLocalRot_ = { 0.0f, 0.0f, 0.0f };
		float maxHeight_ = 0.0f;
	};

	// ステータスデータ
	struct StatusData
	{
		float maxHp_ = 0.0f;
		float damageHitPlayerWeapon_ = 0.0f;
		float invincibleTime_ = 0.0f;
		float takeoffSpeed_ = 0.0f;
		float speedMove_ = 0.0f;
		float speedDash_ = 0.0f;
	};

	// アニメーションデータ
	struct AnimData
	{
		float speedIdle_ = 0.0f;
		float speedWalk_ = 0.0f;
		float speedCharge_ = 0.0f;
		float speedFlying_ = 0.0f;
		float speedBreathAttack_ = 0.0f;
		float speedHover_ = 0.0f;
		float speedTakeoff_ = 0.0f;
		float speedLanding_ = 0.0f;
		float speedDie_ = 0.0f;
		float speedFlyingAttack_ = 0.0f;
		float speedRoar_ = 0.0f;
		float speedMeleeAttack_ = 0.0f;
		int lockFrameNo_ = 0;
		VECTOR lockPos_ = { 0.0f, 0.0f, 0.0f };
	};

	// アニメーション登録データ
	struct AnimDef
	{
		int type = 0;
		float speed = 0.0f;
	};

	// AIパラメータデータ
	struct AiData
	{
		float distNear_ = 0.0f;
		float distMid_ = 0.0f;
		float distFar_ = 0.0f;
		int probTakeoff_ = 0;
		int probMeleeInNear_ = 0;
		int probPatrolInMid_ = 0;
		int probChargeInMid_ = 0;
		int probLanding_ = 0;
		int stateRand_ = 0;
		float stateMinWaitTime_ = 0.0f;
		int stateEndRand_ = 0;
		std::vector<float> attackRangeDistances_;
	};

	// 攻撃パラメータデータ
	struct AttackData
	{
		float flyingAttackAnimStateTime_ = 0.0f;
		float flyingAttackFireStep_ = 0.0f;
		float flyingAttackEndStep_ = 0.0f;
		float breathSe2StartStep_ = 0.0f;
		float breathSe2EndStep_ = 0.0f;
		float breathAttackStartStep_ = 0.0f;
		float breathAnimLoopStart_ = 0.0f;
		float breathAnimLoopEnd_ = 0.0f;
		float breathAttackDuration_ = 0.0f;
		float breathWeaponEndStep_ = 0.0f;
		float breathAttackEndStep_ = 0.0f;
		float meleeAttackSeStartStep_ = 0.0f;
		float meleeMoveDirLockStep_ = 0.0f;
		float meleeAttackCollider_ = 0.0f;
	};

	// 部位のカプセルフレーム
	struct FramePair
	{
		int partTag = 0;
		int top = 0;
		int down = 0;
	};

	// コライダーパラメータデータ
	struct ColliderData
	{
		ColliderLine::Parame lineParam_;
		ColliderCapsule::Parame capsuleParam_;
		float hitRadius_ = 0.0f;
		float bodyRadius_ = 0.0f;
		float neckTailRadius_ = 0.0f;
		float bodyColOffsetY_ = 0.0f;
		float neckTailColOffsetY_ = 0.0f;
		std::vector<FramePair> capsuleFrames_;
	};

	// エフェクト・サウンドパラメータデータ
	struct EffectAndSoundData
	{
		float seSpeedPatrol_ = 0.0f;
		int frameNoMouth_ = 0;
		VECTOR effectRoarScale_ = { 0.0f, 0.0f, 0.0f };
		VECTOR effectChargeScale_ = { 0.0f, 0.0f, 0.0f };
		VECTOR effectBloodScale_ = { 0.0f, 0.0f, 0.0f };
	};

	// コンストラクタ
	EnemyDragonData(void);

	// デストラクタ
	~EnemyDragonData(void) = default;

	// JSONからパラメータを読み込んで登録
	void Load(void);

	// 各種データ取得
	const std::wstring& GetModelKey(void) const { return modelKey_; }
	const TransformData& GetTransform(void) const { return transform_; }
	const StatusData& GetStatus(void) const { return status_; }
	const AnimData& GetAnim(void) const { return anim_; }
	const std::vector<AnimDef>& GetAnimDefs(void) const { return animDefs_; }
	const AiData& GetAi(void) const { return ai_; }
	const AttackData& GetAttack(void) const { return attack_; }
	const ColliderData& GetCollider(void) const { return collider_; }
	const EffectAndSoundData& GetEffectAndSound(void) const { return effectAndSound_; }

private:

	std::wstring modelKey_;
	TransformData transform_;
	StatusData status_;
	AnimData anim_;
	std::vector<AnimDef> animDefs_;
	AiData ai_;
	AttackData attack_;
	ColliderData collider_;
	EffectAndSoundData effectAndSound_;

	// デフォルト値・初期登録
	void RegisterDefaults(void);

	// アニメーション登録一覧の更新
	void UpdateAnimDefs(void);
};
