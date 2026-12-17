#pragma once
#include "Language.h"

#include "ThemePreferences.h"
#include "TerminalFont.h"
#include "UILayout.h"
#include "BotDiet.h"
#include <cfloat>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace vlsui
{

inline void AddInterfaceFont(ImGuiIO& io)
{
	// Keep the ranges alive until the atlas is built, including punctuation used
	// by Russian labels. The stock Cyrillic range omits bullets and dashes.
	static ImVector<ImWchar> ranges;
	if (ranges.empty())
	{
		ImFontGlyphRangesBuilder builder;
		builder.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
		builder.AddText("• — – → …");
		builder.BuildRanges(&ranges);
	}
    ImFontConfig config;
    std::snprintf(config.Name, sizeof(config.Name), "Interface");
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.0f, &config, ranges.Data);
    const char* technicalPath = "C:\\Windows\\Fonts\\consola.ttf";
    std::error_code fontError;
    const bool technicalAvailable = std::filesystem::is_regular_file(technicalPath, fontError);
    if (technicalAvailable)
    {
        std::snprintf(config.Name, sizeof(config.Name), "Technical");
        io.Fonts->AddFontFromFileTTF(technicalPath, 14.0f, &config, ranges.Data);
    }
    AddTerminalFont(*io.Fonts, technicalAvailable ? technicalPath : "C:\\Windows\\Fonts\\segoeui.ttf", ranges.Data);
}

inline ImVec4 Accent() { return Palette().accent; }
inline ImVec4 AccentHovered() { return Palette().accentHovered; }
inline ImVec4 Success() { return Palette().success; }
inline ImVec4 Warning() { return Palette().warning; }
inline ImVec4 Muted() { return Palette().muted; }
inline ImVec4 Panel() { return Palette().panel; }

// Initialize layout spacing; theme-specific geometry/fonts are applied separately.
inline void InitializeTheme()
{
	ImGuiStyle& style = ImGui::GetStyle();
	style.WindowPadding = ImVec2(15.0f, 14.0f);
	style.FramePadding = ImVec2(10.0f, 7.0f);
	style.CellPadding = ImVec2(8.0f, 6.0f);
	style.ItemSpacing = ImVec2(8.0f, 8.0f);
	style.ItemInnerSpacing = ImVec2(7.0f, 5.0f);
	style.IndentSpacing = 18.0f;
	style.ScrollbarSize = 12.0f;
	style.GrabMinSize = 12.0f;
    ApplyTheme(GetTheme());
}

inline void PrepareToolWindow(const ImVec2& preferredSize, const ImVec2& minimumSize)
{
	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	const float margin = 24.0f;

	ImVec2 maximumSize = preferredSize;
	if (displaySize.x > margin * 2.0f)
		maximumSize.x = displaySize.x - margin * 2.0f;
	if (displaySize.y > margin * 2.0f)
		maximumSize.y = displaySize.y - margin * 2.0f;

	ImVec2 clampedMinimum = minimumSize;
	if (clampedMinimum.x > maximumSize.x)
		clampedMinimum.x = maximumSize.x;
	if (clampedMinimum.y > maximumSize.y)
		clampedMinimum.y = maximumSize.y;

	ImVec2 initialSize = preferredSize;
	if (initialSize.x > maximumSize.x)
		initialSize.x = maximumSize.x;
	if (initialSize.y > maximumSize.y)
		initialSize.y = maximumSize.y;
	if (initialSize.x < clampedMinimum.x)
		initialSize.x = clampedMinimum.x;
	if (initialSize.y < clampedMinimum.y)
		initialSize.y = clampedMinimum.y;

	ImGui::SetNextWindowSizeConstraints(clampedMinimum, maximumSize);
	ImGui::SetNextWindowSize(initialSize, ImGuiCond_Appearing);

	if (displaySize.x > 0.0f && displaySize.y > 0.0f)
	{
		ImGui::SetNextWindowPos(
			ImVec2(displaySize.x * 0.5f, displaySize.y * 0.5f),
			ImGuiCond_Appearing,
			ImVec2(0.5f, 0.5f));
	}
}

