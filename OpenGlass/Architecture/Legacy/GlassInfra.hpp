#pragma once
#include "framework.hpp"
#include "cpprt.hpp"
#include "GlassEngine.hpp"

namespace OpenGlass::GlassInfra
{
	void RedrawTopLevelWindow(uDWM::CTopLevelWindow* window, bool deepRedraw, bool notifySizeChange);
	void Update(GlassEngine::UpdateType type);
	void Startup();
	void Shutdown();
	void Cleanup();

	bool IsDrawGeometryCommand(UINT commandType, const DWM::span<const BYTE>* resources) noexcept;

	inline const uDWM::CTopLevelWindow* g_window{ nullptr };
	inline RECT g_roundedBounds{};
	inline int g_diameter{ 0 };
	inline std::optional<bool> g_redirectFirstCreateRectRgnCall{};
	inline wil::unique_hrgn g_combinedRgn{};

	class AlphaChannelReinterpreter
	{
		std::bitset<16> m_flag{};
	public:
		bool GetIsValid() const
		{
			return m_flag.test(0);
		}
		bool GetIsActive() const
		{
			return m_flag.test(1);
		}
		bool GetIsMaximized() const
		{
			return m_flag.test(2);
		}
		bool GetIsAccent() const { return m_flag.test(3); }
		bool GetIsAcrylic() const { return m_flag.test(4); }
		BYTE GetTintAlpha() const { return static_cast<BYTE>((m_flag.to_ulong() >> 5) & 0xFF); }
		void SetAccent(bool acrylic, BYTE tintAlpha)
		{
			m_flag.set(3);
			m_flag.set(4, acrylic);
			m_flag = (m_flag.to_ulong() & ~(0xFFu << 5)) | (static_cast<unsigned>(tintAlpha) << 5);
		}
		void SetIsActive(bool value)
		{
			m_flag.set(1, value);
		}
		void SetIsMaximized(bool value)
		{
			m_flag.set(2, value);
		}

		float ToFloat() const
		{
			const auto value = ((m_flag.to_ulong() << 8) | 0x3F000001);
			return *reinterpret_cast<float const*>(&value);
		}
		AlphaChannelReinterpreter(float value)
		{
			if ((*reinterpret_cast<DWORD const*>(&value) & 0xFF0000FF) == 0x3F000001)
			{
				m_flag = (*reinterpret_cast<DWORD const*>(&value) & 0x00FFFF00) >> 8;
				m_flag.set(0);
			}
		}
		AlphaChannelReinterpreter(
			bool active,
			bool maximized
		)
		{
			SetIsActive(active);
			SetIsMaximized(maximized);
		}
	};
}
