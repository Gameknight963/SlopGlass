#include "pch.h"
#include "TestHarness.hpp"
#include "AccentSettings.hpp"

namespace OpenGlassTests
{
	void TestAccentSettings()
	{
		using namespace OpenGlass::AccentSettings;
		Check(Overrides(DefaultEffects, 3));
		Check(!Overrides(DefaultEffects, 4));
		Check(Overrides(Acrylic, 4) && !Overrides(Acrylic, 3));
		Check(Overrides(Blur | Acrylic, 3) && Overrides(Blur | Acrylic, 4));
		Check(!Overrides(0, 3) && !Overrides(0, 4));
		Check(!Overrides(Blur | Acrylic, 1) && !Overrides(Blur | Acrylic, 2));
		Check(ResolveBlurAmount(false, 9.f, UseGlassBlur, 100) == 9.f);
		Check(ResolveBlurAmount(true, 9.f, UseGlassBlur, 100) == 30.f);
		Check(ResolveBlurAmount(false, 9.f, 0, UseGlassBlur) == 0.f);
		Check(ResolveBlurAmount(true, 9.f, 0, UseGlassBlur) == 9.f);
	}
}