// Painted nameplate. It occupies unused space only and has no hit target.
inline void DrawHelix(float left, float right, float middle, float amplitude, unsigned tick)
{
    if (right - left < 48) return;
    auto* draw = ImGui::GetWindowDrawList();
    const auto green = ImGui::GetColorU32(Accent()), pink = ImGui::GetColorU32(Palette().runKey);
    const auto rung = ImGui::GetColorU32(ImGuiCol_Border);
    const float phase = (tick % 64) * (6.2831853f / 64);
    ImVec2 lastA, lastB;
    for (int i = 0; left + i*6 < right - 1; ++i)
    {
        const float x = left + i*6;
        const float dy = std::round(amplitude * std::sin(i*.36f + phase));
        const ImVec2 a(x,middle+dy), b(x,middle-dy);
        draw->AddLine(a,b,rung);
        if (i)
        {
            draw->AddLine(lastA,a,green,1.5f);
            draw->AddLine(lastB,b,pink,1.5f);
        }
        draw->AddRectFilled(ImVec2(x-1,a.y-1),ImVec2(x+2,a.y+2),green);
        draw->AddRectFilled(ImVec2(x-1,b.y-1),ImVec2(x+2,b.y+2),pink);
        lastA = a;
        lastB = b;
    }
}

inline void DrawFlightPlate(float left, float right, float middle, bool onTitle = false)
{
    if (right - left < 118) return;
    auto* draw = ImGui::GetWindowDrawList();
    const auto& p = Palette();
    const auto ink = ImGui::GetColorU32(p.desktop);
    if (!onTitle)
        draw->AddRectFilled(ImVec2(left,middle-12), ImVec2(right,middle+12), ImGui::GetColorU32(p.faceplate));
    for (int i = 0; i < 3; ++i)
    {
        const float y = middle - 7 + 5*i;
        draw->AddRectFilled(ImVec2(left+5,y), ImVec2(right-100,y+4), ImGui::GetColorU32(p.stripes[i]));
    }
    draw->AddText(ImVec2(right-93, middle-7), ink, Tr("БОРТ-86"));
    for (float x = right-36; x < right-6; x += 6)
        draw->AddRectFilled(ImVec2(x,middle-7), ImVec2(x+3,middle+7), ink);
}

inline void DrawSpectrPlate(float x, float end, float y)
{
    if (end-x < 112) return;
    auto* draw = ImGui::GetWindowDrawList();
    const auto ink = ImGui::GetColorU32(Panel());
    draw->AddRectFilled(ImVec2(x,y-10),ImVec2(end,y+10),ImGui::GetColorU32(Palette().faceplate));
    x += 4;
    for (const auto& stripe : Palette().stripes)
    {
        draw->AddQuadFilled(ImVec2(x+6,y-7),ImVec2(x+13,y-7),ImVec2(x+7,y+7),ImVec2(x,y+7),
            ImGui::GetColorU32(stripe));
        x += 9;
    }
    draw->AddText(ImVec2(x+8,y-7),ink,Tr("СПЕКТР-89"));
    if (end-x > 90)
        for (int dy = -6; dy <= 6; dy += 3)
            draw->AddRectFilled(ImVec2(x+80,y+dy),ImVec2(end-5,y+dy+1),ink);
}

inline void DrawPanelFrame(const char* title = nullptr)
{
    const auto origin = ImGui::GetWindowPos();
    const auto size = ImGui::GetWindowSize();
    const ImVec2 end(origin.x + size.x, origin.y + size.y);
    auto* draw = ImGui::GetWindowDrawList();
    draw->PushClipRectFullScreen();
    if (GetTheme().style.flightConsole)
    {
        draw->AddRect(ImVec2(origin.x+2,origin.y+2), ImVec2(end.x-2,end.y-2),
            ImGui::GetColorU32(Palette().chassis), 0, 0, 4);
        if (title)
            DrawFlightPlate(origin.x + ImGui::CalcTextSize(title,nullptr,true).x + 25,
                end.x - 35, origin.y + ImGui::GetFrameHeight()*.5f, true);
    }
    else draw->AddRect(ImVec2(origin.x + 3, origin.y + 3), ImVec2(end.x - 3, end.y - 3),
            ImGui::GetColorU32(ImGuiCol_Border));
    if (GetTheme().style.spectr)
    {
        if (title)
            DrawSpectrPlate(origin.x + ImGui::CalcTextSize(title,nullptr,true).x + 25,
                end.x - 35, origin.y + ImGui::GetFrameHeight()*.5f);
        draw->PopClipRect();
        return;
    }
    const auto scanline = ImGui::GetColorU32(Palette().scanline);
    for (float y = origin.y + 6; y < end.y - 3; y += 3)
        draw->AddRectFilled(ImVec2(origin.x + 4, y), ImVec2(end.x - 4, y + 1), scanline);
    draw->PopClipRect();
}

