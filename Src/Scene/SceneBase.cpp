#include "pch.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SceneManager.h"
#include "SceneBase.h"

SceneBase::SceneBase(void)
	: resMng_(ResourceManager::GetInstance())
	, scnMng_(SceneManager::GetInstance())
{
}
