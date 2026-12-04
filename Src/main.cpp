#include <DxLib.h>
#include "Application.h"

// WinMain関数
//---------------------------------
int WINAPI WinMain(
	_In_ HINSTANCE, _In_opt_ HINSTANCE,
	_In_ LPSTR, _In_ int)
{
	// メモリリークを検出
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	// インスタンスの生成
	Application::CreateInstance();

	// インスタンスの取得
	Application& instance = Application::GetInstance();

	// 初期化
	if (!instance.Init())
	{
		// 初期化失敗
		return -1;
	}

	// 実行
	instance.Run();

	// リソースの破棄
	if (!instance.Release())
	{
		// リソースの破棄失敗
		return -1;
	}

	// インスタンスの破棄
	instance.Destroy();

	return 0;
}
