#include "pch.h"
#include "../../../Application.h"
#include "../../../Utility/AsoUtility.h"
#include "../../../Manager/Common/EffectManager.h"
#include "../../../Manager/Common/SceneManager.h"
#include "../../Common/Collider/ColliderBase.h"
#include "CharacterBase.h"

CharacterBase::CharacterBase(void)
	: ActorBase()
	, targetPos_(nullptr)
	, hp_(DEFAULT_MAX_HP)
	, maxHp_(DEFAULT_MAX_HP)
	, effHandle_(-1)
	, isInvincible_(false)
	, invincibleTimer_(0.0f)
	, deathAnimationTime_(0.0f)
	, animationController_(nullptr)
	, state_(0)
	, stateUpdate_(nullptr)
	, moveDir_(AsoUtility::VECTOR_ZERO)
	, movePow_(AsoUtility::VECTOR_ZERO)
	, prevPos_(AsoUtility::VECTOR_ZERO)
	, jumpPow_(AsoUtility::VECTOR_ZERO)
	, moveSpeed_(0.0f)
	, stepJump_(0.0f)
	, isJump_(false)
{
}

void CharacterBase::Update(void)
{
	// 生存していなければ更新しない
	if (!isAlive_)
	{
		return;
	}

	// 移動前座標を更新
	prevPos_ = transform_.pos;

	// 各キャラクターごとの更新処理
	UpdateProcess();

	// 移動方向に応じた遅延回転
	DelayRotate();

	// 重力による移動量
	CalcGravityPow();

	// 移動・衝突判定
	UpdateHitCollider();

	// モデル制御更新
	transform_.Update();

	// アニメーション再生
	animationController_->Update();

	// 各キャラクターごとの更新後処理
	UpdateProcessPost();
}

void CharacterBase::Draw(void)
{
	// 基底クラスの描画処理
	ActorBase::Draw();

	// 武器描画
	for (const auto& weapon : weapons_)
	{
		weapon->Draw();
	}
}

void CharacterBase::Release(void)
{
	// 再生中エフェクトを停止してからリソースを解放
	StopEffect();

	// 基底クラスの解放処理
	transform_.Release();

	// 各ポインタ変数開放
	if (animationController_)
	{
		animationController_->Release();
	}

	// 武器の解放処理
	for (const auto& weapon : weapons_)
	{
		if (weapon)
		{
			weapon->Release();
		}
	}
	weapons_.clear();
}

void CharacterBase::InitPost(void)
{
	// 所有武器のロード後初期化を一括実行
	for (const auto& weapon : weapons_)
	{
		if (weapon)
		{
			weapon->Init();
		}
	}
}

void CharacterBase::LoadWeapons(void)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon)
		{
			weapon->Load();
		}
	}
}

void CharacterBase::UpdateWeapons(void)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon)
		{
			weapon->Update();
		}
	}
}

void CharacterBase::SyncEffectPos(void) const
{
	EffectManager::GetInstance().SetPos(effHandle_, transform_.pos);
}

void CharacterBase::StopEffect(void)
{
	EffectManager::GetInstance().Stop(effHandle_);
	effHandle_ = -1;
}

void CharacterBase::UpdateInvincibleTimer(void)
{
	if (invincibleTimer_ <= 0.0f)
	{
		invincibleTimer_ = 0.0f;
		isInvincible_ = false;
		return;
	}

	invincibleTimer_ -= scnMng_.GetDeltaTime();
}

bool CharacterBase::AdvanceDeathFade(void)
{
	if (deathAnimationTime_ > DIE_END_THRESHOLD)
	{
		deathAnimationTime_ = DIE_END_THRESHOLD;
		return true;
	}
	deathAnimationTime_ += DIE_FADE_SPEED * scnMng_.GetDeltaTime();
	return false;
}

VECTOR CharacterBase::GetTargetDir(void)
{
	if (targetPos_ == nullptr)
	{
		return AsoUtility::VECTOR_ZERO;
	}

	// 自分と相手のベクトルを計算
	VECTOR targetVec = VSub(*targetPos_, transform_.pos);
	// ベクトルを正規化
	VECTOR targetdir = VNorm(targetVec);
	// Y座標を無効
	targetdir.y = 0.0f;

	return targetdir;
}

void CharacterBase::DelayRotate(void)
{
	// 移動方向から回転に変換する
	Quaternion goalRot = Quaternion::LookRotation(moveDir_);
	// 回転の補間
	transform_.quaRot =
		Quaternion::Slerp(transform_.quaRot, goalRot, ROT_SLERP_RATE);
}

void CharacterBase::CalcGravityPow(void)
{
	// 重力方向
	VECTOR dirGravity = AsoUtility::DIR_D;
	// 重力の強さ
	float gravityPow = Application::GetInstance().GetGravityPow() *
		scnMng_.GetDeltaTime();
	// 重力
	VECTOR gravity = VScale(dirGravity, gravityPow);
	jumpPow_ = VAdd(jumpPow_, gravity);

	// 重力速度の制限
	if (jumpPow_.y < MAX_FALL_SPEED)
	{
		jumpPow_.y = MAX_FALL_SPEED;
	}
}

