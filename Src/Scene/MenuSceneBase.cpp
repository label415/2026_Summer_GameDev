#include "../Application.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Game/UIManager.h"
#include "../Object/Common/Collider2D/ColliderBox2D.h"
#include "../UI/FontUI.h"
#include "../UI/ImgUI.h"
#include "MenuSceneBase.h"

MenuSceneBase::MenuSceneBase(void)
	: SceneBase()
	, uiManager_(nullptr)
	, selectIndex_(0)
	, isHovered_(true)
	, isStickInput_(false)
	, menuCount_(0)
{
}

MenuSceneBase::~MenuSceneBase(void) = default;

void MenuSceneBase::InitMenuUI(
	const std::vector<std::wstring>& items,
	float fontStartY,
	float boxStartY)
{
	if (!uiManager_)
	{
		uiManager_ = std::make_unique<UIManager>();
	}

	menuCount_ = static_cast<int>(items.size());
	constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;

	// 選択カーソルImgUIの登録
	int selectHandle = resMng_.Load(ResourceManager::SRC::UI_SELECTION_CURSOR).handleId_;
	uiManager_->Add(
		UI_ID_CURSOR,
		std::make_unique<ImgUI>(
			selectHandle,
			Vector2F(halfScreen.x, 0.0f),
			SELECT_IMG_SIZE));

	// 各メニュー文字列とボックス当たり判定を一括登録
	for (int i = 0; i < menuCount_; ++i)
	{
		Vector2F fontPos = {
			halfScreen.x,
			fontStartY + (MENU_INTERVAL * i)
		};
		auto fontUI = std::make_unique<FontUI>(
			items[i],
			fontPos,
			FONT_SIZE,
			FONT_THICKNESS,
			FONT_COLOR,
			FontUI::ALIGN::CENTER);

		auto collider = std::make_unique<ColliderBox2D>(
			ColliderBase2D::TAG::UI,
			Vector2F(
				halfScreen.x - BOX_OFFSET_X,
				boxStartY + (MENU_INTERVAL * i)),
			BOX_SIZE);
		fontUI->SetCollider(std::move(collider));

		uiManager_->Add(GetMenuUIId(i), std::move(fontUI));
	}
}

void MenuSceneBase::Update(void)
{
	// マウス・スティックによる選択インデックス更新
	UpdateMenuSelection();

	// カーソルUIの表示・座標更新とUI一括更新
	UpdateCursorUI();
	if (uiManager_)
	{
		uiManager_->Update();
	}

	// 決定入力があり、かつ項目選択中であれば派生側の処理を実行
	auto& ins = InputManager::GetInstance();
	bool isDecide = ins.IsTrgMouseLeft()
		|| ins.IsPadBtnNew(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);
	if (isDecide && isHovered_)
	{
		OnMenuDecide(selectIndex_);
	}
}

void MenuSceneBase::Draw(void)
{
	if (uiManager_)
	{
		uiManager_->Draw();
	}
}

void MenuSceneBase::Release(void)
{
	if (uiManager_)
	{
		uiManager_->Release();
	}
}

void MenuSceneBase::UpdateMenuSelection(void)
{
	if (menuCount_ <= 0)
	{
		return;
	}

	auto& ins = InputManager::GetInstance();

	// マウスホバー判定
	Vector2F mPos = ins.GetMousePos();
	for (int i = 0; i < menuCount_; ++i)
	{
		if (uiManager_ && uiManager_->Contains(GetMenuUIId(i), mPos))
		{
			ins.SetMouseFlag(true);
			selectIndex_ = i;
			isHovered_ = true;
			break;
		}
	}

	// ゲームパッドの左スティック入力判定
	auto pad = ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);
	float stickZ = ins.GetDirectionXZAKey(pad.AKeyLX, pad.AKeyLY).z;
	int dirY = (stickZ > STICK_DEAD_ZONE) ? -1 : (stickZ < -STICK_DEAD_ZONE) ? 1 : 0;

	if (dirY == 0)
	{
		isStickInput_ = false;
		return;
	}

	ins.SetMouseFlag(false);
	if (!isStickInput_)
	{
		selectIndex_ = (selectIndex_ + dirY + menuCount_) % menuCount_;
		isStickInput_ = true;
		isHovered_ = true;
	}
}

void MenuSceneBase::UpdateCursorUI(void)
{
	if (!uiManager_)
	{
		return;
	}

	// 基底コライダーから縦方向比率でカーソルY座標を取得
	const ColliderBase2D* collider = uiManager_->GetCollider(GetMenuUIId(selectIndex_));
	bool showCursor = (isHovered_ && collider != nullptr);
	uiManager_->SetActive(UI_ID_CURSOR, showCursor);
	if (!showCursor)
	{
		return;
	}

	float centerY = collider->GetRatioY(SELECT_IMG_ADJUST_Y);
	uiManager_->SetPos(
		UI_ID_CURSOR,
		Vector2F(static_cast<float>(Application::HALF_SCREEN_SIZE.x), centerY));
}
