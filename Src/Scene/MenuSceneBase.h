#pragma once
#include <memory>
#include <string>
#include <vector>
#include "../Template/Vector2Template.h"
#include "SceneBase.h"

class UIManager;

class MenuSceneBase : public SceneBase
{
public:

	// コンストラクタ
	MenuSceneBase(void);

	// デストラクタ
	~MenuSceneBase(void)override;

	// 更新
	void Update(void)override;

	// 描画
	void Draw(void)override;

	// 解放
	void Release(void)override;

protected:

	// UIカーソル画像サイズ・Y座標比率
	static constexpr Vector2F SELECT_IMG_SIZE = { 0.2f, 0.2f };
	static constexpr float SELECT_IMG_ADJUST_Y = 0.5f;

	// コントローラースティックのデッドゾーン
	static constexpr float STICK_DEAD_ZONE = 0.5f;

	// ボックスコライダーサイズ・X座標オフセット・項目間隔
	static constexpr Vector2F BOX_SIZE = { 300.0f, 60.0f };
	static constexpr float BOX_OFFSET_X = 150.0f;
	static constexpr float MENU_INTERVAL = 70.0f;

	// フォント色・サイズ・太さ
	static constexpr int FONT_COLOR = 0xffffff;
	static constexpr int FONT_SIZE = 30;
	static constexpr int FONT_THICKNESS = 30;

	// UI識別ID
	static constexpr int UI_ID_CURSOR = 0;
	static constexpr int UI_ID_MENU_BASE = 1;
	static constexpr int UI_ID_EXTRA_BASE = 100;

	// UI管理
	std::unique_ptr<UIManager> uiManager_;

	// 選択中のメニュー項目インデックス
	int selectIndex_;

	// 選択されているかの判定
	bool isHovered_;

	// スティック入力の判定
	bool isStickInput_;

	// メニュー項目数
	int menuCount_;

	// メニュー項目インデックスからUI識別IDを取得する
	int GetMenuUIId(int index) const { return UI_ID_MENU_BASE + index; }

	// カーソルUIおよびメニュー項目UIを一括登録する
	void InitMenuUI(
		const std::vector<std::wstring>& items,
		float fontStartY,
		float boxStartY);

	// メニュー項目の決定時処理
	virtual void OnMenuDecide(int index) = 0;

private:

	// マウス・ゲームパッドによる選択インデックス更新
	void UpdateMenuSelection(void);

	// カーソルUIの表示状態・座標更新
	void UpdateCursorUI(void);

};
