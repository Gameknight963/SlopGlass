#include "pch.h"
#include "TestHarness.hpp"
#include "UxMitigation.hpp"
#include <wil/resource.h>

namespace OpenGlassTests
{
	void TestAccentRules()
	{
		using namespace OpenGlass::UxMitigation;
		Check(MatchesClass(L"Chrome_WidgetWin_123", L"chrome_*_1??"));
		Check(MatchesClass(L"Popup", L"*up"));
		Check(MatchesClass(L"Popup", L"P**p"));
		Check(MatchesClass(L"Popup", L"Popup*"));
		Check(!MatchesClass(L"Popup", L"Popup?"));
		Check(!MatchesClass(L"Popup", L"Pop"));
		Check(!MatchesClass(L"Popup", L"*up?"));
		Check(MatchesClass(L"", L"*"));
		const auto instance = GetModuleHandleW(nullptr);
		WNDCLASSW wc{};
		wc.hInstance = instance;
		wc.lpfnWndProc = DefWindowProcW;
		wc.lpszClassName = L"OpenGlassTests.RulePopup42";
		Check(RegisterClassW(&wc) != 0);
		const auto cleanupClass = wil::scope_exit([&] { UnregisterClassW(wc.lpszClassName, instance); });
		const auto window = CreateWindowExW(0, wc.lpszClassName, L"", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, instance, nullptr);
		Check(window != nullptr);
		const auto cleanupWindow = wil::scope_exit([&] { DestroyWindow(window); });
		Policy policy{ Mode::OnlyMatching, { { L"OpenGlassTests.RulePopup??", L"ExactTag" } } };
		Check(!AllowsAccentOverride(window, policy));
		Check(SetPropW(window, L"ExactTag", reinterpret_cast<HANDLE>(1)) != FALSE);
		Check(AllowsAccentOverride(window, policy));
		policy.rules.front().property = L"Exact*";
		Check(!AllowsAccentOverride(window, policy));
		policy.rules.front().property.clear();
		Check(AllowsAccentOverride(window, policy));
		policy.mode = Mode::ExceptMatching;
		Check(!AllowsAccentOverride(window, policy));
		policy.rules.clear();
		Check(AllowsAccentOverride(window, policy));
		policy.mode = Mode::OnlyMatching;
		Check(!AllowsAccentOverride(window, policy));
		policy.mode = Mode::NoFiltering;
		Check(AllowsAccentOverride(window, policy));
		Check(SetPropW(window, NoAccentOverrideProperty, reinterpret_cast<HANDLE>(1)) != FALSE);
		Check(!AllowsAccentOverride(window, policy));
		RemovePropW(window, NoAccentOverrideProperty);
		RemovePropW(window, L"ExactTag");
		policy = { Mode::ExceptMatching, { { L"Popup*", L"Marker" }, { L"\u7a97\u53e3?", {} } } };
		Check(Parse(Serialize(policy)) == policy);
		for (const auto text : { L"{}", L"{\"mode\":3,\"rules\":[]}", L"{\"mode\":0,\"rules\":[{\"class\":\"\",\"property\":\"\"}]}" })
		{
			bool rejected = false;
			try { (void)Parse(text); }
			catch (const std::exception&) { rejected = true; }
			Check(rejected);
		}
	}

	void TestAccentWhitelist()
	{
		using namespace OpenGlass::UxMitigation;
		Check(DefaultFlags == RestrictAccentOverride);
		struct Case { PCWSTR name; bool allowed; };
		constexpr Case cases[]
		{
			{ L"Shell_TrayWnd", true },
			{ L"Shell_SecondaryTrayWnd", true },
			{ L"SIBJumpView", true },
			{ L"TaskListThumbnailWnd", true },
			{ L"NotifyIconOverflowWindow", true },
			{ L"DV2ControlHost", false },
			{ L"OpenGlassTests.AccentPopup", false },
			{ L"Shell_TrayWnd.Other", false }
		};
		for (const auto& item : cases)
		{
			const auto name = item.name;
			WNDCLASSW windowClass{};
			windowClass.hInstance = GetModuleHandleW(nullptr);
			windowClass.lpfnWndProc = DefWindowProcW;
			windowClass.lpszClassName = name;
			const auto atom = RegisterClassW(&windowClass);
			Check(atom != 0);
			if (!atom) continue;
			const auto cleanupClass = wil::scope_exit([&] { UnregisterClassW(name, windowClass.hInstance); });
			const auto window = CreateWindowExW(0, name, L"", WS_POPUP, 0, 0, 100, 100, nullptr, nullptr, windowClass.hInstance, nullptr);
			Check(window != nullptr);
			if (!window) continue;
			const auto cleanupWindow = wil::scope_exit([&] { DestroyWindow(window); });
			Check(AllowsAccentOverride(window, 0));
			Check(AllowsAccentOverride(window, 0x80000000));
			Check(AllowsAccentOverride(window, DefaultFlags) == item.allowed);
			Check(AllowsAccentOverride(window, DefaultFlags | 0x80000000) == item.allowed);
			Check(SetPropW(window, L"StartMenuTag", reinterpret_cast<HANDLE>(1)) != FALSE);
			Check(AllowsAccentOverride(window, DefaultFlags) == (item.allowed || _wcsicmp(name, L"DV2ControlHost") == 0));
			Check(SetPropW(window, NoAccentOverrideProperty, reinterpret_cast<HANDLE>(1)) != FALSE);
			Check(!AllowsAccentOverride(window, DefaultFlags | 0x80000000));
			Check(!AllowsAccentOverride(window, 0));
			RemovePropW(window, NoAccentOverrideProperty);
			Check(AllowsAccentOverride(window, DefaultFlags) == (item.allowed || _wcsicmp(name, L"DV2ControlHost") == 0));
			RemovePropW(window, L"StartMenuTag");
			Check(AllowsAccentOverride(window, DefaultFlags) == item.allowed);
			Check(SetPropW(window, NoAccentOverrideProperty, reinterpret_cast<HANDLE>(1)) != FALSE);
			Check(!AllowsAccentOverride(window, DefaultFlags));
			Check(!AllowsAccentOverride(window, 0));
			RemovePropW(window, NoAccentOverrideProperty);
			Check(AllowsAccentOverride(window, DefaultFlags) == item.allowed);
			Check(AllowsAccentOverride(window, 0));
		}
		Check(!AllowsAccentOverride(nullptr, DefaultFlags));
	}
}
