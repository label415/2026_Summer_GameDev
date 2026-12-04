#include "../Application.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Game/UIManager.h"
#include "../Object/Common/Collider2D/ColliderBox2D.h"
#include "FontUI.h"
#include "ImgUI.h"
#include "MenuSelector.h"

MenuSelector::MenuSelector(void)
	: config_()
	, selectIndex_(0)
	, isHovered_(true)
	, isStickInput_(false)
{
}

void MenuSelector::Init(
	UIManager& uiManager,
	int cursorHandle,
	const std::wstring* labels,
	const Config& config)
{
	config_ = config;
	selectIndex_ = 0;
	isHovered_ = true;
	isStickInput_ = false;

	constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;

	// 選択カーソル画像を登録
	uiManager.Add(
		config_.cursorUiId,
		std::make_unique<ImgUI>(
			cursorHandle,
			Vector2F(halfScreen.x, 0.0f),
			config_.selectImgSize));

	// メニュー文字列をFontUIとして登録し、当たり判定を付与する
	for (int i = 0; i < config_.listCount; ++i)
	{
		Vector2F fontPos = {
			config_.fontStartPos.x,
			config_.fontStartPos.y + (config_.fontIntervalY * i)
		};
		auto fontUI = std::make_unique<FontUI>(
			labels[i],
			fontPos,
			config_.fontSize,
			config_.fontThickness,
			config_.fontColor,
			FontUI::ALIGN::CENTER);

		Vector2F boxPos = {
			config_.boxStartPos.x,
			config_.boxStartPos.y + (config_.boxIntervalY * i)
		};
		auto collider = std::make_unique<ColliderBox2D>(
			ColliderBase2D::TAG::UI,
			boxPos,
			config_.boxSize);
		fontUI->SetCollider(std::move(collider));

		uiManager.Add(GetMenuUIId(i), std::move(fontUI));
	}
}

int MenuSelector::Update(UIManager& uiManager)
{
	// マウス・スティックによる選択更新
	UpdateMouseSelection(uiManager);
	UpdateStickSelection();

	// カーソルUI更新とUI一括更新
	UpdateCursorUI(uiManager);
	uiManager.Update();

	// 決定入力があり、かつ選択中のUIが表示されている時のみインデックスを返す
	if (IsDecideTriggered() && isHovered_)
	{
		return selectIndex_;
	}

	return -1;
}

void MenuSelector::UpdateMouseSelection(UIManager& uiManager)
{
	auto& ins = InputManager::GetInstance();
	Vector2F mPos = ins.GetMousePos();
	for (int i = 0; i < config_.listCount; ++i)
	{
		if (uiManager.Contains(GetMenuUIId(i), mPos))
		{
			ins.SetMouseFlag(true);
			selectIndex_ = i;
			isHovered_ = true;
			break;
		}
	}
}

void MenuSelector::UpdateStickSelection(void)
{
	auto& ins = InputManager::GetInstance();
	auto pad = ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);
	float stickZ = ins.GetDirectionXZAKey(pad.AKeyLX, pad.AKeyLY).z;
	int dirY = (stickZ > config_.stickDeadZone) ? -1 : (stickZ < -config_.stickDeadZone) ? 1 : 0;

	if (dirY != 0)
	{
		ins.SetMouseFlag(false);
		if (!isStickInput_)
		{
			selectIndex_ = (selectIndex_ + dirY + config_.listCount) % config_.listCount;
			isStickInput_ = isHovered_ = true;
		}
	}
	else
	{
		isStickInput_ = false;
	}
}

void MenuSelector::UpdateCursorUI(UIManager& uiManager) const
{
	const auto* box = dynamic_cast<const ColliderBox2D*>(
		uiManager.GetCollider(GetMenuUIId(selectIndex_)));
	bool showCursor = (isHovered_ && box != nullptr);
	uiManager.SetActive(config_.cursorUiId, showCursor);
	if (showCursor)
	{
		float centerY =
			box->Top() + (box->Bottom() - box->Top()) * config_.selectImgAdjustY;
		constexpr Vector2F halfScreen = Application::HALF_SCREEN_SIZE;
		uiManager.SetPos(
			config_.cursorUiId,
			Vector2F(halfScreen.x, centerY));
	}
}

bool MenuSelector::IsDecideTriggered(void) const
{
	auto& ins = InputManager::GetInstance();
	return ins.IsTrgMouseLeft()
		|| ins.IsPadBtnNew(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);
}
