#pragma once
#include <Windows.h>
#include <string>
#include <vector>
#include <stdexcept>
#include <cwctype>
#include <nlohmann/json.hpp>
#include <wil/registry.h>

namespace OpenGlass::UxMitigation
{
	enum Flags : DWORD
	{
		RestrictAccentOverride = 1u << 0
	};
	inline constexpr DWORD DefaultFlags = RestrictAccentOverride;
	// Set a nonzero value on the application's HWND before its Accent request.
	// Property changes alone do not notify DWM; eligibility changes on the next Accent update.
	inline constexpr PCWSTR NoAccentOverrideProperty = L"OpenGlass.NoAccentOverride";
	inline constexpr PCWSTR RulesValueName = L"AccentOverrideRules";

	enum class Mode : DWORD
	{
		OnlyMatching,
		ExceptMatching,
		NoFiltering
	};
	struct Rule
	{
		std::wstring windowClass;
		std::wstring property;
		bool operator==(const Rule&) const = default;
	};
	struct Policy
	{
		Mode mode{ Mode::OnlyMatching };
		std::vector<Rule> rules;
		bool operator==(const Policy&) const = default;
	};

	inline Policy DefaultPolicy(DWORD flags = DefaultFlags)
	{
		return { flags & RestrictAccentOverride ? Mode::OnlyMatching : Mode::NoFiltering,
			{ { L"Shell_TrayWnd", {} }, { L"Shell_SecondaryTrayWnd", {} },
			  { L"SIBJumpView", {} }, { L"TaskListThumbnailWnd", {} },
			  { L"NotifyIconOverflowWindow", {} }, { L"DV2ControlHost", L"StartMenuTag" } } };
	}

	inline std::string ToUtf8(const std::wstring& value)
	{
		if (value.empty()) return {};
		const auto size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
		if (!size) throw std::invalid_argument("Invalid Unicode rule text");
		std::string result(size, '\0');
		WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), result.data(), size, nullptr, nullptr);
		return result;
	}
	inline std::wstring FromUtf8(const std::string& value)
	{
		if (value.empty()) return {};
		const auto size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0);
		if (!size) throw std::invalid_argument("Invalid Unicode rule text");
		std::wstring result(size, L'\0');
		MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), result.data(), size);
		return result;
	}
	inline Policy Parse(const std::wstring& text)
	{
		const auto value = nlohmann::json::parse(text);
		const auto& mode = value.at("mode");
		if (!mode.is_number_integer() || mode < 0 || mode > 2 || !value.at("rules").is_array())
		{
			throw std::invalid_argument("Invalid Accent rule policy");
		}
		Policy result{ static_cast<Mode>(mode.get<DWORD>()), {} };
		for (const auto& entry : value.at("rules"))
		{
			Rule rule{ FromUtf8(entry.at("class").get<std::string>()), FromUtf8(entry.at("property").get<std::string>()) };
			if (rule.windowClass.empty() || rule.windowClass.size() > 255 ||
				rule.windowClass.find(L'\0') != std::wstring::npos || rule.property.find(L'\0') != std::wstring::npos)
			{
				throw std::invalid_argument("Invalid Accent rule class or property");
			}
			result.rules.push_back(std::move(rule));
		}
		return result;
	}
	inline std::wstring Serialize(const Policy& policy)
	{
		nlohmann::json value{ { "mode", static_cast<DWORD>(policy.mode) }, { "rules", nlohmann::json::array() } };
		for (const auto& rule : policy.rules)
		{
			value["rules"].push_back({ { "class", ToUtf8(rule.windowClass) }, { "property", ToUtf8(rule.property) } });
		}
		return FromUtf8(value.dump());
	}
	inline Policy LoadPolicy(HKEY user, HKEY machine, DWORD legacyFlags)
	{
		for (const auto key : { user, machine })
		{
			wil::unique_cotaskmem_string text;
			if (!key || FAILED(wil::reg::get_value_string_nothrow(key, RulesValueName, text))) continue;
			try
			{
				return Parse(text.get());
			}
			catch (const std::exception&)
			{
				// Registry configuration is the format boundary; malformed policies
				// are unavailable, just like a setting with the wrong registry type.
				LOG_HR_MSG(E_INVALIDARG, "Invalid AccentOverrideRules policy");
			}
		}
		return DefaultPolicy(legacyFlags);
	}

	// Whole-class glob matching: '*' consumes any sequence, '?' one character.
	inline bool MatchesClass(PCWSTR name, PCWSTR pattern) noexcept
	{
		PCWSTR star = nullptr;
		PCWSTR retry = nullptr;
		while (*name)
		{
			if (*pattern == L'*')
			{
				star = pattern++;
				retry = name;
			}
			else if (*pattern == L'?' || std::towlower(*pattern) == std::towlower(*name))
			{
				++pattern;
				++name;
			}
			else if (star)
			{
				pattern = star + 1;
				name = ++retry;
			}
			else return false;
		}
		while (*pattern == L'*') ++pattern;
		return !*pattern;
	}

	inline bool AllowsAccentOverride(HWND window, const Policy& policy)
	{
		if (GetPropW(window, NoAccentOverrideProperty)) return false;
		if (policy.mode == Mode::NoFiltering) return true;
		WCHAR windowClass[256]{};
		GetClassNameW(window, windowClass, ARRAYSIZE(windowClass));
		bool matched = false;
		for (const auto& rule : policy.rules)
		{
			if (MatchesClass(windowClass, rule.windowClass.c_str()) &&
				(rule.property.empty() || GetPropW(window, rule.property.c_str())))
			{
				matched = true;
				break;
			}
		}
		return policy.mode == Mode::OnlyMatching ? matched : !matched;
	}

	inline bool AllowsAccentOverride(HWND window, DWORD flags)
	{
		return AllowsAccentOverride(window, DefaultPolicy(flags));
	}
}
