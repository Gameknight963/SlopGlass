#include "pch.h"
#include "TestHarness.hpp"
#include "../OpenGlassGUI/SettingsCatalog.hpp"

using namespace OpenGlass;

namespace OpenGlassTests
{
	void TestSettingsCatalog()
	{
		std::vector<std::wstring_view> names;

		for (std::size_t index = 0; index < Settings::Catalog.size(); ++index)
		{
			const auto& spec = Settings::Catalog[index];
			Check(static_cast<std::size_t>(spec.id) == index);
			Check(!spec.name.empty());
			Check(spec.introducedIn > 0 && spec.introducedIn <= Settings::CatalogVersion);
			Check(std::find(names.begin(), names.end(), spec.name) == names.end());
			names.push_back(spec.name);
			Check(Settings::Find(spec.name) == &spec);
		}
		Check(Settings::PresetPackSettingCount(1) == Settings::PresetPackSettingCount(2) + 5);
		Check(Settings::PresetPackSettingCount(2) + 1 == Settings::PresetPackSettingCount(3));
		Check(!Settings::IsPresetPackSetting(Settings::Get(Settings::Id::EnableUxMitigation), 2));
		Check(Settings::PresetPackSettingCount(3) + 3 == Settings::PresetPackSettingCount(4));
		Check(Settings::PresetPackSettingCount(4) + 1 == Settings::PresetPackSettingCount(5));
		Check(Settings::PresetPackSettingCount(5) + 5 == Settings::PresetPackSettingCount());
		for (const auto id : { Settings::Id::AccentOverrideEffects, Settings::Id::AccentBlurDeviation,
			Settings::Id::AccentAcrylicBlurDeviation, Settings::Id::AccentTintSource, Settings::Id::AccentUseTintStrength })
		{
			Check(!Settings::IsPresetPackSetting(Settings::Get(id), 5));
			Check(Settings::Get(id).impact == Settings::UpdateType::Backdrop);
		}
		Check(!Settings::IsPresetPackSetting(Settings::Get(Settings::Id::AccentOverrideRules), 4));
		Check(Settings::Get(Settings::Id::AccentOverrideRules).assetRole == Settings::AssetRole::None);
		for (const auto id : { Settings::Id::HighlightStyle, Settings::Id::LeftHighlightCornerId, Settings::Id::SideHighlightId })
		{
			Check(!Settings::IsPresetPackSetting(Settings::Get(id), 3));
			Check(Settings::IsPresetPackSetting(Settings::Get(id), 4));
			Check(Settings::Get(id).impact == Settings::UpdateType::Theme);
		}
		Check(Settings::Get(Settings::Id::EnableUxMitigation).impact == Settings::UpdateType::Backdrop);
		Check(Settings::Get(Settings::Id::GlassOverrideAccent).impact == Settings::UpdateType::Backdrop);
		Check(Settings::Get(Settings::Id::GlassSafetyZoneMode).impact == Settings::UpdateType::Backdrop);
		Check(Settings::Get(Settings::Id::UseDirect3DRendering).impact == Settings::UpdateType::Backdrop);
		Check(!Settings::Get(Settings::Id::MinMaxButtonGlowId).includeInPresetPacks);
		Check(!Settings::Get(Settings::Id::CloseButtonGlowId).includeInPresetPacks);
		Check(!Settings::Get(Settings::Id::ToolCloseButtonGlowId).includeInPresetPacks);
		Check(!Settings::IsPresetPackSetting(Settings::Get(Settings::Id::EnableTransparency)));
		Check(Settings::PresetPackSettingCount() + 11 == Settings::Catalog.size());
		Check(Settings::Find(L"NotAnOpenGlassSetting") == nullptr);
	}
}
