#pragma once
#include <string>
#include <vector>
#include "MenuSceneBase.h"

class PauseScene : public MenuSceneBase
{
public:

	// 選択リスト
	enum class LIST
	{
		RESUME,
		TITLE,
		QUIT,
		MAX
	};

	// コンストラクタ
	PauseScene(void) = default;

	// デストラクタ
	~PauseScene(void)override = default;

	// 読み込み
	void Load(void)override;

	// 読み込み後の初期化
	void Init(void)override;

	// 更新
	void Update(void)override;

	// 描画
	void Draw(void)override;

protected:

	// メニュー項目決定時処理
	void OnMenuDecide(int index)override;

private:

	// メニュー開始位置のY座標調整値
	static constexpr float FONT_ADJUST_Y = 90.0f;
	static constexpr float BOX_ADJUST_Y = 105.0f;

	// ポーズ画面の高さ・太さ・枠太さ
	static constexpr float PAUSE_HEIGHT = 200.0f;
	static constexpr float PAUSE_SIZE = 1.0f;
	static constexpr float PAUSE_FRAME_SIZE = 3.0f;

	// ポーズ画面枠色・ブレンドパラメータ・背景色
	static constexpr int PAUSE_FRAME_COLOR = 0xffffff;
	static constexpr int PAUSE_BLENDPARAM = 168;
	static constexpr int PAUSE_COLOR = 0x000000;

	// 選択リスト
	const std::vector<std::wstring> pauseList_ =
	{
		L"ゲームに戻る",
		L"タイトルに戻る",
		L"ゲーム終了",
	};

};
