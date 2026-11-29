#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/SoundManager.h"
#include "SceneBase.h"

SceneBase::SceneBase(void) 
	: resMng_(ResourceManager::GetInstance())
	, scnMng_(SceneManager::GetInstance())
	, sndMng_(SoundManager::GetInstance())
{
}