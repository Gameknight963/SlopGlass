#pragma once
#include "BlurSettings.hpp"
#include <cstdint>
#include <limits>

namespace OpenGlass::AccentSettings
{
	inline constexpr std::uint32_t Blur = 1;
	inline constexpr std::uint32_t Acrylic = 2;
	inline constexpr std::uint32_t DefaultEffects = Blur;
	inline constexpr std::uint32_t UseGlassBlur = std::numeric_limits<std::uint32_t>::max();
	inline constexpr std::uint32_t SettingsTint = 0;
	inline constexpr std::uint32_t ApplicationTint = 1;

	[[nodiscard]] constexpr bool Overrides(std::uint32_t effects, int state) noexcept
	{
		return (state == 3 && (effects & Blur)) || (state == 4 && (effects & Acrylic));
	}
	[[nodiscard]] constexpr float ResolveBlurAmount(bool acrylic, float glassAmount,
		std::uint32_t blurDeviation, std::uint32_t acrylicDeviation) noexcept
	{
		const auto deviation = acrylic ? acrylicDeviation : blurDeviation;
		return deviation == UseGlassBlur ? glassAmount : BlurSettings::DecodeBlurAmount(deviation);
	}
}