inline bool BeginToolWindow(const char* title, bool* open)
{
    if (!GetTheme().style.terminalPanels)
        return ImGui::Begin(title, open, ImGuiWindowFlags_NoCollapse);

    const bool plate = GetTheme().style.flightConsole || GetTheme().style.spectr;
    ImGui::PushStyleColor(ImGuiCol_TitleBg, plate ? Palette().faceplate : Palette().muted);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, plate ? Palette().faceplate : Accent());
    ImGui::PushStyleColor(ImGuiCol_Text, Panel());
    const bool visible = ImGui::Begin(title, open, ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleColor(3);
    if (visible) DrawPanelFrame(title);
    return visible;
}

inline void SectionTitle(const char* title, const char* hint = nullptr)
{
	ImGui::Spacing();
	if (GetTheme().style.phosphor)
		ImGui::TextColored(Accent(), ">> %s", title);
	else if (GetTheme().style.terminalPanels)
	{
		const auto start = ImGui::GetCursorScreenPos();
		ImGui::GetWindowDrawList()->AddRectFilled(start,
			ImVec2(start.x + ImGui::GetContentRegionAvail().x, start.y + ImGui::GetTextLineHeight()),
			ImGui::GetColorU32(Accent()));
		ImGui::TextColored(Panel(), " %s", title);
	}
	else ImGui::TextColored(Palette().sectionTitle, "%s", title);
	if (hint)
	{
		ImGui::PushStyleColor(ImGuiCol_Text, Muted());
		ImGui::TextWrapped("%s", hint);
		ImGui::PopStyleColor();
	}
	ImGui::Separator();
}

inline void DrawLanguageChoices()
{
    auto& state = Languages();
    for (size_t i = 0; i < state.choices.size(); ++i)
    {
        ImGui::PushID(state.choices[i].code.c_str());
        if (ImGui::Selectable(state.choices[i].name.c_str(), state.current == i))
            state.pending = i;
        if (state.current == i) ImGui::SetItemDefaultFocus();
        ImGui::PopID();
    }
}

inline void DrawLanguageMenu()
{
    const auto& state = Languages();
    SectionTitle(Tr("Язык"));
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##Language", state.choices[state.current].name.c_str()))
    {
        DrawLanguageChoices();
        ImGui::EndCombo();
    }
    if (state.saveFailed) ImGui::TextWrapped("%s", Tr("Не удалось сохранить язык."));
}

