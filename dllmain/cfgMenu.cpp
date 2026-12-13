#include <iostream>
#include "dllmain.h"
#include "MZTheme.h"
#include "ArabicUI.h"
#include "Patches.h"
#include "Settings.h"
#include "imgui.h"
#include "imgui\misc\cpp\imgui_stdlib.h"
#include "input.hpp"
#include "ConsoleWnd.h"
#include <FAhashes.h>
#include "Utils.h"
#include "UI_DebugWindows.h"
#include "UI_Utility.h"
#include "Trainer.h"
#include "AudioTweaks.h"
#include "HUDTweaks.h"

bool bCfgMenuOpen = false;
bool NeedsToRestart = false;
bool bWaitingForHotkey = false;
bool bPauseGameWhileInCfgMenu = true;

int iGCBlurMode = 0;

float fLaserColorPicker[3]{ 0.0f, 0.0f, 0.0f };

ImVec2 PrevRightColumnPos;
ImVec2 PrevLeftColumnPos;

int MenuTipTimer = 500; // cfgMenu tooltip timer

std::string cfgMenuTitle = MZ_TITLE;

std::vector<uint32_t> cfgMenuCombo;

void PauseGame(bool setPaused)
{
	static bool stopFlagsBackedUp = false;
	static int stopFlagsBackup = -1;

	// Disable pausing when not needed or when pausing would casue issues
	bool disable =
		!PlayerPtr() ||
		SubScreenWk->open_flag_2C != 0 ||
		OptionOpenFlag() ||
		GlobalPtr()->playerHpCur_4FB4 == 0 ||
		GlobalPtr()->subHpCur_4FB8 == 0 ||
		EvtMgr->IsAliveEvt(EvtMgr->NowExeEvtName_1C, 0, AliveEvtType::AliveEvtTypeNormal);

	if (disable)
		return;

	if (setPaused && !stopFlagsBackedUp)
	{
		stopFlagsBackup = GlobalPtr()->flags_STOP_0_170[0];
		stopFlagsBackedUp = true;
		GlobalPtr()->flags_STOP_0_170[0] = 0xBFFFFF3F; // Same flags the game sets during its pause screen minus SPF_ID_SYSTEM 
	}
	else if (!setPaused && stopFlagsBackedUp)
	{
		GlobalPtr()->flags_STOP_0_170[0] = stopFlagsBackup;
		stopFlagsBackedUp = false;
	}
}

bool ParseConfigMenuKeyCombo(std::string_view in_combo)
{
	if (in_combo.empty())
		return false;

	cfgMenuCombo.clear();
	cfgMenuCombo = re4t::cfg->ParseKeyCombo(in_combo);

	pInput->register_hotkey({ []() {
		bCfgMenuOpen = !bCfgMenuOpen;

		// Pause game while cfgMenu is open
		PauseGame(bCfgMenuOpen && bPauseGameWhileInCfgMenu);
	}, &cfgMenuCombo });

	return cfgMenuCombo.size() > 0;
}

