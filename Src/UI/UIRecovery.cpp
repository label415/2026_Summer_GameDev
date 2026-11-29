#include <string>
#include <DxLib.h>
#include "../Manager/Common/ResourceManager.h"
#include "../Application.h"
#include "FontUI.h"
#include "UIRecovery.h"

UIRecovery::UIRecovery(int initCnt)
	: ImgUI(
		ResourceManager::GetInstance().Load(ResourceManager::SRC::UI_ITEMBOX).handleId_,
		Vector2F(
			Application::SCREEN_SIZE.x / UI_POS_ADJ.x,
			Application::SCREEN_SIZE.y / UI_POS_ADJ.y),
		BOX_SIZE)
	, displayCount_(initCnt)
	, bottleImg_(nullptr)
	, countFont_(nullptr)
	, countGetter_(nullptr)
{
	// リソース管理から回復瓶画像を取得する
	auto& resMng = ResourceManager::GetInstance();
	int bottleHandle = resMng.Load(ResourceManager::SRC::UI_RECOVERY_BOTTLE).handleId_;

	// 回復瓶用の画像UIを生成
	bottleImg_ = std::make_unique<ImgUI>(
		bottleHandle,
		pos_,
		BOTTLE_SIZE);

	// 回復瓶カウント用のフォントUIを生成
	countFont_ = std::make_unique<FontUI>(
		std::to_wstring(initCnt),
		Vector2F(
			Application::SCREEN_SIZE.x / FONT_POS_ADJ.x,
			Application::SCREEN_SIZE.y / FONT_POS_ADJ.y),
		FONT_SIZE,
		FONT_SIZE,
		FONT_COLOR);
}

UIRecovery::~UIRecovery(void) = default;

void UIRecovery::Update(void)
{
	// モデルがバインドされていれば最新の個数を表示へ反映する
	if (countGetter_)
	{
		SetBottleCnt(countGetter_());
	}
	if (countFont_)
	{
		countFont_->Update();
	}
}

void UIRecovery::Draw(void)
{
	// 非表示時は描画しない
	if (!active_)
	{
		return;
	}

	// アイテムボックスを描画
	ImgUI::Draw();

	// 回復瓶を描画
	if (bottleImg_)
	{
		bottleImg_->Draw();
	}

	// 回復瓶の数を描画
	if (countFont_)
	{
		countFont_->Draw();
	}
}

void UIRecovery::Release(void)
{
	// 子UIとベースUIの解放処理
	if (bottleImg_)
	{
		bottleImg_->Release();
	}
	if (countFont_)
	{
		countFont_->Release();
	}
	ImgUI::Release();
}

void UIRecovery::BindBottleCnt(std::function<int(void)> countGetter)
{
	// モデル側の個数取得関数を登録し、表示を即時同期する
	countGetter_ = std::move(countGetter);
	if (countGetter_)
	{
		SetBottleCnt(countGetter_());
	}
}

void UIRecovery::SetBottleCnt(int cnt)
{
	// 表示値に変化があった場合のみ描画用文字列を再生成する
	if (displayCount_ == cnt)
	{
		return;
	}
	displayCount_ = cnt;
	if (countFont_)
	{
		countFont_->SetText(std::to_wstring(displayCount_));
	}
}