inline void DrawThemeMenu()
{
    SectionTitle(Tr("Оформление"));
    ImGui::TextUnformatted(Tr("Тема"));
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##Theme", ThemeName(GetTheme().id)))
    {
        for (auto id : BuiltinThemes)
        {
            const bool selected = GetTheme().id == id;
            const bool inverted = selected && GetTheme().style.terminalPanels;
            if (inverted)
            {
                ImGui::PushStyleColor(ImGuiCol_Header, Accent());
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered, AccentHovered());
                ImGui::PushStyleColor(ImGuiCol_HeaderActive, Palette().accentActive);
                ImGui::PushStyleColor(ImGuiCol_Text, Panel());
            }
            if (ImGui::Selectable(ThemeName(id), selected)) RequestTheme(id);
            if (inverted) ImGui::PopStyleColor(4);
            if (selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (ThemePreferenceSaveFailed())
        ImGui::TextWrapped(Tr("Не удалось сохранить тему. При следующем запуске выбор может не восстановиться."));
}

inline void DrawSpectrKey(bool selected)
{
    if (!GetTheme().style.spectr || !ImGui::IsItemVisible()) return;
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    auto* draw = ImGui::GetWindowDrawList();
    const auto shadow = ImGui::GetColorU32(Palette().desktop);
    if (selected || ImGui::IsItemActive())
        draw->AddRect(ImVec2(a.x+2,a.y+2),ImVec2(b.x-2,b.y-2),shadow);
    else
    {
        draw->AddRectFilled(ImVec2(b.x,a.y+3),ImVec2(b.x+3,b.y+3),shadow);
        draw->AddRectFilled(ImVec2(a.x+3,b.y),ImVec2(b.x,b.y+3),shadow);
    }
}

inline bool TextKey(const char* label, const ImVec2& size)
{
    const bool pressed = ImGui::Button(label, size);
    if (GetTheme().style.phosphor && ImGui::IsItemVisible())
    {
        const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const float gap = (b.x-a.x-ImGui::CalcTextSize(label,nullptr,true).x)*.5f;
        if (gap >= 10)
        {
            const auto ink = ImGui::GetColorU32(ImGuiCol_Text);
            const float y = (a.y+b.y-ImGui::GetFontSize())*.5f;
            ImGui::GetWindowDrawList()->AddText(ImVec2(a.x+gap-10,y),ink,"[");
            ImGui::GetWindowDrawList()->AddText(ImVec2(b.x-gap+3,y),ink,"]");
        }
    }
    return pressed;
}

inline bool ColoredButton(const char* label, const ImVec2& size, const ImVec4& color, bool latched = false)
{
	ImVec4 hovered(
		(color.x + 0.10f > 1.0f) ? 1.0f : color.x + 0.10f,
		(color.y + 0.10f > 1.0f) ? 1.0f : color.y + 0.10f,
		(color.z + 0.10f > 1.0f) ? 1.0f : color.z + 0.10f,
		color.w);
	ImVec4 active(color.x * 0.82f, color.y * 0.82f, color.z * 0.82f, color.w);

	if (GetTheme().style.terminalPanels) ImGui::PushStyleColor(ImGuiCol_Text, Panel());
	ImGui::PushStyleColor(ImGuiCol_Button, color);
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hovered);
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
	bool pressed = TextKey(label, size);
    DrawSpectrKey(latched);
    if (GetTheme().style.flightConsole && ImGui::IsItemVisible())
    {
        const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const bool down = latched || ImGui::IsItemActive();
        const auto light = ImGui::GetColorU32(ImGuiCol_Text, .28f);
        const auto shade = ImGui::GetColorU32(Panel());
        auto* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(ImVec2(a.x+1,a.y+1),ImVec2(b.x-1,a.y+3),down ? light : ImGui::GetColorU32(Palette().sectionTitle));
        draw->AddRectFilled(ImVec2(a.x+1,b.y-(down ? 2 : 4)),ImVec2(b.x-1,b.y-1),light);
        if (latched)
        {
            const float x = (a.x+b.x)*.5f;
            draw->AddRectFilled(ImVec2(x-12,a.y+2),ImVec2(x+12,a.y+7),shade);
            draw->AddRectFilled(ImVec2(x-11,a.y+3),ImVec2(x+11,a.y+6),ImGui::GetColorU32(Accent()));
        }
    }
	ImGui::PopStyleColor(3);
	if (GetTheme().style.terminalPanels) ImGui::PopStyleColor();
	return pressed;
}

inline bool PanelButton(const char* label, const ImVec2& size)
{
    if (GetTheme().style.flightConsole) return ColoredButton(label, size, Palette().faceplate);
    const bool pressed = TextKey(label, size);
    DrawSpectrKey(false);
    return pressed;
}

inline bool ModeButton(const char* label, bool selected, const ImVec2& size)
{
    if (GetTheme().style.flightConsole)
        return ColoredButton(label, size, selected ? Palette().latchedKey : Palette().faceplate, selected);
	if (selected)
	{
		if (GetTheme().style.terminalPanels) ImGui::PushStyleColor(ImGuiCol_Text, Panel());
		ImGui::PushStyleColor(ImGuiCol_Button, Accent());
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, AccentHovered());
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, Palette().accentActive);
	}

	bool pressed = TextKey(label, size);
    DrawSpectrKey(selected);

	if (selected)
	{
		ImGui::PopStyleColor(3);
		if (GetTheme().style.terminalPanels) ImGui::PopStyleColor();
	}

	return pressed;
}

