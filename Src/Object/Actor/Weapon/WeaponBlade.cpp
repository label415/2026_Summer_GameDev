#include "../../../Utility/AsoUtility.h"
#include "../../../Manager/Common/ResourceManager.h"
#include "../../Common/Collider/ColliderCapsule.h"
#include "WeaponBlade.h"

WeaponBlade::WeaponBlade(const Transform& followTransform, int followFrameId)
	: WeaponBase(WeaponBase::WEAPON_TYPE::BLADE, followTransform, followFrameId)
{
	isAlive_ = false;
}

void WeaponBlade::Update(void)
{
	// 基底クラスの追従更新処理を実行
	WeaponBase::Update();
}

void WeaponBlade::Load(void)
{
	// 武器モデルの非同期読み込みを要求
	resMng_.Load(ResourceManager::SRC::MODEL_WEAPON_BLADE);
}

void WeaponBlade::InitResource(void)
{
	// 読み込み済み武器モデルハンドルを設定
	transform_.SetModel(
		resMng_.Load(ResourceManager::SRC::MODEL_WEAPON_BLADE).handleId_);
}

void WeaponBlade::InitTransform(void)
{
	// モデルの大きさ、回転、座標の初期化
	transform_.scl = VScale(AsoUtility::VECTOR_ONE, SCALE);
	transform_.quaRot = Quaternion();
	transform_.quaRotLocal = Quaternion();
	transform_.pos = AsoUtility::VECTOR_ZERO;
	localPos_ = DEFAULT_LOCAL_POS;
	localRot_ = {
		AsoUtility::Deg2RadF(0.0f),
		AsoUtility::Deg2RadF(0.0f),
		AsoUtility::Deg2RadF(DEFAULT_LOCAL_ROT_Z_DEG)
	};
}

void WeaponBlade::InitCollider(void)
{
	// 攻撃対象タグ（敵本体など）
	std::vector<ColliderBase::TAG> targetTags = {
		ColliderBase::TAG::ENEMY
	};

	// カプセルコライダー生成・登録
	capsuleCollider_ = std::make_shared<ColliderCapsule>(
		ColliderBase::TAG::PLAYER_WEAPON,
		targetTags,
		&transform_,
		COL_CAPSULE_TOP_LOCAL_POS,
		COL_CAPSULE_DOWN_LOCAL_POS,
		COL_CAPSULE_RADIUS
	);

	// 初期状態は当たり判定を無効化
	capsuleCollider_->SetIsCollider(false);

	// コライダーを所有コライダーに登録
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::CAPSULE)].push_back(capsuleCollider_);
}

void WeaponBlade::SetCollider(void)
{
	// 生存フラグを有効化し、カプセルコライダーをオンにする
	isAlive_ = true;
	if (capsuleCollider_)
	{
		capsuleCollider_->SetIsCollider(true);
	}
}

void WeaponBlade::ClearCollider(void)
{
	// 生存フラグを無効化し、カプセルコライダーを初期状態へ戻す
	isAlive_ = false;
	if (!capsuleCollider_)
	{
		return;
	}

	// 当たり判定をオフにする
	capsuleCollider_->SetIsCollider(false);

	// 生成時の初期座標・初期サイズに戻す
	capsuleCollider_->SetLocalPosTop(COL_CAPSULE_TOP_LOCAL_POS);
	capsuleCollider_->SetLocalPosDown(COL_CAPSULE_DOWN_LOCAL_POS);
	capsuleCollider_->SetRadius(COL_CAPSULE_RADIUS);
}
