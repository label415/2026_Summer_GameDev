#include <DxLib.h>
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SoundManager.h"
#include "../Manager/Game/UIManager.h"
#include "../UI/ImgUI.h"
#include "TitleScene.h"

TitleScene::TitleScene(void)
	: SceneBase()
	, uiManager_(nullptr)
{
}

void TitleScene::Load(void)
{
	// 画像・フォントリソースの非同期読み込みを要求
	resMng_.Load(ResourceManager::SRC::IMG_TITLE);
	resMng_.Load(ResourceManager::SRC::UI_SELECTION_CURSOR);
	resMng_.Load(ResourceManager::SRC::FONT);
}

void TitleScene::LoadEnd(void)
{
	// UI管理の生成
	uiManager_ = std::make_unique<UIManager>();

	// 読み込み済み画像ハンドル取得とUI登録
	int titleHandle = resMng_.Load(ResourceManager::SRC::IMG_TITLE).handleId_;
	int selectHandle = resMng_.Load(ResourceManager::SRC::UI_SELECTION_CURSOR).handleId_;
	constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;

	// タイトルロゴ
	uiManager_->Add(static_cast<int>(UI_ID::TITLE_LOGO),
		std::make_unique<ImgUI>(titleHandle, Vector2F(halfScreen.x,
			halfScreen.y - TITLE_IMG_ADJUST_Y), TITLE_IMG_SIZE));

	// メニュー項目とカーソルを共通セレクタへ登録
	MenuSelector::Config config;
	config.listCount = LIST_MAX;
	config.cursorUiId = static_cast<int>(UI_ID::CURSOR);
	config.menuBaseUiId = static_cast<int>(UI_ID::MENU_START);
	config.fontStartPos = { halfScreen.x, halfScreen.y + FONT_ADJUST.y };
	config.fontIntervalY = FONT_INTERVAL;
	config.boxStartPos = { halfScreen.x - BOX_ADJUST.x, halfScreen.y + BOX_ADJUST.y };
	config.boxIntervalY = BOX_Y_INTERVAL;
	config.boxSize = BOX_SIZE;
	config.selectImgSize = SELECT_IMG_SIZE;
	config.selectImgAdjustY = SELECT_IMG_ADJUST_Y;
	config.stickDeadZone = STICK_DEAD_ZONE;
	config.fontSize = FONT_SIZE;
	config.fontThickness = FONT_THICKNESS;
	config.fontColor = FONT_COLOR;
	menuSelector_.Init(*uiManager_, selectHandle, titleList_, config);

	// BGM再生
	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::BGM_TITLE, true);

	// マウスカーソル表示を有効化
	InputManager::GetInstance().SetMouseFlag(true);
}

void TitleScene::Update(void)
{
	if (!uiManager_)
	{
		return;
	}

	int decidedIndex = menuSelector_.Update(*uiManager_);
	if (decidedIndex == static_cast<int>(LIST::START))
	{
		scnMng_.ChangeScene(SceneManager::SCENE_ID::GAME);
	}
	else if (decidedIndex == static_cast<int>(LIST::QUIT))
	{
		Application::GetInstance().SetIsEnd();
	}
}

void TitleScene::Draw(void)
{
	// 登録されたUIを一括描画
	if (uiManager_)
	{
		uiManager_->Draw();
	}
}

void TitleScene::Release(void)
{
	// UI管理の解放
	if (uiManager_)
	{
		uiManager_->Release();
	}
}