inline void ItemTooltip(const char* text)
{
	if (ImGui::IsItemHovered())
	{
		ImGui::BeginTooltip();
		const float availableWidth = ImGui::GetIO().DisplaySize.x - 32.0f;
		const float preferredWidth = ImGui::GetFontSize() * 28.0f;
		ImGui::PushTextWrapPos(availableWidth < preferredWidth ? availableWidth : preferredWidth);
		ImGui::TextUnformatted(text);
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}

inline float HalfWidth()
{
	float width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
	return (width > 1.0f) ? width : 1.0f;
}

inline bool ProbabilitySlider(const char* label, int* perThousand, const char* explanation)
{
	// Display percentages, preserving the engine's existing 0..1000 values.
	ImGui::PushID(label);
	ImGui::TextWrapped("%s", label);
	ItemTooltip(explanation);
	ImGui::SetNextItemWidth(-1.0f);
	float percent = *perThousand / 10.0f;
	const bool changed = ImGui::SliderFloat("##Probability", &percent, 0.0f, 100.0f, "%.1f %%", ImGuiSliderFlags_AlwaysClamp);
	if (changed) *perThousand = (int)std::lround(percent * 10.0f);
	ItemTooltip(explanation);
	ImGui::PopID();
	return changed;
}

inline void IntegerSetting(const char* label, int* value, int minimum, int maximum, const char* format, const char* explanation)
{
	ImGui::PushID(label);
	ImGui::TextWrapped("%s", label);
	ItemTooltip(explanation);
	ImGui::SetNextItemWidth(-1.0f);
	ImGui::SliderInt("##Value", value, minimum, maximum, format, ImGuiSliderFlags_AlwaysClamp);
	ItemTooltip(explanation);
	ImGui::PopID();
}

inline ImU32 SpectrLevelColor(float level)
{
    return ImGui::GetColorU32(level < .55f ? Accent() : level < .8f ? Warning() : Palette().negativeConnection);
}

inline void DrawLevel(float fraction)
{
	if (!GetTheme().style.terminalPanels)
	{
		ImGui::ProgressBar(fraction, ImVec2(-1, 6), "");
		return;
	}
	const ImVec2 start = ImGui::GetCursorScreenPos();
	const float width = (std::max)(1.0f, ImGui::GetContentRegionAvail().x);
    if (GetTheme().style.phosphor)
    {
        const int n = std::clamp(int(width/7)-2, 1, 80);
        const int filled = int(std::round(std::clamp(fraction,0.f,1.f)*n));
        char level[82];
        level[0] = '[';
        std::fill_n(level+1, filled, '#');
        std::fill_n(level+1+filled, n-filled, '.');
        level[n+1] = ']';
        ImGui::TextUnformatted(level, level+n+2);
        return;
    }
	const int segments = (std::max)(1, (int)(width / 7));
	const float pitch = width / segments;
	const int filled = (int)std::round(std::clamp(fraction, 0.0f, 1.0f) * segments);
	auto* draw = ImGui::GetWindowDrawList();
	for (int i = 0; i < segments; ++i)
	{
		const auto color = GetTheme().style.spectr && i < filled ? SpectrLevelColor(float(i)/segments)
            : ImGui::GetColorU32(i < filled ? ImGuiCol_PlotHistogram : ImGuiCol_TableBorderLight);
		draw->AddRectFilled(ImVec2(start.x + i*pitch, start.y), ImVec2(start.x + (i+1)*pitch - 1, start.y + 6), color);
	}
	ImGui::Dummy(ImVec2(width, 6));
}

inline void DrawStatus(bool running)
{
	const ImVec4 color = running ? Success() : Warning();
	ImDrawList* drawList = ImGui::GetWindowDrawList();
	ImVec2 cursor = ImGui::GetCursorScreenPos();
	float radius = 4.5f;
	const float middle = cursor.y + ImGui::GetTextLineHeight() * .5f;
	if (GetTheme().style.terminalPanels)
		drawList->AddRectFilled(ImVec2(cursor.x, middle-radius), ImVec2(cursor.x+2*radius, middle+radius), ImGui::GetColorU32(color));
	else drawList->AddCircleFilled(ImVec2(cursor.x + radius, middle), radius, ImGui::ColorConvertFloat4ToU32(color));
	ImGui::Dummy(ImVec2(radius * 2.0f + 7.0f, 1.0f));
	ImGui::SameLine(0.0f, 0.0f);
	ImGui::TextColored(color, "%s", running ? Tr("Симуляция идет") : Tr("Пауза"));
}

inline void BeginWorkspaceWindow(const char* name, const Rect& rect)
{
	ImGui::SetNextWindowPos(ImVec2((float)rect.x, (float)rect.y));
	ImGui::SetNextWindowSize(ImVec2((float)rect.w, (float)rect.h));
	ImGui::Begin(name, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);
	if (GetTheme().style.terminalPanels) DrawPanelFrame();
}

struct HeaderActions
{
	bool seed = false, pause = false, step = false, saves = false;
};

inline HeaderActions DrawWorkspaceHeader(const WorkspaceLayout& layout,
	bool running, int& tpsLimit, int maxTPS, bool needsPopulation, unsigned tick)
{
	HeaderActions actions;
	BeginWorkspaceWindow("##WorkspaceHeader", layout.header);
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f, (36.0f - ImGui::GetFontSize()) * 0.5f));
	actions.seed = ModeButton(Tr("Заселить мир"), needsPopulation, ImVec2(layout.compact ? 125.0f : 155.0f, 36.0f));
	ItemTooltip(Tr("F1 · Добавить стартовую группу случайных ботов к текущему миру"));
	ImGui::SameLine();
	const ImVec2 runSize(layout.compact ? 98.0f : 108.0f, 36.0f);
	actions.pause = GetTheme().style.HasSignalConsole() ? ColoredButton(running ? Tr("ПАУЗА") : Tr("ПУСК"), runSize, Palette().runKey)
		: ModeButton(running ? Tr("Пауза") : Tr("Запустить"), !needsPopulation, runSize);
	ItemTooltip(Tr("Space / Pause · запуск и остановка симуляции"));
	ImGui::SameLine();
	ImGui::BeginDisabled(running);
	actions.step = PanelButton(Tr("Один шаг"), ImVec2(layout.compact ? 90.0f : 100.0f, 36.0f));
	ImGui::EndDisabled();
	ItemTooltip(Tr("Num + · шаг симуляции на паузе"));
	ImGui::SameLine();
	const float globeWidth = 36.0f;
	const float buttonWidth = layout.compact ? 115.0f : 145.0f;
	const float savesWidth = buttonWidth + ImGui::GetStyle().ItemSpacing.x + globeWidth;
	if (!layout.compact)
	{
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(Tr("Скорость"));
		ImGui::SameLine();
	}
	const float remaining = ImGui::GetContentRegionAvail().x - savesWidth - ImGui::GetStyle().ItemSpacing.x;
	ImGui::SetNextItemWidth((std::min)(240.0f, remaining));
	ImGui::SliderInt("##HeaderTPS", &tpsLimit, 0, maxTPS, Tr("%d тиков/с"));
	ItemTooltip(Tr("Лимит скорости симуляции. 0 — без ограничения. Ctrl + щелчок — ввести точное значение. Фактическая скорость показана внизу (TPS)."));
	ImGui::SameLine();
	if (GetTheme().style.flightConsole)
		DrawFlightPlate(ImGui::GetCursorScreenPos().x, ImGui::GetWindowPos().x + ImGui::GetWindowSize().x -
			ImGui::GetStyle().WindowPadding.x - savesWidth - 8, ImGui::GetCursorScreenPos().y + 18);
    if (GetTheme().style.spectr)
        DrawSpectrPlate(ImGui::GetCursorScreenPos().x, ImGui::GetWindowPos().x + ImGui::GetWindowSize().x -
            ImGui::GetStyle().WindowPadding.x - savesWidth - 8, ImGui::GetCursorScreenPos().y + 18);
    if (GetTheme().style.phosphor)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        const float end = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x - savesWidth - 8;
        const char* name = Tr("VLS / ФОСФОР-78");
        const float width = ImGui::CalcTextSize(name).x;
        if (end-pos.x > width+12)
            ImGui::GetWindowDrawList()->AddText(ImVec2((pos.x+end-width)*.5f,pos.y+11),ImGui::GetColorU32(Accent()),name);
    }
    if (GetTheme().style.geneticsLab)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        const float end = ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - ImGui::GetStyle().WindowPadding.x - savesWidth - 8;
        const float label = ImGui::CalcTextSize(Tr("ГЕНЕЗИС-88")).x;
        if (end - pos.x > label + 8)
            ImGui::GetWindowDrawList()->AddText(ImVec2(pos.x,pos.y+11),ImGui::GetColorU32(Accent()),Tr("ГЕНЕЗИС-88"));
        DrawHelix(pos.x + label + 12, end, pos.y + 18, 13, tick);
    }
	ImGui::SetCursorPosX(ImGui::GetWindowSize().x - ImGui::GetStyle().WindowPadding.x - savesWidth);
	actions.saves = PanelButton(Tr("Сохранения"), ImVec2(buttonWidth, 36.0f));
	ItemTooltip(Tr("Z · сохранение и загрузка миров и отдельных ботов"));
	ImGui::SameLine();
	if (PanelButton("##LanguageButton", ImVec2(globeWidth, 36.0f)))
		ImGui::OpenPopup("##Languages");
	const auto pos = ImGui::GetItemRectMin();
	const ImVec2 center(pos.x + globeWidth / 2, pos.y + 18);
	auto* draw = ImGui::GetWindowDrawList();
	const auto color = ImGui::GetColorU32(ImGuiCol_Text);
	draw->AddCircle(center, 10, color, 24, 1.5f);
	draw->AddBezierCubic({center.x, center.y - 10}, {center.x - 6, center.y - 7},
		{center.x - 6, center.y + 7}, {center.x, center.y + 10}, color, 1.5f);
	draw->AddBezierCubic({center.x, center.y - 10}, {center.x + 6, center.y - 7},
		{center.x + 6, center.y + 7}, {center.x, center.y + 10}, color, 1.5f);
	draw->AddLine({center.x - 10, center.y}, {center.x + 10, center.y}, color, 1.5f);
	ItemTooltip(Tr("Язык"));
	if (ImGui::BeginPopup("##Languages"))
	{
		DrawLanguageChoices();
		ImGui::EndPopup();
	}
	ImGui::PopStyleVar();
	ImGui::End();
	return actions;
}