void cfgMenuRender()
{
	// Min/Max window sizes
	const float min_x = 940.0f * esHook._cur_monitor_dpi;
	const float min_y = 640.0f * esHook._cur_monitor_dpi;

	const float max_x = 1920.0f * esHook._cur_monitor_dpi;
	const float max_y = 1080.0f * esHook._cur_monitor_dpi;

	ImGui::SetNextWindowSizeConstraints(ImVec2(min_x, min_y), ImVec2(max_x, max_y));

	ImGui::Begin("cfgMenu", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoTitleBar);
	{
		auto pos = ImGui::GetWindowPos();
		auto draw = ImGui::GetWindowDrawList();

		float leftside_size_x = 200; // Base
		leftside_size_x *= esHook._cur_monitor_dpi;

		float topright_size_y = 71; // Base
		topright_size_y *= re4t::cfg->fFontSizeScale;
		topright_size_y *= esHook._cur_monitor_dpi;

		// Left side BG
		draw->AddRectFilled(ImVec2(pos.x + 0, pos.y + 0), ImVec2(pos.x + leftside_size_x + 1, pos.y + ImGui::GetWindowHeight()), ImGui::GetColorU32(ImGuiCol_WindowBg), 10.f, 5);

		// Right side BG
		draw->AddRectFilled(ImVec2(pos.x + leftside_size_x, pos.y + 0), ImVec2(pos.x + ImGui::GetWindowWidth(), pos.y + ImGui::GetWindowHeight()), ImGui::GetColorU32(ImGuiCol_ChildBg), 8.f, 10);

		// Top right separator
		draw->AddLine(ImVec2(pos.x + leftside_size_x + 10, round(pos.y + topright_size_y)), ImVec2(pos.x + ImGui::GetItemRectSize().x - 15, round(pos.y + topright_size_y)), mz::Gold());

		// Setup tab buttons
		{
			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			ImGui::BeginChild("left side", ImVec2(leftside_size_x, 0));
			ImGui::PopStyleColor();

			ImColor icn_color = mz::Gold();

			ImColor active = mz::Olive();
			ImColor inactive = ImColor(0, 0, 0, 0);

			ImVec2 btn_size = ImVec2(leftside_size_x - 28, 31 * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);

			// ImGui font size
			ImGui::SetCursorPos(ImVec2(12, 0));

			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.51f, 0.00f, 0.14f, 0.00f));
			if (ImGui::Button("-"))
			{
				if (re4t::cfg->fFontSizeScale > 1.0f)
				{
					re4t::cfg->fFontSizeScale -= 0.05f;

					bRebuildFont = true;
					re4t::cfg->HasUnsavedChanges = true;
				}
			}

			ImGui::SameLine();

			if (ImGui::Button("+"))
			{
				if (re4t::cfg->fFontSizeScale < 1.20f)
				{
					re4t::cfg->fFontSizeScale += 0.05f;
					bRebuildFont = true;
					re4t::cfg->HasUnsavedChanges = true;
				}
			}

			ImGui::PopStyleColor();
			ImGui::SameLine();
			ArText("Font Size");

			// cfgMenu title
			ImGui::SetCursorPos(ImVec2(12, 45));

			ImGui::TextColored(mz::Gold(), "%s", cfgMenuTitle.data());

			ImGui::Dummy(ImVec2(30, 15 * esHook._cur_monitor_dpi));

			// Display
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##display", "Display", active, inactive, MenuTab::Display, ICON_FA_DESKTOP, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Audio
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##audio", "Audio", active, inactive, MenuTab::Audio, ICON_FA_HEADPHONES, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Mouse
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##mouse", "Mouse", active, inactive, MenuTab::Mouse, ICON_FA_LOCATION_ARROW, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Keyboard
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##keyboard", "Keyboard", active, inactive, MenuTab::Keyboard, ICON_FA_KEYBOARD, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Controller
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##controller", "Controller", active, inactive, MenuTab::Controller, ICON_FA_JOYSTICK, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Frame rate
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##framerate", "Frame rate", active, inactive, MenuTab::Framerate, ICON_FA_CHESS_CLOCK, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Gameplay
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##gameplay", "Gameplay", active, inactive, MenuTab::Gameplay, ICON_FA_BIOHAZARD, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();
			
			// Misc
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##misc", "Misc", active, inactive, MenuTab::Misc, ICON_FA_COG, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Memory
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##memory", "Memory", active, inactive, MenuTab::Memory, ICON_FA_CALCULATOR, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			// Hotkeys
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			ImGui_TabButton("##hotkeys", "Hotkeys", active, inactive, MenuTab::Hotkeys, ICON_FA_LAMBDA, icn_color, IM_COL32_WHITE, btn_size);
			ImGui::Spacing();

			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			if (!re4t::cfg->bTrainerEnable)
			{
				if (ImGui_TabButton("##trainer", "Trainer", active, inactive, MenuTab::Trainer, ICON_FA_SHOE_PRINTS, ImColor(255, 255, 255, 60), ImColor(255, 255, 255, 60), btn_size))
					ImGui::OpenPopup("Trainer menu");

				// Always center this window when appearing
				ImVec2 center = ImGui::GetMainViewport()->GetCenter();
				ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

				if (ImGui::BeginPopupModal("Trainer menu", NULL, ImGuiWindowFlags_AlwaysAutoResize))
				{
					ArText("Warning: this section contains cheats & patches that may ruin your game experience,\nor break things in the game.\n\nAre you sure you want to use the trainer menu?\n\n");
					ImGui::Separator();

					ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - 265, ImGui::GetCursorPos().y));

					if (ImGui::Button(ar::Label("Yes"), ImVec2(120, 0)))
					{
						re4t::cfg->bTrainerEnable = true;
						re4t::cfg->WriteSettings(true);
						ImGui::CloseCurrentPopup();
					}

					ImGui::SetItemDefaultFocus();
					ImGui::SameLine();

					if (ImGui::Button(ar::Label("Cancel"), ImVec2(120, 0)))
					{
						Tab = MenuTab::Display;
						ImGui::CloseCurrentPopup();
					}

					ImGui::EndPopup();
				}

			}
			else
				ImGui_TabButton("##trainer", "Trainer", active, inactive, MenuTab::Trainer, ICON_FA_SHOE_PRINTS, icn_color, IM_COL32_WHITE, btn_size);

			ImGui::Dummy(ImVec2(0.0f, 12.0f * esHook._cur_monitor_dpi));

			// Save/Load
			float sl_btn_size_x = (leftside_size_x / 2) - 18;
			float sl_btn_size_y = 35.0f;
			sl_btn_size_y *= re4t::cfg->fFontSizeScale;
			sl_btn_size_y *= esHook._cur_monitor_dpi;

			ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x - 10 - sl_btn_size_x, ImGui::GetContentRegionAvail().y - 10 - sl_btn_size_y));

			// Separator
			draw->AddLine(ImVec2(ImGui::GetCursorScreenPos().x + 10, ImGui::GetCursorScreenPos().y - 10), ImVec2(ImGui::GetCursorScreenPos().x + leftside_size_x - 20, ImGui::GetCursorScreenPos().y - 10), mz::Gold());

			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.51f, 0.00f, 0.14f, 0.00f));
			ImGui::Dummy(ImVec2(0, 13 * esHook._cur_monitor_dpi)); ImGui::SameLine();
			if (ImGui::Button((std::string(ICON_FA_ERASER " ") + ar::TrV("Discard") + "##discard").c_str(), ImVec2(sl_btn_size_x, sl_btn_size_y)))
			{
				float oldSize = re4t::cfg->fFontSizeScale;

				re4t::cfg->ReadSettings();

				if (oldSize != re4t::cfg->fFontSizeScale)
					bRebuildFont = true;
			}

			ImGui::SameLine();

			if (ImGui::Button((std::string(ICON_FA_CODE " ") + ar::TrV("Save") + "##save").c_str(), ImVec2(sl_btn_size_x, sl_btn_size_y)))
			{
				// Parse key combos on save
				re4t::cfg->ParseHotkeys();

				// Update console title
				con.TitleKeyCombo = re4t::cfg->sConsoleKeyCombo;

				re4t::cfg->WriteSettings(false);
			}

			ImGui::PopStyleColor();

			ImGui::EndChild();
		}

		ImGui::SameLine();

		// Setup top right
		{
			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			ImGui::BeginChild("top right", ImVec2(0, topright_size_y));
			ImGui::PopStyleColor();

			// "Pause game" option
			if (ArCheckbox("Pause game", &bPauseGameWhileInCfgMenu))
			{
				PauseGame(bCfgMenuOpen && bPauseGameWhileInCfgMenu);
			}
			if (ImGui::IsItemHovered())
				ArSetTooltip("Keep the game frozen while the config menu is open");

			// Unsaved changes tip
			float tip_offset = 45.0f;
			tip_offset *= re4t::cfg->fFontSizeScale;
			tip_offset *= esHook._cur_monitor_dpi;

			if (re4t::cfg->HasUnsavedChanges)
			{
				ImGui::SameLine();

				const char* txt = "You have unsaved changes!";

				ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(txt).x - tip_offset, ImGui::GetContentRegionAvail().y / 3.0f));
				ImGui::SameLine();
				ImGui::BulletText(txt);
			}

			// Search bar
			ImGui::PushID("#optionsfilter");
			static const std::string searchLabel = ICON_FA_SEARCH + std::string(" ") + ar::TrV("Search");
			OptionsFilter.Draw2(searchLabel.c_str(), 150.0f * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);
			ImGui::PopID();
			if (ImGui::IsItemHovered())
				ArSetTooltip("Search for options in this tab");

			ImGui::SameLine();
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.51f, 0.00f, 0.14f, 0.00f));
			if (ImGui::SmallButton(ICON_FA_BACKSPACE))
				OptionsFilter.Clear();
			ImGui::PopStyleColor();

			// Restart tip
			if (NeedsToRestart)
			{
				ImGui::SameLine();

				const char* txt = "Changes that have been made require the game to be restarted!";

				ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(txt).x - tip_offset, ImGui::GetContentRegionAvail().y));
				ImGui::SameLine();
				ImGui::BulletText(txt);
			}

			ImGui::EndChild();
		}

		// Setup item view
		{
			ImGui::SetCursorPos(ImVec2(leftside_size_x + 16, topright_size_y + 10));

			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			ImGui::BeginChild("right side", ImVec2(0, 0));
			ImGui::PopStyleColor();

			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(16.f, 16.f));

			int columnCount = 1 + (int)((ImGui::GetWindowWidth() / (716.0f * esHook._cur_monitor_dpi)) * 1.5f);

			if (Tab == MenuTab::Display)
			{
				if (ImGui::BeginTable("Display", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// FOVAdditional
					if ((OptionsFilter.PassFilter("FOV") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("FOVAdditional", &re4t::cfg->bEnableFOV))
						{
							re4t::cfg->HasUnsavedChanges = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Additional FOV value.");
						ArTextWrapped("20 seems good for most cases.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - (ImGui::CalcTextSize(ar::TrV("FOV Slider")).x + ImGui::GetStyle().ItemInnerSpacing.x));
						ImGui::BeginDisabled(!re4t::cfg->bEnableFOV);
						ImGui::SliderFloat(ar::Label("FOV Slider"), &re4t::cfg->fFOVAdditional, 0.0f, 50.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();

						if (!re4t::cfg->bEnableFOV)
							re4t::cfg->fFOVAdditional = 0.0f;
					}

					// FOVAdditional
					if ((OptionsFilter.PassFilter("CameraSmooth") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ArTextWrapped("Camera smoothing percentage");

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Adjusts the smoothness ratio applied to camera movements, some may prefer to lower this.");
						ArTextWrapped("NOTE: setting to 0 is not recommended, as that will make small camera movements extremely jerky (eg. when character climbs a small bump)");
						
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - (ImGui::CalcTextSize(ar::TrV("Smoothing")).x + ImGui::GetStyle().ItemInnerSpacing.x));
						if (ImGui::SliderFloat(ar::Label("Smoothing"), &re4t::cfg->fCameraSmoothing, 0.0f, 100.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp))
							Game_SetCameraSmoothness(re4t::cfg->fCameraSmoothing / 100.0f);

						ImGui::PopItemWidth();
					}

					// DisableVsync
					if ((OptionsFilter.PassFilter("DisableVsync") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("DisableVsync", &re4t::cfg->bDisableVsync))
						{
							re4t::cfg->HasUnsavedChanges = true;

							// Trigger resolution change to make apply the new v-sync option
							bio4::D3D_SetupResolution(*bio4::g_D3D::Width_1, *bio4::g_D3D::Height_1);
							bio4::ScreenReSize(0x200, 0x1C0);
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Force V-Sync to be disabled. For some reason the vanilla game doesn't provide a functional way to do this.");
					}

					// Aspect ratio tweaks
					if ((OptionsFilter.PassFilter("Aspect ratio UltraWideAspectSupport SideAlignHUD Stretch Black Bars") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::Spacing();
						ArTextWrapped("Aspect ratio tweaks");

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("UltraWideAspectSupport", &re4t::cfg->bUltraWideAspectSupport);
						ArTextWrapped("Fixes the incorrect aspect ratio when playing in ultrawide resolutions, preventing the image from being cut off and the HUD appearing off-screen.");
						ArTextWrapped("(Change the resolution for this setting to take effect)");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::BeginDisabled(!re4t::cfg->bUltraWideAspectSupport);
						if (ArCheckbox("SideAlignHUD", &re4t::cfg->bSideAlignHUD))
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::HUDTweaks::ResetLifeMeter();
						}

						ArTextWrapped("Moves the HUD to the right side of the screen.");

						ImGui::Spacing();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("StretchFullscreenImages", &re4t::cfg->bStretchFullscreenImages);
						ArTextWrapped("Streches some images to fit the screen, such as the images shown when reading \"Files\".");

						ImGui::Spacing();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("StretchVideos", &re4t::cfg->bStretchVideos);
						ArTextWrapped("Streches pre-rendered videos to fit the screen.");
						ImGui::EndDisabled();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("Remove16by10BlackBars", &re4t::cfg->bRemove16by10BlackBars);
						ArTextWrapped("Removes top and bottom black bars that are present when playing in 16:10. Will crop a few pixels from each side of the screen.");
						ArTextWrapped("(Change the resolution for this setting to take effect)");
					}

					// FixDPIScale
					if ((OptionsFilter.PassFilter("FixDPIScale") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("FixDPIScale", &re4t::cfg->bFixDPIScale))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Forces game to run at normal 100%% DPI scaling, fixes resolution issues for players that have above 100%% DPI scaling set.");
					}

					// FixDisplayMode
					if ((OptionsFilter.PassFilter("Display Mode") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("FixDisplayMode", &re4t::cfg->bFixDisplayMode))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Allows game to use non - 60Hz refresh rates in fullscreen, fixing the black screen issue people have when starting the game.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::BeginDisabled(!re4t::cfg->bFixDisplayMode);
						if (ArCheckbox("OnlyShowHighestRefreshRates", &re4t::cfg->bOnlyShowHighestRefreshRates))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}
						ArTextWrapped("When using FixDisplayMode, only display the highest refresh rate available for each resolution in the game's config menu.");
						ImGui::EndDisabled();
					}

					// OverrideLaserColor
					if ((OptionsFilter.PassFilter("OverrideLaserColor RainbowLaser") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("OverrideLaserColor", &re4t::cfg->bOverrideLaserColor);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Overrides the color of the laser sights.");
						ArTextWrapped("Note: The game's vanilla config.ini contains a setting to change the alpha/opacity of the laser, but since it doesn't work, we don't include it here.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::BeginDisabled(!re4t::cfg->bOverrideLaserColor || re4t::cfg->bRainbowLaser);
						ImGui::ColorEdit4(ar::Label("Laser color picker"), fLaserColorPicker, ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_NoInputs);
						if (ImGui::IsItemEdited())
						{
							re4t::cfg->iLaserR = (int)(fLaserColorPicker[0] * 255.0f);
							re4t::cfg->iLaserG = (int)(fLaserColorPicker[1] * 255.0f);
							re4t::cfg->iLaserB = (int)(fLaserColorPicker[2] * 255.0f);
						}
						ImGui::EndDisabled();

						ImGui::Spacing();

						ImGui::BeginDisabled(!re4t::cfg->bOverrideLaserColor);
						re4t::cfg->HasUnsavedChanges |= ArCheckbox("RainbowLaser", &re4t::cfg->bRainbowLaser);
						ImGui::EndDisabled();

						if (!re4t::cfg->bOverrideLaserColor)
							re4t::cfg->bRainbowLaser = false;
					}

					// RestorePickupTransparency
					if ((OptionsFilter.PassFilter("RestorePickupTransparency") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("RestorePickupTransparency", &re4t::cfg->bRestorePickupTransparency);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Restores transparency on the item pickup screeen.");
					}

					// DisableBrokenFilter03
					if ((OptionsFilter.PassFilter("DisableBrokenFilter03") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("DisableBrokenFilter03", &re4t::cfg->bDisableBrokenFilter03);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("This filter was originally meant to add an extra glow effect on certain fire sources, but it was broken when the game was ported to the Xbox 360, making the entire image have an orange tint overlay applied to it.");
						ArTextWrapped("(if you're using the HD Project, you should disable this option)");
					}

					// FixBlurryImage
					if ((OptionsFilter.PassFilter("FixBlurryImage") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixBlurryImage", &re4t::cfg->bFixBlurryImage);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Fixes a problem related to a vertex buffer that caused the image to be slightly blurred, making the image much sharper and clearer.");
					}

					// DisableFilmGrain
					if ((OptionsFilter.PassFilter("DisableFilmGrain") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("DisableFilmGrain", &re4t::cfg->bDisableFilmGrain);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Disables the film grain overlay that is present in most sections of the game.");
					}

					// FixWaterScaling
					if ((OptionsFilter.PassFilter("FixWaterScaling") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("ImproveWater", &re4t::cfg->bImproveWater);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10));
						ArTextWrapped("Improves some of the water effects, fixing the \"jelly-like\" water that is present in some areas.");
						ArTextWrapped("(if you're using the HD Project, you should disable this option)");
					}

					// EnableGCBlur
					if ((OptionsFilter.PassFilter("EnableGCBlur") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("EnableGCBlur", &re4t::cfg->bEnableGCBlur))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Restores DoF blurring from the GC version, which was removed/unimplemented in later ports.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						if (ImGui::RadioButton(ar::Label("Enhanced"), &iGCBlurMode, 0))
							re4t::cfg->bUseEnhancedGCBlur = true;
						ImGui::Indent(29.0);
						ArTextWrapped("Slightly improved implementation to look better on modern high-definition displays.");
						ImGui::Unindent(29.0);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						if (ImGui::RadioButton(ar::Label("Classic"), &iGCBlurMode, 1))
							re4t::cfg->bUseEnhancedGCBlur = false;
						ImGui::Indent(29.0);
						ArTextWrapped("The original GC implementation.");
						ImGui::Unindent(29.0);

					}

					// EnableGCScopeBlur
					if ((OptionsFilter.PassFilter("EnableGCScopeBlur") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("EnableGCScopeBlur", &re4t::cfg->bEnableGCScopeBlur))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Restores outer-scope blurring when using a scope, which was removed/unimplemented in later ports.");
					}

					// WindowBorderless
					if ((OptionsFilter.PassFilter("WindowBorderless") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("WindowBorderless", &re4t::cfg->bWindowBorderless))
						{
							re4t::cfg->HasUnsavedChanges = true;

							// Trigger resolution change to apply changes
							if (!*bio4::g_D3D::Fullscreen)
							{
								bio4::D3D_SetupResolution(*bio4::g_D3D::Width_1, *bio4::g_D3D::Height_1);
								bio4::ScreenReSize(0x200, 0x1C0);
							}
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Whether to use a borderless-window when using windowed-mode.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						if (ArCheckbox("EnableWindowResize", &re4t::cfg->bEnableWindowResize))
						{
							re4t::cfg->HasUnsavedChanges = true;

							// Trigger resolution change to apply changes
							if (!*bio4::g_D3D::Fullscreen)
							{
								bio4::D3D_SetupResolution(*bio4::g_D3D::Width_1, *bio4::g_D3D::Height_1);
								bio4::ScreenReSize(0x200, 0x1C0);
							}
						}

						ArTextWrapped("When playing in windowed mode, allow the game window to be resized by dragging the window borders.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Position to draw the game window when using windowed mode.");
						ArTextWrapped("-1 will use the games default (usually places it at 0,0)");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::BeginDisabled(re4t::cfg->bRememberWindowPos);
						ImGui::PushItemWidth(150 * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);
						ImGui::InputInt(ar::Label("X Pos"), &re4t::cfg->iWindowPositionX);
						ImGui::InputInt(ar::Label("Y Pos"), &re4t::cfg->iWindowPositionY);
						ImGui::PopItemWidth();
						ImGui::EndDisabled();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						if (ArCheckbox("RememberWindowPos", &re4t::cfg->bRememberWindowPos))
						{
							re4t::cfg->HasUnsavedChanges = true;

							if (re4t::cfg->bRememberWindowPos)
							{
								RECT rect;
								GetWindowRect(hWindow, &rect);

								re4t::cfg->iWindowPositionX = rect.left;
								re4t::cfg->iWindowPositionY = rect.top;
							}
						}
						ArTextWrapped("Remember the last window position. This automatically updates the \"X Pos\" and \"Y Pos\" values above.");
					}

					if ((OptionsFilter.PassFilter("RepositionHUD Offset") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						// Reposition HUD
						if (ArCheckbox("RepositionHUD", &re4t::cfg->bRepositionHUD))
						{
							re4t::cfg->HasUnsavedChanges = true;
							if (re4t::cfg->bRepositionHUD)
								re4t::HUDTweaks::UpdateHUDOffsets();
							else if (re4t::cfg->fHUDOffsetX || re4t::cfg->fHUDOffsetY)
								re4t::HUDTweaks::ResetLifeMeter();
						}
						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Move the life meter HUD relative to its default position.");
						ArTextWrapped("(Hold Ctrl to make larger adjustments)");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::BeginDisabled(!re4t::cfg->bRepositionHUD);
						ImGui::PushItemWidth(150 * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);
						if (ImGui::InputFloat(ar::Label("X Offset"), &re4t::cfg->fHUDOffsetX, 0.1f, 1.0f))
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::HUDTweaks::UpdateHUDOffsets();
						}
						if (ImGui::InputFloat(ar::Label("Y Offset"), &re4t::cfg->fHUDOffsetY, 0.1f, 1.0f))
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::HUDTweaks::UpdateHUDOffsets();
						}
						ImGui::PopItemWidth();
						ImGui::EndDisabled();
					}

					if ((OptionsFilter.PassFilter("SmallerHUD SmallerActionPrompts") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						//SmallerHUD 
						if (ArCheckbox("SmallerHUD", &re4t::cfg->bSmallerHUD))
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::HUDTweaks::ResetLifeMeter();
						}
						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Makes the life meter HUD smaller.");

						// SmallerActionPrompts
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						re4t::cfg->HasUnsavedChanges |= ArCheckbox("SmallerActionPrompts", &re4t::cfg->bSmallerActionPrompts);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Makes interact button and QTE prompts smaller.");
					}

					// HideZoomControlHints 
					if ((OptionsFilter.PassFilter("HideZoomControlHints Rifle Scope Binoculars") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("HideZoomControlHints", &re4t::cfg->bHideZoomControlHints);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Hides zoom control reminders from the weapon scope and binocular HUDs.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}
			
			if (Tab == MenuTab::Audio)
			{
				if (ImGui::BeginTable("Audio", 2, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// Audio volume
					if ((OptionsFilter.PassFilter("Audio volume") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ImGui::Spacing();
						ArTextWrapped("Adjust the volume of the game");

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Cutscene Volume will also affect volume of merchant screen dialogue, as that seems to be handled the same way as cutscenes.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - (ImGui::CalcTextSize(ar::TrV("Cutscene Volume")).x + ImGui::GetStyle().ItemInnerSpacing.x));
						bool changed = ImGui::SliderInt(ar::Label("Master Volume"), &re4t::cfg->iVolumeMaster, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
						changed |= ImGui::SliderInt(ar::Label("Music Volume"), &re4t::cfg->iVolumeBGM, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
						changed |= ImGui::SliderInt(ar::Label("Effect Volume"), &re4t::cfg->iVolumeSE, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
						changed |= ImGui::SliderInt(ar::Label("Cutscene Volume"), &re4t::cfg->iVolumeCutscene, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
						ImGui::PopItemWidth();

						if (changed)
						{
							re4t::cfg->HasUnsavedChanges = true;
							re4t::AudioTweaks::UpdateVolume();
						}
					}

					// GC sound effects
					if ((OptionsFilter.PassFilter("RestoreGCSoundEffects") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("RestoreGCSoundEffects", &re4t::cfg->bRestoreGCSoundEffects);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Restores certain sound effects that were changed from the original GC release.");
						ArTextWrapped("(currently only changes sound of the knife)");
					}

					// SilenceArmoredAshley
					if ((OptionsFilter.PassFilter("SilenceArmoredAshley") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("SilenceArmoredAshley", &re4t::cfg->bSilenceArmoredAshley);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Silence Ashley's armored outfit (\"Special 2\").");
						ArTextWrapped("For those who also hate the constant \"Clank Clank Clank\".");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}
						
			if (Tab == MenuTab::Mouse)
			{
				if (ImGui::BeginTable("Mouse", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// CameraImprovements
					if ((OptionsFilter.PassFilter("CameraImprovements") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("CameraImprovements", &re4t::cfg->bCameraImprovements);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Provides a small set of camera tweaks:");

						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("Aim weapons in the direction the camera is pointing to");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("Stop camera from being randomly reset");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("Allow full 360 degree movement");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("Smoother and more responsive movement");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::BeginDisabled(!re4t::cfg->bCameraImprovements);
						re4t::cfg->HasUnsavedChanges |= ArCheckbox("ResetCameraAfterUsingWeapons", &re4t::cfg->bResetCameraAfterUsingWeapons);
						ArTextWrapped("Center the camera after using weapons.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("ResetCameraAfterUsingKnife", &re4t::cfg->bResetCameraAfterUsingKnife);
						ArTextWrapped("Center the camera after using the knife.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("ResetCameraWhenRunning", &re4t::cfg->bResetCameraWhenRunning);
						ArTextWrapped("Center the camera when the run key is pressed.");
						ArTextWrapped("Only used if MouseTurning isn't enabled.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - (ImGui::CalcTextSize(ar::TrV("Camera sensitivity")).x + ImGui::GetStyle().ItemInnerSpacing.x));
						ImGui::SliderFloat(ar::Label("Camera sensitivity"), &re4t::cfg->fCameraSensitivity, 0.50f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();
					}

					// UseMouseTurning
					if ((OptionsFilter.PassFilter("UseMouseTurning") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("UseMouseTurning", &re4t::cfg->bUseMouseTurning);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Provides alternative ways to turn the character using the mouse.");
						ArTextWrapped("\"Modern\" aiming mode in the game's settings is recommended.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::RadioButton(ar::Label("Type A"), &re4t::cfg->iMouseTurnType, MouseTurnTypes::TypeA);
						ImGui::Indent(29.0);
						ArTextWrapped("The character's rotation is influenced by the camera's position, similar to Resident Evil 6.");
						ArTextWrapped("Using CameraImprovements is recommended.");
						ImGui::Unindent(29.0);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::RadioButton(ar::Label("Type B"), &re4t::cfg->iMouseTurnType, MouseTurnTypes::TypeB);
						ImGui::Indent(29.0);
						ArTextWrapped("The character's rotation is directly changed by the mouse, similar to Resident Evil 5.");
						ImGui::Unindent(29.0);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - (ImGui::CalcTextSize(ar::TrV("Type B sensitivity")).x + ImGui::GetStyle().ItemInnerSpacing.x) - 60);
						ImGui::BeginDisabled(!(re4t::cfg->bUseMouseTurning && (re4t::cfg->iMouseTurnType == MouseTurnTypes::TypeB)));
						ImGui::Indent(29.0);
						ImGui::SliderFloat(ar::Label("Type B sensitivity"), &re4t::cfg->fTurnTypeBSensitivity, 0.50f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();
						ImGui::Unindent(29.0);
					}

					// UseRawMouseInput
					if ((OptionsFilter.PassFilter("UseRawMouseInput") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("UseRawMouseInput", &re4t::cfg->bUseRawMouseInput);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Makes the game use Raw Input for aiming and turning (if MouseTurning is enabled).");
						ArTextWrapped("Greatly improves mouse input by removing negative/positive accelerations that were being applied both by the game and by Direct Input.");
						ArTextWrapped("This option automatically enables the game's \"Modern\" aiming mode, and is incompatible with the \"Classic\" mode.");
					}

					// DetachCameraFromAim
					if ((OptionsFilter.PassFilter("DetachCameraFromAim") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("DetachCameraFromAim", &re4t::cfg->bDetachCameraFromAim);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("When using the \"Modern\" mouse setting, the game locks the camera position to the aiming position, making both move together.");
						ArTextWrapped("Although this is the expected behavior in most games, some people might prefer to keep the original camera behavior while also having the benefits from \"Modern\" aiming.");
						ArTextWrapped("Enabling this will also restore the horizontal aiming sway that was lost when the devs implemented \"Modern\" aiming.");
					}

					// FixSniperZoom
					if ((OptionsFilter.PassFilter("FixSniperZoom") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixSniperZoom", &re4t::cfg->bFixSniperZoom);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Prevents the camera from being randomly displaced after you zoom with a sniper rifle when using keyboard and mouse.");
					}

					// FixSniperFocus
					if ((OptionsFilter.PassFilter("FixSniperFocus") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("FixSniperFocus", &re4t::cfg->bFixSniperFocus))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("When zooming in and out with the sniper rifle, this option makes the \"focus\" animation look similar to how it looks like with a controller.");
						ArTextWrapped("Requires EnableGCBlur to be enabled.");
					}

					// FixRetryLoadMouseSelector
					if ((OptionsFilter.PassFilter("FixRetryLoadMouseSelector") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixRetryLoadMouseSelector", &re4t::cfg->bFixRetryLoadMouseSelector);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Prevents the game from overriding your selection in the \"Retry / Load\" screen when moving the mouse before confirming an action.");
						ArTextWrapped("This bug usually causes people to return to the main menu by mistake, when they actually wanted to just restart from the last checkpoint.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Keyboard)
			{
				if (ImGui::BeginTable("Keyboard", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// FallbackToEnglishKeyIcons
					if ((OptionsFilter.PassFilter("FallbackToEnglishKeyIcons") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("FallbackToEnglishKeyIcons", &re4t::cfg->bFallbackToEnglishKeyIcons))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Game will turn keys invisible for certain unsupported keyboard languages, enabling this should make game use English keys for unsupported ones instead (requires game restart)");
					}

					// AllowReloadWithoutAiming_kbm
					if ((OptionsFilter.PassFilter("AllowReloadWithoutAiming") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("AllowReloadWithoutAiming", &re4t::cfg->bAllowReloadWithoutAiming_kbm))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Removes the need to be aiming the weapon before you can reload it.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("ReloadWithoutZoom", &re4t::cfg->bReloadWithoutZoom_kbm);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Don't zoom in when reloading without aiming.");
						ArTextWrapped("Not usually recomended, since the zooming in and out masks some animation quirks when the reload ends.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Controller)
			{
				if (ImGui::BeginTable("Controller", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// OverrideControllerSensitivity
					if ((OptionsFilter.PassFilter("OverrideControllerSensitivity") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("OverrideControllerSensitivity", &re4t::cfg->bOverrideControllerSensitivity);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Change the controller sensitivity. For some reason the vanilla game doesn't have an option to change it for controllers, only for the mouse.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - (ImGui::CalcTextSize(ar::TrV("Sensitivity Slider")).x + ImGui::GetStyle().ItemInnerSpacing.x));
						ImGui::BeginDisabled(!re4t::cfg->bOverrideControllerSensitivity);
						ImGui::SliderFloat(ar::Label("Sensitivity Slider"), &re4t::cfg->fControllerSensitivity, 0.50f, 4.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();

						if (!re4t::cfg->bOverrideControllerSensitivity)
							re4t::cfg->fControllerSensitivity = 1.0f;
					}

					// RemoveExtraXinputDeadzone
					if ((OptionsFilter.PassFilter("RemoveExtraXinputDeadzone") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("RemoveExtraXinputDeadzone", &re4t::cfg->bRemoveExtraXinputDeadzone);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Removes unnecessary deadzones that were added for Xinput controllers.");
					}

					// EnableDeadzoneOverride
					if ((OptionsFilter.PassFilter("EnableDeadzoneOverride") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("EnableDeadzoneOverride", &re4t::cfg->bOverrideXinputDeadzone);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Change the Xinput controller deadzone.");
						ArTextWrapped("(Unrelated to the previous option)");
						ArTextWrapped("The game's default is 1, but that seems unnecessarily large, so we default to 0.4 instead.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - (ImGui::CalcTextSize(ar::TrV("Deadzone Slider")).x + ImGui::GetStyle().ItemInnerSpacing.x));
						ImGui::BeginDisabled(!re4t::cfg->bOverrideXinputDeadzone);
						ImGui::SliderFloat(ar::Label("Deadzone Slider"), &re4t::cfg->fXinputDeadzone, 0.0f, 3.5f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
						ImGui::EndDisabled();
						ImGui::PopItemWidth();

						if (ImGui::IsItemEdited())
							re4t::cfg->HasUnsavedChanges = true;

						if (!re4t::cfg->bOverrideXinputDeadzone)
							re4t::cfg->fXinputDeadzone = 1.0f;
					}

					// SmoothAnalogTurning
					if ((OptionsFilter.PassFilter("SmoothAnalogTurning") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("SmoothAnalogTurning", &re4t::cfg->bSmoothAnalogTurning);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Use analog directional input to turn when moving forwards and backwards, similar to Resident Evil 5's type A/B controls.");
					}

					// AllowReloadWithoutAiming_controller
					if ((OptionsFilter.PassFilter("AllowReloadWithoutAiming") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("AllowReloadWithoutAiming", &re4t::cfg->bAllowReloadWithoutAiming_controller);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Removes the need to be aiming the weapon before you can reload it.");
						ArTextWrapped("Warning: this will also change the reload button based on your current controller config type, since the original button is used for sprinting when not aiming.");
						
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("New reload button (Xinput):");
						ArBulletText("Config Type I: B");
						ArBulletText("Config Type II & III: X");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui_ItemSeparator2();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("ReloadWithoutZoom", &re4t::cfg->bReloadWithoutZoom_controller);

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Don't zoom in when reloading without aiming.");
						ArTextWrapped("Not usually recomended, since the zooming in and out masks some animation quirks when the reload ends.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Framerate)
			{
				if (ImGui::BeginTable("Framerate", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// MotionFixes
					if ((OptionsFilter.PassFilter("MotionFixes") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("MotionFixes", &re4t::cfg->bMotionFixes);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Fixes motion interpolation at 60fps (and above?)");
						ArTextWrapped("At 60fps, some animations play at 30fps as a fallback due to a problem with the original motion interpolation code.");
						ArTextWrapped("This tries to reimplement some of that code to properly play those animations at higher frame rates.");
						ArTextWrapped("Main affected animations:");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("Player's rifle reload and fire (bolt cycle), both rifles;");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("Ada's bowgun \"ready\" animation;");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("The head-eating Plaga parasites.");
					}

					// FixFallingItemsSpeed
					if ((OptionsFilter.PassFilter("FixFallingItemsSpeed") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixFallingItemsSpeed", &re4t::cfg->bFixFallingItemsSpeed);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Fixes the speed of falling items when using framerates other than 30FPS, making them not fall at double speed.");
					}

					// FixCompartmentsOpeningSpeed
					if ((OptionsFilter.PassFilter("FixCompartmentsOpeningSpeed") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixCompartmentsOpeningSpeed", &re4t::cfg->bFixCompartmentsOpeningSpeed);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Fixes the speed of opening compartments such as drawers, cabinets, chests, boxes, shelves, etc.");
					}

					// FixMovingGeometrySpeed
					if ((OptionsFilter.PassFilter("FixMovingGeometrySpeed") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixMovingGeometrySpeed", &re4t::cfg->bFixMovingGeometrySpeed);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Fixes the speed of moving geometry such as: doors, passages, gates, ceilings, etc.");
					}

					// FixTurningSpeed
					if ((OptionsFilter.PassFilter("FixTurningSpeed") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixTurningSpeed", &re4t::cfg->bFixTurningSpeed);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Fixes speed of backwards turning when using framerates other than 30FPS.");
					}

					// FixQTE
					if ((OptionsFilter.PassFilter("FixQTE") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixQTE", &re4t::cfg->bFixQTE);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("When running in 60 FPS, some QTEs require extremely fast button presses to work. This gets even worse in Professional difficulty, making it seem almost impossible to survive the minecart and the statue bridge QTEs.");
						ArTextWrapped("This fix makes QTEs that involve rapid button presses much more forgiving.");
					}

					// FixAshleyBustPhysics
					if ((OptionsFilter.PassFilter("FixAshleyBustPhysics") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixAshleyBustPhysics", &re4t::cfg->bFixAshleyBustPhysics);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Fixes difference between 30/60FPS on physics applied to Ashley.");
					}

					// EnableFastMath
					if ((OptionsFilter.PassFilter("EnableFastMath") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("EnableFastMath", &re4t::cfg->bEnableFastMath))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Replaces older math functions in the game with much more optimized equivalents.");
						ArTextWrapped("Experimental, can hopefully improve framerate in some areas that had dips.");
					}

					// ReplaceFramelimiter
					if ((OptionsFilter.PassFilter("ReplaceFramelimiter") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("ReplaceFramelimiter", &re4t::cfg->bReplaceFramelimiter))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Replaces the games 60/30FPS framelimiter with our own version, which reduces CPU usage quite a lot.");
						ArTextWrapped("(experimental, not known if the new framelimiter performs the same as the old one yet)");
					}

					// MultithreadFix
					if ((OptionsFilter.PassFilter("MultithreadFix") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("MultithreadFix", &re4t::cfg->bMultithreadFix))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Enables fixes for multithreaded DirectX9, giving a slight performance boost");
						ArTextWrapped("Experimental, in case you have issues with the game crashing/freezing, please try disabling this setting and playing again.");
					}

					// PrecacheModels
					if ((OptionsFilter.PassFilter("PrecacheModels") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("PrecacheModels", &re4t::cfg->bPrecacheModels);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Forces game to fully cache all models in the level after loading in.");
						ArTextWrapped("May help with framerate drops when viewing a model for the first time.");
						ArTextWrapped("(not fully tested, could cause issues if level has many models to load!)");
						ArTextWrapped("Changes take effect on next level load.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Gameplay)
			{
				if (ImGui::BeginTable("Gameplay", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// AshleyJPCameraAngles
					if ((OptionsFilter.PassFilter("AshleyJPCameraAngles") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("AshleyJPCameraAngles", &re4t::cfg->bAshleyJPCameraAngles);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Unlocks the JP-only classic camera angles during Ashley segment.");
					}

					// SeparateWaysProfessional
					if ((OptionsFilter.PassFilter("SeparateWaysProfessional") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("SeparateWaysProfessional", &re4t::cfg->bSeparateWaysProfessional);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Adds a menu to choose between Normal and Professional difficulty modes when starting a new game of Separate Ways.");
					}

					// EnableNTSCMode
					if ((OptionsFilter.PassFilter("EnableNTSCMode") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("EnableNTSCMode", &re4t::cfg->bEnableNTSCMode))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Unlocks minor difficulty modifiers previously exclusive to the North American console versions of RE4.");
						ArTextWrapped("Higher starting adaptive difficulty in Normal mode and Separate Ways, higher fixed difficulty in Assignment Ada, and unlocked dynamic difficulty in the Mercenaries village stage.");
						ArTextWrapped("Bottle caps require 3000 points in the shooting gallery, and Easy difficulty is removed from the title menu.");
					}

					// AllowAshleySuplex
					if ((OptionsFilter.PassFilter("AllowAshleySuplex") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("AllowAshleySuplex", &re4t::cfg->bAllowAshleySuplex);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Allows Ashley to Suplex enemies in very specific situations.");
						ArTextWrapped("(previously was only possible in the initial NTSC GameCube ver., was patched out in all later ports.)");
					}

					// AllowSellingHandgunSilencer
					if ((OptionsFilter.PassFilter("AllowSellingHandgunSilencer") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("AllowSellingHandgunSilencer", &re4t::cfg->bAllowSellingHandgunSilencer))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Allows selling the (normally unused) handgun silencer to the merchant.");
					}

					// BalancedChicagoTypewriter
					if ((OptionsFilter.PassFilter("BalancedChicagoTypewriter") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("BalancedChicagoTypewriter", &re4t::cfg->bBalancedChicagoTypewriter))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Changes how Leon's Chicago Typewriter works:");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("Chicago Typewriter ammo can now drop from dead enemies if the weapon is in the player's inventory.");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("No longer has unlimited ammo by default. Now, unlimited ammo is part of it's exclusive upgrade.");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("Fire power greatly reduced. When fully upgraded, it reaches it's vanilla fire power (10).");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("Upgrades for it are now available in the Merchant, and all levels should be already unlocked by default.");
					}

					// FixDitmanGlitch
					if ((OptionsFilter.PassFilter("FixDitmanGlitch") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixDitmanGlitch", &re4t::cfg->bFixDitmanGlitch);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Fixes the Ditman glitch, which would allow players to increase their walk speed.");
					}

					// UseSprintToggle
					if ((OptionsFilter.PassFilter("UseSprintToggle") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("UseSprintToggle", &re4t::cfg->bUseSprintToggle);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Changes sprint key to act like a toggle instead of needing to be held.");
					}

					// DisableAutomaticReload
					if ((OptionsFilter.PassFilter("DisableAutomaticReload") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("DisableAutomaticReload", &re4t::cfg->bDisableAutomaticReload);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Disables automatic reload when firing a weapon that's out of ammo.");
					}

					// RifleScreenShake
					if ((OptionsFilter.PassFilter("RifleScreenShake") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("RifleScreenShake", &re4t::cfg->bRifleScreenShake))
						{
							re4t::cfg->HasUnsavedChanges = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Adds a screen shake effect when firing a rifle.");
					}

					// QTE options
					if ((OptionsFilter.PassFilter("QTE disable automatic") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						// DisableQTE
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("DisableQTE", &re4t::cfg->bDisableQTE);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Disables most of the QTEs, making them pass automatically.");

						// AutomaticMashingQTE
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						re4t::cfg->HasUnsavedChanges |= ArCheckbox("AutomaticMashingQTE", &re4t::cfg->bAutomaticMashingQTE);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Unlike the previous option, this only automates the \"mashing\" QTEs, making them pass automatically. Prompts are still shown!");
					}

					// Matilda options
					if ((OptionsFilter.PassFilter("AllowMatildaQuickturn LimitMatildaBurst") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						// AllowMatildaQuickturn
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("AllowMatildaQuickturn", &re4t::cfg->bAllowMatildaQuickturn);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Allows quickturning character to camera direction when wielding Matilda.");
						ArTextWrapped("(only effective if MouseTurning is disabled)");

						// LimitMatildaBurst
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						re4t::cfg->HasUnsavedChanges |= ArCheckbox("LimitMatildaBurst", &re4t::cfg->bLimitMatildaBurst);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Limit the Matilda to one three round burst per trigger pull.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Misc)
			{
				if (ImGui::BeginTable("Misc", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// RestoreDemoVideos
					if ((OptionsFilter.PassFilter("RestoreDemoVideos") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("RestoreDemoVideos", &re4t::cfg->bRestoreDemoVideos);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Restores the playback of demo videos that play when the game is idle at the main menu or the \"press any key\" screen for about 20 seconds.");
						ArTextWrapped("By default, the PC port only includes a single demo video (demo0.sfd/demo0eng.sfd).");
						ArTextWrapped("However, if present in the BIO4/movie folder, re4_tweaks also supports playing the original GameCube videos.");
						ArTextWrapped("Supported demo videos:");
						ArBulletText("demo0_gc.sfd");
						ArBulletText("demo1_gc.sfd");
						ImGui::Bullet(); ImGui::SameLine(); ArTextWrapped("demo0.sfd/demo0eng.sfd (included in the vanilla game, and also present in the Wii version as \"demo2.sfd\")");
					}

					// RestoreAnalogTitleScroll
					if ((OptionsFilter.PassFilter("RestoreAnalogTitleScroll") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("RestoreAnalogTitleScroll", &re4t::cfg->bRestoreAnalogTitleScroll);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Restores the ability to manipulate the background scroll of the post-new game title menu with the right analog stick or mouse movement.");
						ArTextWrapped("For keyboard and mouse: Move the mouse while holding CTRL.");
					}

					// ViolenceLevelOverride
					if ((OptionsFilter.PassFilter("ViolenceLevelOverride") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ArText("ViolenceLevelOverride");

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Allows overriding the level of violence in the game.");
						ArTextWrapped("Use -1 to leave as games default, 0 for low-violence mode (as used in JP/GER version), or 2 for full violence.");
						
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::PushItemWidth(100 * re4t::cfg->fFontSizeScale * esHook._cur_monitor_dpi);
						if (ImGui::InputInt(ar::Label("Violence Level Override"), &re4t::cfg->iViolenceLevelOverride))
						{
							if (re4t::cfg->iViolenceLevelOverride < -1)
								re4t::cfg->iViolenceLevelOverride = -1;

							if (re4t::cfg->iViolenceLevelOverride > 2)
								re4t::cfg->iViolenceLevelOverride = 2;

							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true; // unfortunately required as game only reads pSys from savegame during first loading screen...
						}
						ImGui::PopItemWidth();
					}

					// AllowMafiaLeonCutscenes
					if ((OptionsFilter.PassFilter("AllowMafiaLeonCutscenes") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("AllowMafiaLeonCutscenes", &re4t::cfg->bAllowMafiaLeonCutscenes))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Allows the game to display Leon's mafia outfit (\"Special 2\") on cutscenes.");
					}

					// SkipIntroLogos
					if ((OptionsFilter.PassFilter("SkipIntroLogos SkipMenuFades") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("SkipIntroLogos", &re4t::cfg->bSkipIntroLogos);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Whether to skip the Capcom etc intro logos when starting the game.");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ImGui::BeginDisabled(!re4t::cfg->bSkipIntroLogos);
						re4t::cfg->HasUnsavedChanges |= ArCheckbox("SkipMenuFades", &re4t::cfg->bSkipMenuFades);
						ImGui::EndDisabled();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Reduces the length of menu fades/messages (eg. 'Save/Load successful!') and skips the initial \"Resident Evil 4\" logo / \"PRESS ANY KEY\" screen.");
						ArTextWrapped("(will only take effect when SkipIntroLogos is also set to true)");
					}

					// SpeedUpQuitGame
					if ((OptionsFilter.PassFilter("SpeedUpQuitGame") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("SpeedUpQuitGame", &re4t::cfg->bSpeedUpQuitGame))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Speeds up the unnecessarily slow screen fade that takes place after you press \"Quit\" in the game's main menu.");
					}

					// AlwaysShowOriginalTitleBackground
					if ((OptionsFilter.PassFilter("AlwaysShowOriginalTitleBackground") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("AlwaysShowOriginalTitleBackground", &re4t::cfg->bAlwaysShowOriginalTitleBackground);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("After beating the game, force the game to always show the original main menu background image of Leon and Ashley.");
					}

					// FixSilencedHandgunDescription
					if ((OptionsFilter.PassFilter("FixSilencedHandgunDescription Silencer") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("FixSilencedHandgunDescription", &re4t::cfg->bFixSilencedHandgunDescription);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Updates the silenced handgun's item description to only mention increased critical hit chance when the handgun is fully upgraded.");
					}

					// EnableDebugMenu
					if ((OptionsFilter.PassFilter("EnableDebugMenu") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("EnableDebugMenu", &re4t::cfg->bEnableDebugMenu))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Enables the \"tool menu\" debug menu, present inside the game but unused, and adds a few custom menu entries (\"SAVE GAME\", \"DOF / BLUR MENU\", etc).");
						ArTextWrapped("Can be opened with the LT+LS button combination (or CTRL+F3 on keyboard by default).");
						ArTextWrapped("If enabled on the 1.0.6 debug build it'll apply some fixes to the existing debug menu, fixing AREA JUMP etc, but won't add our custom entries due to lack of space.");
						ArTextWrapped("(may have a rare chance to cause a heap corruption crash when loading a save, but if the game loads fine then there shouldn't be any chance of crashing)");
					}

					// ShowGameOutput
					if ((OptionsFilter.PassFilter("ShowGameOutput") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("ShowGameOutput", &re4t::cfg->bShowGameOutput);

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Displays the game's original logs/debug output into a console window. (F2 by default)");

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						re4t::cfg->HasUnsavedChanges |= ArCheckbox("SaveGameOutput", &re4t::cfg->bSaveGameOutput);
						ArTextWrapped("Save the game's output messages to \"game_output.log\".");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Memory)
			{
				if (ImGui::BeginTable("Memory", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// AllowHighResolutionSFD
					if ((OptionsFilter.PassFilter("AllowHighResolutionSFD") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("AllowHighResolutionSFD", &re4t::cfg->bAllowHighResolutionSFD))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Allocate more memory for SFD movie files, and properly scale its resolution display above 512x336.");
						ArTextWrapped("Not tested beyond 1920x1080.");
					}

					// RaiseVertexAlloc
					if ((OptionsFilter.PassFilter("RaiseVertexAlloc") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("RaiseVertexAlloc", &re4t::cfg->bRaiseVertexAlloc))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Allocate more memory for some vertex buffers.");
						ArTextWrapped("This prevents a crash that can happen when playing with a high FOV.");
					}

					// RaiseInventoryAlloc
					if ((OptionsFilter.PassFilter("RaiseInventoryAlloc") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						if (ArCheckbox("RaiseInventoryAlloc", &re4t::cfg->bRaiseInventoryAlloc))
						{
							re4t::cfg->HasUnsavedChanges = true;
							NeedsToRestart = true;
						}

						ImGui_ItemSeparator();

						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						ArTextWrapped("Allocate more memory for the inventory screen, preventing crashes with high-poly models inside ss_pzzl.dat.");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Hotkeys)
			{
				float btn_size_x = 150 * esHook._cur_monitor_dpi;

				if (ImGui::BeginTable("HotkeysTop", 1, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui::TableNextColumn();

					ImGui_BeginBackground();
					ImGui::BeginGroup();
					ArTextWrapped("Key combinations for various re4_tweaks features.");
					ArTextWrapped("Most keys can be combined (requiring multiple to be pressed at the same time). To combine, hold one key and press another at the same time.");
					ArTextWrapped("(Press \"Save\" for changes to take effect.)");
					ImGui::EndGroup();
					ImGui_EndBackground();

					ImGui::EndTable();
				}

				ImGui::Dummy(ImVec2(0.0f, 10.0f));

				if (ImGui::BeginTable("Hotkeys", columnCount, ImGuiTableFlags_PadOuterX, ImVec2(ImGui::GetItemRectSize().x - 12, 0)))
				{
					ImGui_ColumnInit();

					// cfgMenu 
					if ((OptionsFilter.PassFilter("config menu") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ArTextWrapped("Key combination to open the re4_tweaks config menu");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(1);
						if (ImGui::Button(re4t::cfg->sConfigMenuKeyCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sConfigMenuKeyCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ArTextWrapped("Open config menu");
					}

					// Console
					if ((OptionsFilter.PassFilter("debug console") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ArTextWrapped("Key combination to open the re4_tweaks debug console");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(2);
						if (ImGui::Button(re4t::cfg->sConsoleKeyCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sConsoleKeyCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ArTextWrapped("Open console");
					}

					// Inventory rotate / flip
					if ((OptionsFilter.PassFilter("inventory rotate flip") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ArTextWrapped("Key bindings for rotating and flipping items in the inventory screen when using keyboard and mouse.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Rotate changes an item's inventory footprint (for example, 1x2 to 2x1). Flip changes only the 3D model orientation without changing its footprint.");
						ImGui::Spacing();
						ArBulletText("Key combinations not supported");
						ImGui::Spacing();

						ArTextWrapped("Rotate clockwise (changes footprint)");
						ImGui::PushID("RotateItem");
						if (ImGui::Button(re4t::cfg->sRotateItem.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sRotateItem, 0, NULL);
						}
						ImGui::PopID();
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));
						
						if (ImGui::BeginTable("inv flip", 2))
						{
							ImGui::TableNextColumn();
							ImGui::Spacing();

							// UP
							ArTextWrapped("Flip UP");
							ImGui::PushID(3);
							if (ImGui::Button(re4t::cfg->sFlipItemUp.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sFlipItemUp, 0, NULL);
							}
							ImGui::PopID();

							ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

							// DOWN
							ArTextWrapped("Flip DOWN");
							ImGui::PushID(4);
							if (ImGui::Button(re4t::cfg->sFlipItemDown.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sFlipItemDown, 0, NULL);
							}
							ImGui::PopID();

							ImGui::TableNextColumn();

							// LEFT
							ArTextWrapped("Flip LEFT");
							ImGui::PushID(5);
							if (ImGui::Button(re4t::cfg->sFlipItemLeft.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sFlipItemLeft, 0, NULL);
							}
							ImGui::PopID();

							ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

							// RIGHT
							ArTextWrapped("Flip RIGHT");
							ImGui::PushID(6);
							if (ImGui::Button(re4t::cfg->sFlipItemRight.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sFlipItemRight, 0, NULL);
							}
							ImGui::PopID();

							ImGui::EndTable();
						}
					}

					// QTE 
					if ((OptionsFilter.PassFilter("QTE") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ArTextWrapped("Key bindings for QTE keys when playing with keyboard and mouse.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Unlike the \"official\" way of rebinding keys through usrpInput.ini, this option also changes the on-screen prompt to properly match the selected key.");
						ArBulletText("Key combinations not supported");
						ImGui::Spacing();

						if (ImGui::BeginTable("qtekey", 2))
						{
							ImGui::TableNextColumn();
							ImGui::Spacing();

							// QTE1
							ArTextWrapped("QTE key 1");
							ImGui::PushID(7);
							if (ImGui::Button(re4t::cfg->sQTE_key_1.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sQTE_key_1, 0, NULL);
							}
							ImGui::PopID();

							ImGui::TableNextColumn();

							// QTE2
							ArTextWrapped("QTE key 2");
							ImGui::PushID(8);
							if (ImGui::Button(re4t::cfg->sQTE_key_2.c_str(), ImVec2(btn_size_x, 0)))
							{
								re4t::cfg->HasUnsavedChanges = true;
								CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyThread, &re4t::cfg->sQTE_key_2, 0, NULL);
							}
							ImGui::PopID();

							ImGui::EndTable();
						}
					}

					// Debug menu
					if ((OptionsFilter.PassFilter("debug menu") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ArTextWrapped("Key combination to make the \"tool menu\" debug menu appear.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("Requires EnableDebugMenu to be enabled.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(9);
						if (ImGui::Button(re4t::cfg->sDebugMenuKeyCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sDebugMenuKeyCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ArTextWrapped("Open debug menu");
					}

					// MouseTurningModifier
					if ((OptionsFilter.PassFilter("MouseTurningModifier") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ArTextWrapped("MouseTurning camera modifier.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ArTextWrapped("When holding this key combination, MouseTurning is temporarily activated/deactivated.");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(10);
						if (ImGui::Button(re4t::cfg->sMouseTurnModifierKeyCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sMouseTurnModifierKeyCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ArTextWrapped("MouseTurning modifier");
					}

					// JetSkiTricks 
					if ((OptionsFilter.PassFilter("JetSkiTricks") && OptionsFilter.IsActive()) || !OptionsFilter.IsActive())
					{
						ImGui_ColumnSwitch();

						ArTextWrapped("Key combination for jump tricks during Jet-ski sequence (normally RT+LT on controller)");
						ImGui::Dummy(ImVec2(10, 10 * esHook._cur_monitor_dpi));

						ImGui::PushID(11);
						if (ImGui::Button(re4t::cfg->sJetSkiTrickCombo.c_str(), ImVec2(btn_size_x, 0)))
						{
							re4t::cfg->HasUnsavedChanges = true;
							CreateThreadAutoClose(0, 0, (LPTHREAD_START_ROUTINE)&ImGui_SetHotkeyComboThread, &re4t::cfg->sJetSkiTrickCombo, 0, NULL);
						}
						ImGui::PopID();

						ImGui::SameLine();

						ArTextWrapped("Trick while riding Jet-ski");
					}

					ImGui_ColumnFinish();
					ImGui::EndTable();
				}
			}

			if (Tab == MenuTab::Trainer)
			{
				Trainer_RenderUI(columnCount);
			}

			ImGui::PopStyleVar();

			ImGui::EndChild();
		}

		//
		ImGui::End();
	}
}

void ShowCfgMenuTip()
{
	if (!bCfgMenuOpen)
	{
		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(ImVec2(20, viewport->Pos.y + 20));
		ImGui::SetNextWindowBgAlpha(0.5);

		ImGui::Begin("cfgMenuTip", nullptr, ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs |
			ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);

		std::string tooltip = std::string(MZ_TITLE ": Press ") + re4t::cfg->sConfigMenuKeyCombo.c_str() + std::string(" to open the configuration menu");

		ImGui::TextUnformatted(tooltip.data());

		ImGui::End();
	}
}
