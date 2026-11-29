#include "../../../Manager/Common/ResourceManager.h"
#include "../../../Utility/AsoUtility.h"
#include "SkyDome.h"

void SkyDome::Update(void)
{
	// スカイドームをゆっくり回転させる
	transform_.quaRot = Quaternion::Mult(transform_.quaRot,
		Quaternion::AngleAxis(AsoUtility::Deg2RadF(ROT_SPEED_DEG), AsoUtility::AXIS_Y));

	// モデル制御更新
	transform_.Update();
}

void SkyDome::Draw(void)
{
	// ライティングを無効化して描画
	SetUseLighting(false);
	MV1DrawModel(transform_.modelId);
	SetUseLighting(true);
}

void SkyDome::InitLoad(void)
{
	// スカイドームモデルの非同期読み込みを要求
	resMng_.Load(ResourceManager::SRC::MODEL_SKY_DOME);
}

void SkyDome::InitModel(void)
{
	// 読み込み済みスカイドームモデルを複製設定
	transform_.SetModel(resMng_.LoadModelDuplicate(
		ResourceManager::SRC::MODEL_SKY_DOME));
}

void SkyDome::InitTransform(void)
{
	// スカイドームの大きさ、回転、座標の初期化
	transform_.scl = DEFAULT_SCALE;
	transform_.quaRot = Quaternion::Identity();
	transform_.quaRotLocal = Quaternion::Identity();
	transform_.quaRotLocal =
		Quaternion::Mult(transform_.quaRotLocal,
			Quaternion::AngleAxis(AsoUtility::Deg2RadF(AsoUtility::DEG_180), AsoUtility::AXIS_Y));
	transform_.pos = { 0.0f, 0.0f, 0.0f };
	transform_.Update();
}

void SkyDome::InitPost(void)
{
	// Zバッファ無効(突き抜け対策)
	MV1SetUseZBuffer(transform_.modelId, false);
	MV1SetWriteZBuffer(transform_.modelId, false);
}
