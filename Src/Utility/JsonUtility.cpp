#include "pch.h"
#include "JsonUtility.h"

int JsonUtility::ToInt(const Json& json, int defaultVal)
{
	if (json.is_number())
	{
		return json.get<int>();
	}
	return defaultVal;
}

float JsonUtility::ToFloat(const Json& json, float defaultVal)
{
	if (json.is_number())
	{
		return json.get<float>();
	}
	return defaultVal;
}

VECTOR JsonUtility::ToVector(const Json& json, const VECTOR& defaultVal)
{
	if (json.is_object())
	{
		return {
			GetFloat(json, "x", defaultVal.x),
			GetFloat(json, "y", defaultVal.y),
			GetFloat(json, "z", defaultVal.z)
		};
	}
	if (json.is_array() && json.size() >= 3)
	{
		return {
			ToFloat(json[0], defaultVal.x),
			ToFloat(json[1], defaultVal.y),
			ToFloat(json[2], defaultVal.z)
		};
	}
	return defaultVal;
}

Vector2 JsonUtility::ToVector2(const Json& json, const Vector2& defaultVal)
{
	if (json.is_object())
	{
		return {
			GetInt(json, "x", defaultVal.x),
			GetInt(json, "y", defaultVal.y)
		};
	}
	if (json.is_array() && json.size() >= 2)
	{
		return {
			ToInt(json[0], defaultVal.x),
			ToInt(json[1], defaultVal.y)
		};
	}
	return defaultVal;
}

Vector2F JsonUtility::ToVector2F(const Json& json, const Vector2F& defaultVal)
{
	if (json.is_object())
	{
		return {
			GetFloat(json, "x", defaultVal.x),
			GetFloat(json, "y", defaultVal.y)
		};
	}
	if (json.is_array() && json.size() >= 2)
	{
		return {
			ToFloat(json[0], defaultVal.x),
			ToFloat(json[1], defaultVal.y)
		};
	}
	return defaultVal;
}

std::wstring JsonUtility::ToWString(const Json& json, const std::wstring& defaultVal)
{
	if (!json.is_string())
	{
		return defaultVal;
	}

	const std::string utf8 = json.get<std::string>();
	if (utf8.empty())
	{
		return L"";
	}

	int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
	if (size <= 1)
	{
		return L"";
	}

	std::wstring wstr(size - 1, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &wstr[0], size);
	return wstr;
}

int JsonUtility::GetInt(const Json& json, const std::string& key, int defaultVal)
{
	if (json.is_object() && json.contains(key))
	{
		return ToInt(json[key], defaultVal);
	}
	return defaultVal;
}

float JsonUtility::GetFloat(const Json& json, const std::string& key, float defaultVal)
{
	if (json.is_object() && json.contains(key))
	{
		return ToFloat(json[key], defaultVal);
	}
	return defaultVal;
}

VECTOR JsonUtility::GetVector(const Json& json, const std::string& key, const VECTOR& defaultVal)
{
	if (json.is_object() && json.contains(key))
	{
		return ToVector(json[key], defaultVal);
	}
	return defaultVal;
}

Vector2 JsonUtility::GetVector2(const Json& json, const std::string& key, const Vector2& defaultVal)
{
	if (json.is_object() && json.contains(key))
	{
		return ToVector2(json[key], defaultVal);
	}
	return defaultVal;
}

Vector2F JsonUtility::GetVector2F(const Json& json, const std::string& key, const Vector2F& defaultVal)
{
	if (json.is_object() && json.contains(key))
	{
		return ToVector2F(json[key], defaultVal);
	}
	return defaultVal;
}

std::wstring JsonUtility::GetWString(const Json& json, const std::string& key, const std::wstring& defaultVal)
{
	if (json.is_object() && json.contains(key))
	{
		return ToWString(json[key], defaultVal);
	}
	return defaultVal;
}

JsonUtility::Json JsonUtility::ToJson(int value)
{
	return Json(value);
}

JsonUtility::Json JsonUtility::ToJson(float value)
{
	return Json(value);
}

JsonUtility::Json JsonUtility::ToJson(const VECTOR& value)
{
	return Json{
		{ "x", value.x },
		{ "y", value.y },
		{ "z", value.z }
	};
}

JsonUtility::Json JsonUtility::ToJson(const Vector2& value)
{
	return Json{
		{ "x", value.x },
		{ "y", value.y }
	};
}

JsonUtility::Json JsonUtility::ToJson(const Vector2F& value)
{
	return Json{
		{ "x", value.x },
		{ "y", value.y }
	};
}

JsonUtility::Json JsonUtility::ToJson(const std::wstring& value)
{
	if (value.empty())
	{
		return Json("");
	}

	int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
	if (size <= 1)
	{
		return Json("");
	}

	std::string utf8(size - 1, '\0');
	WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, &utf8[0], size, nullptr, nullptr);
	return Json(utf8);
}
