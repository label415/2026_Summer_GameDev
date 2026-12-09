#include "../Application.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/SoundManager.h"
#include "../Manager/Game/UIManager.h"
#include "../UI/ImgUI.h"
#include "TitleScene.h"

void TitleScene::Load(void)
{
	// 画像・フォントリソースの非同期読み込みを要求
	resMng_.Load(ResourceManager::SRC::IMG_TITLE);
	resMng_.Load(ResourceManager::SRC::UI_SELECTION_CURSOR);
	resMng_.Load(ResourceManager::SRC::FONT);
}

void TitleScene::Init(void)
{
	// UI管理の生成およびタイトルロゴ登録
	uiManager_ = std::make_unique<UIManager>();
	int titleHandle = resMng_.Load(ResourceManager::SRC::IMG_TITLE).handleId_;
	constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;

	uiManager_->Add(
		UI_ID_TITLE_LOGO,
		std::make_unique<ImgUI>(
			titleHandle,
			Vector2F(halfScreen.x, halfScreen.y - TITLE_IMG_ADJUST_Y),
			TITLE_IMG_SIZE));

	// メニュー項目・カーソルUIを初期化
	InitMenuUI(
		titleList_,
		halfScreen.y + FONT_ADJUST_Y,
		halfScreen.y + BOX_ADJUST_Y);

	// BGM再生
	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::BGM_TITLE, true);

	// マウスカーソル表示を有効化
	InputManager::GetInstance().SetMouseFlag(true);
}

void TitleScene::OnMenuDecide(int index)
{
	// 選択肢に応じてシーン遷移またはアプリ終了
	if (index == static_cast<int>(LIST::START))
	{
		scnMng_.ChangeScene(SceneManager::SCENE_ID::GAME);
	}
	else if (index == static_cast<int>(LIST::QUIT))
	{
		Application::GetInstance().SetIsEnd();
	}
}