inline int DrawWorkspaceTools(const WorkspaceLayout& layout, int tool, int& brush, int minimumBrush,
    const char* spawnBotName, bool& chooseBot)
{
	BeginWorkspaceWindow("##WorkspaceTools", layout.tools);
	ImGui::TextDisabled(Tr("МЫШЬ"));
	const char* names[] = {Tr("Выбор"), Tr("Удалить"), Tr("Камень"), Tr("Из файла"), Tr("Мутация")};
	const char* hints[] = {
		Tr("Нажмите на бота, чтобы изучить его"),
		Tr("Удалять объекты в области кисти"),
		Tr("Размещать камни в области кисти"),
		Tr("Выбрать сохранённого бота и размещать его копии в мире"),
		Tr("Мутировать ботов в области кисти")
	};
	const int order[] = {0, 2, 3, 4, 1};
	for (int value : order)
	{
		if (ModeButton(names[value], tool == value, ImVec2(-1.0f, 34.0f)))
		{
			if (value == 3 && !*spawnBotName)
				chooseBot = true;
			else
				tool = value;
		}
		ItemTooltip(hints[value]);
	}
	ImGui::Spacing();
	ImGui::Separator();
	if (tool == 3)
	{
		ImGui::TextDisabled(Tr("Бот:"));
		ImGui::TextWrapped("%s", *spawnBotName ? spawnBotName : Tr("Не выбран"));
		if (ImGui::Button(*spawnBotName ? Tr("Сменить…") : Tr("Выбрать…"), ImVec2(-1.0f, 30)))
			chooseBot = true;
		ImGui::TextWrapped(Tr("Нажмите на пустую клетку, чтобы добавить бота."));
	}
	else
	{
		ImGui::TextWrapped(Tr("Радиус кисти"));
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::SliderInt("##ToolBrush", &brush, minimumBrush, 50, "%d");
		ImGui::TextWrapped("%s", hints[tool]);
	}
	ImGui::End();
	return tool;
}

