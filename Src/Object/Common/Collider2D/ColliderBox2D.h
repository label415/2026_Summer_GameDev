#pragma once
#include <DxLib.h>
#include "../../../Template/Vector2Template.h"
#include "ColliderBase2D.h"

class Transform;

class ColliderBox2D : public ColliderBase2D
{
public:

	// コンストラクタ
	ColliderBox2D(
		TAG tag, const Vector2F& pos,
		const Vector2F& size);

	// デストラクタ
	~ColliderBox2D(void)override = default;

	// 座標・サイズ設定
	void SetPos(const Vector2F& pos) { boxPos_ = pos; }
	void SetSize(const Vector2F& size) { boxSize_ = size; }
	const Vector2F& GetPos(void) const { return boxPos_; }
	const Vector2F& GetSize(void) const { return boxSize_; }

	// 境界座標の取得
	float Left(void)   const { return boxPos_.x; }
	float Right(void)  const { return boxPos_.x + boxSize_.x; }
	float Top(void)    const { return boxPos_.y; }
	float Bottom(void) const { return boxPos_.y + boxSize_.y; }

	// 点が含まれているか判定
	bool Contains(const Vector2F& pos) const override
	{
		return (pos.x >= boxPos_.x && pos.x <= Right() && pos.y >= boxPos_.y && pos.y <= Bottom());
	}

	// 当たり判定縦方向の指定比率Y座標を取得
	float GetRatioY(float ratio) const override
	{
		return boxPos_.y + (boxSize_.y * ratio);
	}

protected:

	// デバッグ用描画
	void DrawDebug(int color)override;

private:

	// ボックスの上下の座標
	Vector2F boxPos_;

	// ボックスの幅と高さ
	Vector2F boxSize_;

};
