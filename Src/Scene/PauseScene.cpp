#include <DxLib.h>
#include "../Application.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/SoundManager.h"
#include "PauseScene.h"

void PauseScene::Load(void)
{
	// カーソルUIおよびメニュー項目UIを一括登録
	constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;
	InitMenuUI(
		pauseList_,
		halfScreen.y - FONT_ADJUST_Y,
		halfScreen.y - BOX_ADJUST_Y);
}

void PauseScene::Init(void)
{
	// マウス入力を有効化
	InputManager::GetInstance().SetMouseFlag(true);
}

void PauseScene::Update(void)
{
	// ポーズシーン中はSEを停止する
	SoundManager::GetInstance().AllStopSE();

	// 共通メニュー選択・決定処理を更新
	MenuSceneBase::Update();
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
		true,
		PAUSE_SIZE);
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
	MenuSceneBase::Draw();
}

void PauseScene::OnMenuDecide(int index)
{
	// 選択肢に応じてゲーム復帰・シーン遷移・アプリ終了
	if (index == static_cast<int>(LIST::RESUME))
	{
		InputManager::GetInstance().SetMouseFlag(false);
		scnMng_.PopScene();
	}
	else if (index == static_cast<int>(LIST::TITLE))
	{
		scnMng_.ChangeScene(SceneManager::SCENE_ID::TITLE);
	}
	else if (index == static_cast<int>(LIST::QUIT))
	{
		Application::GetInstance().SetIsEnd();
	}
}