inline bool DrawEmptyWorld(const Rect& world)
{
	const float width = (world.w < 430) ? (float)world.w : 430.0f;
	const float height = (world.h < 230) ? (float)world.h : 230.0f;
	Rect card = {world.x + (world.w - (int)width) / 2, world.y + (world.h - (int)height) / 2,
		(int)width, (int)height};
	BeginWorkspaceWindow("##FirstPopulation", card);
	ImGui::TextWrapped(world.w < 300 ? Tr("Мир пока пуст") : Tr("Всё начинается с первой популяции"));
	ImGui::Spacing();
	ImGui::TextWrapped(world.w < 300 ? Tr("Создайте первую популяцию.") : Tr("Заселите мир случайными ботами, затем запустите симуляцию."));
	ImGui::Spacing();
	const bool seed = ColoredButton(Tr("Заселить мир"), ImVec2(-1.0f, 36.0f), Accent());
	ItemTooltip(Tr("F1 · существующие объекты и параметры мира сохраняются"));
	if (height >= 220.0f)
		ImGui::TextWrapped(Tr("Или откройте мир через «Сохранения»."));
	ImGui::End();
	return seed;
}

inline void DrawPopulationPreview(const float* values, int count, const ImVec2& size)
{
	if (count > 1)
	{
		ImGui::PushStyleColor(ImGuiCol_PlotLines, Success());
		ImGui::PlotLines("##PopulationPreview", values, count, 0, nullptr, 0.0f, FLT_MAX, size);
		ImGui::PopStyleColor();
	}
	else
	{
		ImGui::TextDisabled(Tr("Ожидание данных"));
		ItemTooltip(Tr("История популяции обновляется во время симуляции"));
	}
}

inline ImVec4 FeedingColor(FeedingType type)
{
	switch (type)
	{
	case FeedingType::Photosynthetic: return Success();
	case FeedingType::Predator: return Palette().predator;
	case FeedingType::Organic: return Palette().organicFeeder;
	case FeedingType::Mixed: return Palette().mixedFeeder;
	default: return Muted();
	}
}

inline void DrawFeedingTitle(int photosynthesis, int predation, int organics)
{
	const auto type = ClassifyFeeding(photosynthesis, predation, organics);
	ImGui::TextColored(FeedingColor(type), "%s", FeedingTypeName(type));
	ItemTooltip(Tr("Тип питания по учтённым источникам энергии. Нужны данные минимум о 20 единицах; "
		"один источник должен давать не менее 2/3, иначе питание смешанное. Тип может меняться. "
		"Яблоки и мёртвая органика учитываются вместе."));
}

