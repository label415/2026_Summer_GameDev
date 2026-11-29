#pragma once
#include <vector>
#include <chrono>
#include <DxLib.h>
#include "../Template/Vector2Template.h"

class FpsController
{
public:

	// コンストラクタ
	FpsController(int fixedFps);

	// デストラクタ
	~FpsController(void) = default;

	// 1フレームごとのFPS制御
	void Wait(void);

	// 画面にFPSを表示
	void Draw(void);

	// 現在のFPSを取得
	float GetFPS(void) const { return fps_; }

private:

	// 時間経過割合
	static constexpr float  WAIT_MILLI = 1000.0f;

	// 最大FPS
	static constexpr int MAX_FPS = 1200;

	// 平均FPS計算に使用するフレーム数
	static constexpr int AVG_FPS_COUNT = 60;

	// 平均FPSの描画色
	static constexpr unsigned int COLOR = 0xffffff;

	// 平均FPSの描画位置
	static constexpr Vector2 POS = { 20, 20 };

	// 指定された固定フレームレート
	const int fixedFps_;

	// 1フレームの理想時間
	const double idealFrameTime_;

	// 計測用FPS
	float fps_;

	// 平均FPS計測用
	std::vector<double> timeList_;

	// 前フレームの時間
	std::chrono::high_resolution_clock::time_point prevTime_;

};