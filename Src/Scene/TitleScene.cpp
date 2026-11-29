#include <DxLib.h>
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SoundManager.h"
#include "../Manager/Game/UIManager.h"
#include "../Object/Common/Collider2D/ColliderBox2D.h"
#include "../UI/FontUI.h"
#include "../UI/ImgUI.h"
#include "../Utility/AsoUtility.h"
#include "TitleScene.h"

TitleScene::TitleScene(void)
	: SceneBase()
	, uiManager_(nullptr)
	, selectIndex_(0)
	, isHovered_(true)
	, isStickInput_(false)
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

	uiManager_->Add(
		static_cast<int>(UI_ID::CURSOR),
		std::make_unique<ImgUI>(
			selectHandle,
			Vector2F(halfScreen.x, 0.0f),
			SELECT_IMG_SIZE));

	// メニュー文字列をFontUIとして登録し、当たり判定を付与する
	for (int i = 0; i < LIST_MAX; ++i)
	{
		Vector2F fontPos = {
			halfScreen.x,
			(halfScreen.y + FONT_ADJUST.y) + (FONT_INTERVAL * i)
		};
		auto fontUI = std::make_unique<FontUI>(
			titleList_[i],
			fontPos,
			FONT_SIZE,
			FONT_THICKNESS,
			FONT_COLOR,
			FontUI::ALIGN::CENTER);

		auto collider = std::make_unique<ColliderBox2D>(
			ColliderBase2D::TAG::UI,
			Vector2F(
				halfScreen.x - BOX_ADJUST.x,
				(halfScreen.y + BOX_ADJUST.y) + (BOX_Y_INTERVAL * i)),
			BOX_SIZE);
		fontUI->SetCollider(std::move(collider));

		uiManager_->Add(GetMenuUIId(i), std::move(fontUI));
	}

	// BGM再生
	SoundManager::GetInstance().PlaySoundId(SoundManager::SOUND_ID::BGM_TITLE, true);

	// マウスカーソル表示を有効化
	InputManager::GetInstance().SetMouseFlag(true);
}

void TitleScene::Update(void)
{
	// 入力管理インスタンスを取得
	auto& ins = InputManager::GetInstance();

	// マウス判定
	Vector2F mPos = ins.GetMousePos();
	for (int i = 0; i < LIST_MAX; ++i)
	{
		if (uiManager_ && uiManager_->Contains(GetMenuUIId(i), mPos))
		{
			ins.SetMouseFlag(true);
			selectIndex_ = i;
			isHovered_ = true;
			break;
		}
	}

	// パッド入力
	auto pad = ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);
	float stickZ = ins.GetDirectionXZAKey(pad.AKeyLX, pad.AKeyLY).z;
	int dirY = (stickZ > STICK_DEAD_ZONE) ? -1 : (stickZ < -STICK_DEAD_ZONE) ? 1 : 0;

	// スティック入力があった場合、選択インデックスを更新
	if (dirY != 0)
	{
		ins.SetMouseFlag(false);

		if (!isStickInput_)
		{
			selectIndex_ = (selectIndex_ + dirY + LIST_MAX) % LIST_MAX;
			isStickInput_ = isHovered_ = true;
		}
	}
	else
	{
		isStickInput_ = false;
	}

	// カーソルUIの座標・表示状態更新およびUI一括更新
	if (uiManager_)
	{
		const auto* box = dynamic_cast<const ColliderBox2D*>(
			uiManager_->GetCollider(GetMenuUIId(selectIndex_)));
		bool showCursor = (isHovered_ && box != nullptr);
		uiManager_->SetActive(static_cast<int>(UI_ID::CURSOR), showCursor);
		if (showCursor)
		{
			float centerY =
				box->Top() + (box->Bottom() - box->Top()) * SELECT_IMG_ADJUST_Y;
			constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;
			uiManager_->SetPos(
				static_cast<int>(UI_ID::CURSOR),
				Vector2F(halfScreen.x, centerY));
		}
		uiManager_->Update();
	}

	// シーン遷移
	bool isDecide = ins.IsTrgMouseLeft()
		|| ins.IsPadBtnNew(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);

	// 決定入力があり、かつ選択中のUIが表示されている時
	if (isDecide && isHovered_)
	{
		// 選択肢に応じてシーン遷移またはアプリ終了
		if (selectIndex_ == static_cast<int>(LIST::START))
		{
			scnMng_.ChangeScene(SceneManager::SCENE_ID::GAME);
		}
		else if (selectIndex_ == static_cast<int>(LIST::QUIT))
		{
			Application::GetInstance().SetIsEnd();
		}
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
