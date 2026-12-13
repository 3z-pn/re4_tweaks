#pragma once
// ===================================================================
//  MZ Tweaks - theme
//  Every colour of the config menu lives here. Edit and rebuild.
//  Values are R, G, B, A (0-255).
// ===================================================================
#include "imgui.h"

#define MZ_TITLE "MZ Tweaks"

namespace mz
{
	inline ImColor rgb(int r, int g, int b, int a = 255) { return ImColor(r, g, b, a); }

	// Backgrounds
	inline ImColor SideBg()     { return rgb(16, 18, 13, 245); }   // left sidebar
	inline ImColor PanelBg()    { return rgb(24, 27, 20, 250); }   // right side
	inline ImColor FrameBg()    { return rgb(38, 43, 30); }        // checkboxes, sliders, search box
	inline ImColor ItemBg()     { return rgb(30, 34, 24, 200); }   // option cards

	// Accents
	inline ImColor Gold()       { return rgb(201, 162, 74); }      // main accent
	inline ImColor GoldBright() { return rgb(232, 196, 110); }
	inline ImColor Olive()      { return rgb(78, 88, 44); }        // selected tab
	inline ImColor OliveHover() { return rgb(98, 110, 56); }

	// Text
	inline ImColor Text()       { return rgb(226, 221, 200); }
	inline ImColor TextDim()    { return rgb(226, 221, 200, 80); }

	// Style
	constexpr float WindowRounding = 8.0f;
	constexpr float FrameRounding  = 4.0f;
	constexpr float ChildRounding  = 6.0f;
}
