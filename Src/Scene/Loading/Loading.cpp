#include <string>
#include <DxLib.h>
#include "../../Manager/Common/ResourceManager.h"
#include "../../UI/FontUI.h"
#include "../../Application.h"
#include "Loading.h"

Loading::Loading(void)
	: loadTimer_(0)
	, isLoading_(false)
	, fontUI_(nullptr)
{
}

Loading::~Loading(void) = default;

void Loading::Load(void)
{
	// 描画位置を計算してFontUIを生成
	const Vector2F pos = {
		Application::SCREEN_SIZE.x - FONT_ADJUST.x,
		Application::SCREEN_SIZE.y - FONT_ADJUST.y
	};

	fontUI_ = std::make_unique<FontUI>(
		LOADING_TEXT,
		pos,
		FONT_SIZE,
		FONT_THICKNESS,
		FONT_COLOR);
}

void Loading::Update(void)
{
	if (!isLoading_)
	{
		return;
	}

	loadTimer_++;

	// ロード中のドットアニメーションを更新
	if (fontUI_)
	{
		int dotCount = (loadTimer_ / DOT_ANIM_INTERVAL) % DOT_ANIM_CYCLE;
		std::wstring text =
			std::wstring(LOADING_TEXT) + std::wstring(dotCount, L'.');
		fontUI_->SetText(text);
		fontUI_->Update();
	}

	// 読込中のものがなくなったら or 最低ロード時間経過
	if (GetASyncLoadNum() == 0 && loadTimer_ >= MIN_LOAD_TIME)
	{
		loadTimer_ = 0;
		isLoading_ = false;
	}
}

void Loading::Draw(void)
{
	if (!isLoading_)
	{
		return;
	}

	// ロード中の文字列を描画
	if (fontUI_)
	{
		fontUI_->Draw();
	}
}

void Loading::Release(void)
{
	if (fontUI_)
	{
		fontUI_->Release();
	}
}

void Loading::StartAsyncLoad(void)
{
	isLoading_ = true;

	// 非同期読み込み開始
	SetUseASyncLoadFlag(true);
}

void Loading::EndAsyncLoad(void)
{
	// 非同期読み込み終了
	SetUseASyncLoadFlag(false);
}
