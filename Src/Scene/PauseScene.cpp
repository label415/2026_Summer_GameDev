#include <DxLib.h>
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SoundManager.h"
#include "../Manager/Game/UIManager.h"
#include "PauseScene.h"

PauseScene::PauseScene(void)
	: SceneBase()
	, uiManager_(nullptr)
{
}

void PauseScene::Load(void)
{
	// UI管理の生成およびメニュー項目の登録
	uiManager_ = std::make_unique<UIManager>();
	int selectHandle = resMng_.Load(ResourceManager::SRC::UI_SELECTION_CURSOR).handleId_;
	constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;

	MenuSelector::Config config;
	config.listCount = LIST_MAX;
	config.cursorUiId = UI_ID_CURSOR;
	config.menuBaseUiId = UI_ID_MENU_BASE;
	config.fontStartPos = { halfScreen.x, halfScreen.y - FONT_ADJUST.y };
	config.fontIntervalY = FONT_INTERVAL;
	config.boxStartPos = { halfScreen.x - BOX_ADJUST.x, halfScreen.y - BOX_ADJUST.y };
	config.boxIntervalY = BOX_Y_INTERVAL;
	config.boxSize = BOX_SIZE;
	config.selectImgSize = SELECT_IMG_SIZE;
	config.selectImgAdjustY = SELECT_IMG_ADJUST_Y;
	config.stickDeadZone = STICK_DEAD_ZONE;
	config.fontSize = FONT_SIZE;
	config.fontThickness = FONT_THICKNESS;
	config.fontColor = FONT_COLOR;
	menuSelector_.Init(*uiManager_, selectHandle, pauseList_, config);
}

void PauseScene::LoadEnd(void)
{
	// マウス入力を有効化
	InputManager::GetInstance().SetMouseFlag(true);
}

void PauseScene::Update(void)
{
	// ポーズシーン中はSEを停止する
	SoundManager::GetInstance().AllStopSE();

	if (!uiManager_)
	{
		return;
	}

	int decidedIndex = menuSelector_.Update(*uiManager_);
	if (decidedIndex == static_cast<int>(LIST::RESUME))
	{
		InputManager::GetInstance().SetMouseFlag(false);
		scnMng_.PopScene();
	}
	else if (decidedIndex == static_cast<int>(LIST::TITLE))
	{
		scnMng_.ChangeScene(SceneManager::SCENE_ID::TITLE);
	}
	else if (decidedIndex == static_cast<int>(LIST::QUIT))
	{
		Application::GetInstance().SetIsEnd();
	}
}

void PauseScene::Draw(void)
{
	// ポーズ画面半透明黒
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, PAUSE_BLENDPARAM);
	DrawBoxAA(
		PAUSE_HEIGHT,
		Application::HALF_SCREEN_SIZE.y - PAUSE_HEIGHT,
		Application::SCREEN_SIZE.x - PAUSE_HEIGHT,
		Application::HALF_SCREEN_SIZE.y + PAUSE_HEIGHT,
		PAUSE_COLOR,
		true, PAUSE_SIZE
	);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// ポーズ画面枠
	DrawBoxAA(
		PAUSE_HEIGHT,
		Application::HALF_SCREEN_SIZE.y - PAUSE_HEIGHT,
		Application::SCREEN_SIZE.x - PAUSE_HEIGHT,
		Application::HALF_SCREEN_SIZE.y + PAUSE_HEIGHT,
		PAUSE_FRAME_COLOR,
		false,
		PAUSE_FRAME_SIZE);

	// カーソルUI・メニュー文字列UIを一括描画
	if (uiManager_)
	{
		uiManager_->Draw();
	}
}

void PauseScene::Release(void)
{
	// UI管理の解放
	if (uiManager_)
	{
		uiManager_->Release();
	}
}
