#pragma once
#include <vector>
#include "../../Object/Actor/Character/Enemy/EnemyBase.h"

class EnemyBase;
class ColliderBase;

class EnemyManager
{
public:

	// コンストラクタ
	EnemyManager(void) = default;

	// デストラクタ
	~EnemyManager(void) = default;

	// 読み込み
	void Load(void);

	// 読み込み後の初期化
	void LoadEnd(void);

	// 更新
	void Update(void);

	// 描画
	void Draw(void);

	// 解放
	void Release(void);

	// エネミー
	const std::vector<std::shared_ptr<EnemyBase>>& GetEnemies(void) const { return enemies_; }

	// CSVから敵情報の読取を行う
	void LoadCsvData(void);

	// エネミー生成
	void Create(const EnemyBase::EnemyData& data);

private:

	// エネミー
	std::vector<std::shared_ptr<EnemyBase>> enemies_;

};

