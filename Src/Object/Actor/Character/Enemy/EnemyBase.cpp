#include "../../../../Utility/AsoUtility.h"
#include "EnemyBase.h"

EnemyBase::EnemyBase(const EnemyBase::EnemyData& data)
	: CharacterBase()
	, type_(data.type)
	, defaultPos_(data.defaultPos)
	, moveRadius_(data.moveRadius)
	, deathAnimationTime_(0.0f)
{
	// 初期座標の設定
	transform_.pos = defaultPos_;
}

void EnemyBase::ChangeState(int state)
{
	stateBase_ = state;
	// 各状態遷移の初期処理
	stateChanges_[stateBase_]();
}

bool EnemyBase::InMovableRange(void) const
{
	// 初期位置からの距離
	float dis = static_cast<float>(
		AsoUtility::SqrMagnitude(defaultPos_, transform_.pos));

	// 指定距離判定
	return dis < moveRadius_ * moveRadius_;
}

void EnemyBase::Draw(void)
{
	// 基底クラスのモデル・武器描画を実行
	CharacterBase::Draw();
}