inline void DrawFeedingSources(int photosynthesis, int predation, int organics)
{
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 3.0f));
	ImGui::TextDisabled(Tr("Фотосинтез: %i"), photosynthesis);
	ImGui::TextDisabled(Tr("Охота: %i"), predation);
	ImGui::TextDisabled(Tr("Органика и яблоки: %i"), organics);
	ImGui::PopStyleVar();
}

inline constexpr const char* DisplayModeNames[] = {"Родство", "Питание", "Энергия", "Без отрисовки"};

inline float DisplayModesWidth()
{
	float width = ImGui::GetStyle().ItemSpacing.x * 3.0f;
	for (const char* name : DisplayModeNames)
		width += ImGui::CalcTextSize(Tr(name)).x + ImGui::GetStyle().FramePadding.x * 2.0f;
	return width;
}

inline void DrawDisplayModes(int& renderMode, bool compact)
{
	ImGui::PushID("WorldDisplay");
	if (compact) ImGui::AlignTextToFramePadding();
	ImGui::TextDisabled(Tr("Режим просмотра"));
	if (compact) ImGui::SameLine();
	const char* hints[] = {
		Tr("Num 1 · Собственные цвета ботов и родственных линий"),
		Tr("Num 2 · Источники питания: красный — охота, зелёный — фотосинтез, синий — органика и яблоки"),
		Tr("Num 3 · Карта запаса энергии: от жёлтого (мало) к красному (много)"),
		Tr("Num 4 · Скрыть поле для ускорения расчёта; интерфейс продолжает работать")
	};
	for (int i = 0; i < 4; ++i)
	{
		if (i) ImGui::SameLine();
		if (ModeButton(Tr(DisplayModeNames[i]), renderMode == i, ImVec2(0.0f, 30.0f))) renderMode = i;
		ItemTooltip(hints[i]);
	}
	if (!compact)
	{
		if (renderMode == 1)
		{
			ImGui::TextColored(FeedingColor(FeedingType::Predator), Tr("Охота"));
			ImGui::SameLine();
			ImGui::TextColored(Success(), Tr("Фотосинтез"));
			ImGui::SameLine();
			ImGui::TextColored(FeedingColor(FeedingType::Organic), Tr("Органика"));
		}
		else if (renderMode == 2)
		{
			ImGui::TextColored(Palette().lowEnergy, Tr("Мало энергии"));
			ImGui::SameLine();
			ImGui::TextDisabled("→");
			ImGui::SameLine();
			ImGui::TextColored(FeedingColor(FeedingType::Predator), Tr("Много энергии"));
		}
		else ImGui::TextDisabled("%s", renderMode == 0 ? Tr("Цвета родственных линий") : Tr("Поле скрыто · интерфейс доступен"));
	}
	ImGui::PopID();
}

template <typename Preview>
inline void DrawWorkspaceFooter(const WorkspaceLayout& layout, const char* simulationMode, bool running,
	unsigned bots, unsigned objects, unsigned tick, unsigned tps, unsigned fps, int& renderMode,
	bool& showChart, Preview preview)
{
	BeginWorkspaceWindow("##WorkspaceFooter", layout.footer);
	if (layout.compact) DrawDisplayModes(renderMode, true);
	// These three groups share a baseline and must fit inside the shallow footer.
	ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 0.0f));
	if (ImGui::BeginTable("##WorkspaceStats", layout.compact ? 2 : 3, ImGuiTableFlags_SizingStretchProp))
	{
		ImGui::TableSetupColumn("##LiveMetrics", ImGuiTableColumnFlags_WidthFixed, layout.compact ? 275.0f : 300.0f);
		if (!layout.compact)
			ImGui::TableSetupColumn("##DisplayModes", ImGuiTableColumnFlags_WidthFixed, DisplayModesWidth());
		ImGui::TableSetupColumn("##Population", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);
		ImGui::Text(Tr("Боты: %u"), bots);
		ImGui::SameLine(140.0f);
		ImGui::Text(Tr("Шаг: %u"), tick);
		ImGui::TextDisabled(Tr("Объекты: %u"), objects);
		ImGui::SameLine(140.0f);
		ImGui::TextDisabled("%u TPS / %u FPS", tps, fps);
		DrawStatus(running);
		ImGui::SameLine();
		ImGui::TextDisabled("· %s", simulationMode);
		if (!layout.compact)
		{
			ImGui::TableSetColumnIndex(1);
			DrawDisplayModes(renderMode, false);
		}
		ImGui::TableSetColumnIndex(layout.compact ? 1 : 2);
		preview(ImVec2(-1.0f, 66.0f));
		ImGui::EndTable();
	}
	ImGui::PopStyleVar();
	ImGui::End();
}

}
