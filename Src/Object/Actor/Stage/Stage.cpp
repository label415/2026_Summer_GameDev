#include "../../../Manager/Common/ResourceManager.h"
#include "../../../Manager/Common/SceneManager.h"
#include "../../Common/Collider/ColliderModel.h"
#include "../../Common/Collider/ColliderSphere.h"
#include "Stage.h"

void Stage::Update(void)
{
	// ステージの衝突応答処理を実行
	UpdateHitCollider();
}

void Stage::Load(void)
{
	// ステージモデルの非同期読み込みを要求
	resMng_.Load(ResourceManager::SRC::MODEL_MAIN_STAGE);
}

void Stage::InitResource(void)
{
	// 読み込み済みステージモデルを複製設定
	transform_.SetModel(resMng_.LoadModelDuplicate(
		ResourceManager::SRC::MODEL_MAIN_STAGE));
}

void Stage::InitTransform(void)
{
	// 大きさ、回転、座標の初期化
	transform_.scl = STAGE_SCALE;
	transform_.pos = STAGE_POS;
	transform_.Update();
}

void Stage::InitCollider(void)
{
	// DxLib側のモデル衝突判定情報を構築
	MV1SetupCollInfo(transform_.modelId);

	// ステージモデルが反応する対象タグ
	std::vector<ColliderBase::TAG> targetTags = { ColliderBase::TAG::NONE };

	// モデルコライダーを生成
	auto colModel = std::make_shared<ColliderModel>(
		ColliderBase::TAG::STAGE,
		targetTags,
		&transform_
	);

	// 衝突判定から除外するフレーム名を登録
	for (const std::wstring& name : EXCLUDE_FRAME_NAMES)
	{
		colModel->AddExcludeFrameId(name);
	}

	// 衝突判定対象とするフレーム名を登録
	for (const std::wstring& name : TARGET_FRAME_NAMES)
	{
		colModel->AddTargetFrameId(name);
	}

	// モデル形状として所有コライダーへ格納
	ownColliders_[static_cast<int>(ColliderBase::SHAPE::MODEL)].push_back(colModel);
}
