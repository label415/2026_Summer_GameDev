#include <DxLib.h>
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SoundManager.h"
#include "../Object/Camera.h"
#include "../Manager/Game/UIManager.h"
#include "../Object/Common/Collider2D/ColliderBox2D.h"
#include "../UI/FontUI.h"
#include "../UI/ImgUI.h"
#include "../Utility/AsoUtility.h"
#include "PauseScene.h"

PauseScene::PauseScene(void)
	: SceneBase()
	, uiManager_(nullptr)
	, isHovered_(true)
	, isStickInput_(false)
	, selectIndex_(0)
{
}

void PauseScene::Load(void)
{
	// UI管理の生成およびカーソルImgUIの登録
	uiManager_ = std::make_unique<UIManager>();
	int selectHandle = resMng_.Load(ResourceManager::SRC::UI_SELECTION_CURSOR).handleId_;
	constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;
	uiManager_->Add(
		UI_ID_CURSOR,
		std::make_unique<ImgUI>(
			selectHandle,
			Vector2F(halfScreen.x, 0.0f),
			SELECT_IMG_SIZE));

	// メニュー文字列をFontUIとして登録し、当たり判定を付与する
	for (int i = 0; i < LIST_MAX; ++i)
	{
		Vector2F fontPos = {
			halfScreen.x,
			(halfScreen.y - FONT_ADJUST.y) + (FONT_INTERVAL * i)
		};
		auto fontUI = std::make_unique<FontUI>(
			pauseList_[i],
			fontPos,
			FONT_SIZE,
			FONT_THICKNESS,
			FONT_COLOR,
			FontUI::ALIGN::CENTER);

		auto collider = std::make_unique<ColliderBox2D>(
			ColliderBase2D::TAG::UI,
			Vector2F(
				halfScreen.x - BOX_ADJUST.x,
				(halfScreen.y - BOX_ADJUST.y) + (BOX_Y_INTERVAL * i)),
			BOX_SIZE);
		fontUI->SetCollider(std::move(collider));

		uiManager_->Add(GetMenuUIId(i), std::move(fontUI));
	}
}

void PauseScene::LoadEnd(void)
{
	// マウス入力を有効化
	InputManager::GetInstance().SetMouseFlag(true);
}

void PauseScene::Update(void)
{
	// ポーズシーン中は、SEを停止する
	SoundManager::GetInstance().AllStopSE();

	// 入力管理インスタンスを取得
	auto& ins = InputManager::GetInstance();

	// マウス判定
	Vector2F mPos = ins.GetMousePos();
	for (int i = 0; i < LIST_MAX; ++i)
	{
		// マウスがUIコライダー内にあるか判定
		if (uiManager_ && uiManager_->Contains(GetMenuUIId(i), mPos))
		{
			// マウス入力を有効化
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
		// マウス入力を無効化
		ins.SetMouseFlag(false);

		// スティック入力が初めての入力である場合、選択インデックスを更新
		if (!isStickInput_)
		{
			// 選択インデックスを更新し、スティック入力フラグを立てる
			selectIndex_ = (selectIndex_ + dirY + LIST_MAX) % LIST_MAX;
			isStickInput_ = isHovered_ = true;
		}
	}
	else
	{
		// スティック入力がない場合、フラグをリセット
		isStickInput_ = false;
	}

	// カーソルUIの表示・座標更新およびUI一括更新
	if (uiManager_)
	{
		const auto* box = dynamic_cast<const ColliderBox2D*>(
			uiManager_->GetCollider(GetMenuUIId(selectIndex_)));
		bool showCursor = (isHovered_ && box != nullptr);
		uiManager_->SetActive(UI_ID_CURSOR, showCursor);
		if (showCursor)
		{
			float centerY =
				box->Top() + (box->Bottom() - box->Top()) * SELECT_IMG_ADJUST_Y;
			constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;
			uiManager_->SetPos(
				UI_ID_CURSOR,
				Vector2F(halfScreen.x, centerY));
		}
		uiManager_->Update();
	}

	// 決定入力があり、かつ選択中のUIが表示されている時
	bool isDecide = ins.IsTrgMouseLeft()
		|| ins.IsPadBtnNew(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);
	if (isDecide && isHovered_)
	{
		// 選択肢に応じてシーン遷移またはアプリ終了
		if (selectIndex_ == static_cast<int>(LIST::RESUME))
		{
			InputManager::GetInstance().SetMouseFlag(false);
			scnMng_.PopScene();
		}
		// タイトルに戻るを選択した場合、タイトルシーンに遷移する
		else if (selectIndex_ == static_cast<int>(LIST::TITLE))
		{
			scnMng_.ChangeScene(SceneManager::SCENE_ID::TITLE);
		}
		// ゲーム終了を選択した場合、アプリケーションを終了する
		else if (selectIndex_ == static_cast<int>(LIST::QUIT))
		{
			Application::GetInstance().SetIsEnd();
		}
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
