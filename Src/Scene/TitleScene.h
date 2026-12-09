#pragma once
#include <string>
#include <vector>
#include "MenuSceneBase.h"

class TitleScene : public MenuSceneBase
{
public:

	// 選択リスト
	enum class LIST
	{
		START,
		QUIT,
		MAX
	};

	// コンストラクタ
	TitleScene(void) = default;

	// デストラクタ
	~TitleScene(void)override = default;

	// 読み込み
	void Load(void)override;

	// 読み込み後の初期化
	void Init(void)override;

protected:

	// メニュー項目決定時処理
	void OnMenuDecide(int index)override;

private:

	// タイトル画像サイズ・Y座標調整値
	static constexpr Vector2F TITLE_IMG_SIZE = { 1.0f, 1.0f };
	static constexpr float TITLE_IMG_ADJUST_Y = 100.0f;

	// メニュー開始位置のY座標調整値
	static constexpr float FONT_ADJUST_Y = 90.0f;
	static constexpr float BOX_ADJUST_Y = 75.0f;

	// タイトルロゴ用UI識別ID
	static constexpr int UI_ID_TITLE_LOGO = UI_ID_EXTRA_BASE;

	// 選択リスト
	const std::vector<std::wstring> titleList_ =
	{
		L"GAME START",	// ゲーム開始
		L"QUIT",		// ゲーム終了
	};

};
