#pragma once
#include "../Libs/nlohmann/json.hpp"
#include "../Template/Vector2Template.h"

class JsonUtility
{
public:

	using Json = nlohmann::json;

	// JSON値から各型への変換
	static int ToInt(const Json& json, int defaultVal = 0);
	static float ToFloat(const Json& json, float defaultVal = 0.0f);
	static VECTOR ToVector(const Json& json, const VECTOR& defaultVal = { 0.0f, 0.0f, 0.0f });
	static Vector2 ToVector2(const Json& json, const Vector2& defaultVal = { 0, 0 });
	static Vector2F ToVector2F(const Json& json, const Vector2F& defaultVal = { 0.0f, 0.0f });
	static std::wstring ToWString(const Json& json, const std::wstring& defaultVal = L"");

	// キー指定でJSONオブジェクトから各型を取得
	static int GetInt(const Json& json, const std::string& key, int defaultVal = 0);
	static float GetFloat(const Json& json, const std::string& key, float defaultVal = 0.0f);
	static VECTOR GetVector(const Json& json, const std::string& key, const VECTOR& defaultVal = { 0.0f, 0.0f, 0.0f });
	static Vector2 GetVector2(const Json& json, const std::string& key, const Vector2& defaultVal = { 0, 0 });
	static Vector2F GetVector2F(const Json& json, const std::string& key, const Vector2F& defaultVal = { 0.0f, 0.0f });
	static std::wstring GetWString(const Json& json, const std::string& key, const std::wstring& defaultVal = L"");

	// 各型からJSON値への変換
	static Json ToJson(int value);
	static Json ToJson(float value);
	static Json ToJson(const VECTOR& value);
	static Json ToJson(const Vector2& value);
	static Json ToJson(const Vector2F& value);
	static Json ToJson(const std::wstring& value);

};
