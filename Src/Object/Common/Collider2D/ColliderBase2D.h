#pragma once
#include <DxLib.h>
#include "../../../Template/Vector2Template.h"
#include "../../../Utility/AsoUtility.h"

class ColliderBase2D
{
public:

	// 形状
	enum class SHAPE
	{
		NONE,
		LINE,
		BOX
	};

	// 衝突種別
	enum class TAG
	{
		UI
	};

	// コンストラクタ
	ColliderBase2D(SHAPE shape, TAG tag);

	// デストラクタ
	virtual ~ColliderBase2D(void) = default;

	// 描画
	void Draw(void);

	// 形状
	SHAPE GetShape(void) const { return shape_; }

	// 衝突種別
	TAG GetTag(void) const { return tag_; }

	// 有効フラグ設定・取得
	void SetValid(bool isValid) { isValid_ = isValid; }
	bool GetIsValid(void) const { return isValid_; }

	// 指定座標が当たり判定内に含まれるか
	virtual bool Contains(const Vector2F&) const { return false; }

	// 当たり判定縦方向の中間Y座標を取得
	virtual float GetRatioY(float) const { return 0.0f; }

protected:

	// デバッグ表示の色
	static constexpr int COLOR_VALID = 0xff0000;
	static constexpr int COLOR_INVALID = 0xaaaaaa;

	// 形状
	SHAPE shape_;

	// 衝突種別
	TAG tag_;

	// 有効フラグ
	bool isValid_;

	// デバッグ用描画
	virtual void DrawDebug(int color) = 0;

};
