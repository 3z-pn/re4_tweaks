#pragma once
// ===================================================================
//  MZ Tweaks - Arabic UI
//  Dear ImGui does not shape Arabic or lay out right-to-left text, so:
//   1. ar::Tr()      : looks up the Arabic translation (ArabicStrings.inc)
//   2. ar::Visual()  : joins the letters (Presentation Forms-B, Lam-Alef)
//                      and reorders the line right-to-left, keeping
//                      Latin words and numbers left-to-right.
//   3. Ar*() helpers : drop-in replacements for the ImGui calls used by
//                      the config menu (right-aligned, wrapped lines).
//  To fix or add a translation, edit ArabicStrings.inc only.
// ===================================================================
#include <string>
#include <vector>

namespace ar
{
	// Arabic text (logical UTF-8) for an English UI string, or the input itself if untranslated
	const char* Tr(const char* en);

	// Logical UTF-8 -> visual UTF-8, ready for left-to-right drawing. Handles '\n'.
	std::string Visual(const std::string& logical);

	// Cached Tr() + Visual()
	const char* TrV(const char* en);

	// Label for buttons/sliders: "visual##english" so ImGui IDs never change
	const char* Label(const char* en);

	bool HasArabic(const char* s);

	// Greedy word-wrap of logical text. measure() gets a VISUAL string and returns its width.
	std::vector<std::string> WrapVisual(const std::string& logical, float width, float (*measure)(const char*));
}

#ifndef AR_NO_IMGUI
// ImGui helpers (defined in ArabicUI.cpp)
void ArText(const char* fmt, ...);
void ArTextWrapped(const char* fmt, ...);
void ArBulletText(const char* fmt, ...);
bool ArCheckbox(const char* label, bool* v);
void ArSetTooltip(const char* fmt, ...);
#endif
