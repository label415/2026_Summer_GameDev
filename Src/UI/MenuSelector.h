#pragma once
#include <string>
#include "../Template/Vector2Template.h"

class UIManager;

class MenuSelector
{
public:

	// メニュー構成パラメータ
	struct Config
	{
		int listCount = 0;
		int cursorUiId = 0;
		int menuBaseUiId = 1;
		Vector2F fontStartPos = { 0.0f, 0.0f };
		float fontIntervalY = 0.0f;
		Vector2F boxStartPos = { 0.0f, 0.0f };
		float boxIntervalY = 0.0f;
		Vector2F boxSize = { 0.0f, 0.0f };
		Vector2F selectImgSize = { 0.0f, 0.0f };
		float selectImgAdjustY = 0.5f;
		float stickDeadZone = 0.5f;
		int fontSize = 30;
		int fontThickness = 30;
		int fontColor = 0xffffff;
	};

	// コンストラクタ
	MenuSelector(void);

	// デストラクタ
	~MenuSelector(void) = default;

	// メニュー項目・カーソルUIを初期化して登録する
	void Init(
		UIManager& uiManager,
		int cursorHandle,
		const std::wstring* labels,
		const Config& config);

	// 入力・カーソルを更新し、決定された項目インデックスを返す（未決定時は -1）
	int Update(UIManager& uiManager);

private:

	// 構成パラメータ
	Config config_;

	// 現在の選択インデックス
	int selectIndex_;

	// 選択中かどうか
	bool isHovered_;

	// スティック入力済みフラグ
	bool isStickInput_;

	// メニュー項目インデックスからUI識別IDを取得する
	int GetMenuUIId(int index) const { return config_.menuBaseUiId + index; }

	// マウスホバーによる選択更新
	void UpdateMouseSelection(UIManager& uiManager);

	// パッド左スティックによる選択更新
	void UpdateStickSelection(void);

	// カーソルUIの位置・表示状態を更新する
	void UpdateCursorUI(UIManager& uiManager) const;

	// 決定入力が行われたか判定する
	bool IsDecideTriggered(void) const;

};