void CharacterBase::UpdateHitCollider(void)
{
	// 移動処理
	transform_.pos = VAdd(transform_.pos, movePow_);

	// 衝突(カプセル)
	CollisionCapsule();

	// ジャンプ量を加算
	transform_.pos = VAdd(transform_.pos, jumpPow_);

	// 衝突(重力)
	CollisionGravity();
}

bool CharacterBase::IsFalling(void) const
{
	return VDot(AsoUtility::DIR_D, jumpPow_) > FALL_DOT_THRESHOLD;
}

void CharacterBase::CollisionGravity(void)
{
	// 落下中しか判定しない
	if (!IsFalling())
	{
		return;
	}

	// 線分コライダーが存在しなければ終了
	int lineType = static_cast<int>(ColliderBase::SHAPE::LINE);
	if (ownColliders_.count(lineType) == 0)
	{
		return;
	}

	// 各線分コライダーとステージモデルの接地判定を実施
	for (const auto& col : ownColliders_.at(lineType))
	{
		if (!col || !col->GetIsCollider())
		{
			continue;
		}

		// ステージとの交差点を検出して地面へ押し上げる
		for (const auto& hit : col->GetHitColliders())
		{
			auto hitCol = hit.lock();
			if (!hitCol || !hitCol->GetIsCollider()
				|| hitCol->GetTag() != ColliderBase::TAG::STAGE)
			{
				continue;
			}

			VECTOR pushUpPos = AsoUtility::VECTOR_ZERO;
			if (col->CalcPushUpAgainst(
				*hitCol, transform_.pos.y, pushUpPos,
				GROUND_PUSH_UP_OFFSET, false, true))
			{
				transform_.pos = pushUpPos;

				// 着地に伴いジャンプ状態と落下速度をリセット
				isJump_ = false;
				jumpPow_ = AsoUtility::VECTOR_ZERO;
				stepJump_ = 0.0f;
			}
		}
	}
}

void CharacterBase::CollisionCapsule(void)
{
	// カプセルコライダーが存在しなければ終了
	int capsuleType = static_cast<int>(ColliderBase::SHAPE::CAPSULE);
	if (ownColliders_.count(capsuleType) == 0)
	{
		return;
	}

	// 有効なカプセルコライダーごとに衝突モデルからの押し戻しを実行
	for (const auto& col : ownColliders_.at(capsuleType))
	{
		if (!col || !col->GetIsCollider() || !ShouldPushCapsule(*col))
		{
			continue;
		}

		// 接触したモデルコライダーに対して押し出し補正を適用
		for (const auto& hit : col->GetHitColliders())
		{
			auto hitCol = hit.lock();
			if (!hitCol || !hitCol->GetIsCollider())
			{
				continue;
			}

			VECTOR pushedPos = transform_.pos;
			if (col->CalcPushCapsuleAgainst(
				*hitCol, transform_.pos, pushedPos,
				CNT_TRY_COLLISION, COLLISION_BACK_DIS,
				true, false))
			{
				transform_.pos = pushedPos;
			}
		}
	}
}

void CharacterBase::SetFrameUserLocalPos(VECTOR localPos, int frameNo)
{
	// 対象フレームのローカル行列を初期値にリセットする
	MV1ResetFrameUserLocalMatrix(transform_.modelId, frameNo);
	// 対象フレームのローカル行列(大きさ、回転、位置)を取得する
	auto mat = MV1GetFrameLocalMatrix(transform_.modelId, frameNo);
	auto scl = MGetSize(mat);
	// 行列から回転を取り出す
	auto rot = MGetRotElem(mat);
	// 大きさ、回転、位置をローカル行列に戻す
	MATRIX mix = MGetIdent();
	mix = MMult(mix, MGetScale(scl));
	mix = MMult(mix, rot);
	// 調整したローカル座標を設定する
	mix = MMult(mix, MGetTranslate(localPos));
	// 合成した行列を対象フレームにセットし直して、アニメーションの移動値を無効化
	MV1SetFrameUserLocalMatrix(transform_.modelId, frameNo, mix);
}

void CharacterBase::ChangeState(int state)
{
	// 状態が変化していなければ何もしない
	if (state_ == state) { return; }

	// 状態を変更し、登録済みの状態遷移初期処理を実行
	state_ = state;
	stateChanges_[state_]();
}

void CharacterBase::TakeDamage(float amount)
{
	// HPを減算し、下限0.0fでクランプする
	if (hp_ < 0.0f)
	{
		hp_ = 0.0f;
		return;
	}
	hp_ -= amount;
}

void CharacterBase::HealHp(float amount)
{
	// HPを加算し、最大HPでクランプする
	if (hp_ > maxHp_)
	{
		hp_ = maxHp_;
		return;
	}
	hp_ += amount;
}
