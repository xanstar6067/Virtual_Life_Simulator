#pragma once
#include "Language.h"

#include "imgui.h"
#include "implot.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace vlsui
{
// World/object colors describe simulation data and stay in the engines.
// Themes own presentation colors, widget geometry, font choice and graph style.
struct ThemePalette
{
    ImVec4 accent{.14f, .48f, .40f, 1}, accentHovered{.19f, .58f, .48f, 1}, accentActive{.10f, .38f, .32f, 1};
    ImVec4 success{.20f, .78f, .55f, 1}, warning{.96f, .62f, .24f, 1};
    ImVec4 danger{.54f, .22f, .19f, 1}, confirmation{.62f, .22f, .19f, 1};
    ImVec4 muted{.76f, .81f, .81f, 1}, panel{.10f, .14f, .15f, 1}, sectionTitle{.80f, .87f, .86f, 1};
    ImVec4 desktop{0, 0, 0, 1}, logBackground{.1f, .1f, .3f, 1};
    ImVec4 diagnostic{1, 0, 1, 1};
    ImVec4 predator{1, .48f, .43f, 1}, organicFeeder{.45f, .68f, 1, 1}, mixedFeeder{.85f, .71f, 1, 1};
    ImVec4 lowEnergy{1, .85f, .3f, 1}, apples{.94f, .77f, .34f, 1}, organics{.64f, .60f, .88f, 1};
    ImVec4 chartEvent{.70f, .77f, .77f, .55f};
    ImVec4 brainCanvas{.065f, .095f, .105f, 1}, positiveConnection{.90f, .48f, .38f, 1}, negativeConnection{.40f, .65f, .94f, 1};
    ImVec4 brainPulsePositive{1, .45f, .35f, 1}, brainPulseNegative{.4f, .65f, 1, 1};
    ImVec4 scanline{}, brainGrid{};
    ImVec4 faceplate{}, chassis{}, latchedKey{}, runKey{};
    std::array<ImVec4, 3> stripes{};
    std::array<ImVec4, 6> neuronTypes{{{.58f, .67f, .68f, 1}, {.88f, .70f, .39f, 1},
        {.32f, .77f, .62f, 1}, {.43f, .65f, .93f, 1}, {.84f, .87f, .88f, 1}, {.70f, .51f, .83f, 1}}};
};

enum class ThemeId { Custom, Dark, Light, Retro, Terminal, Flight, Genesis, Spectr, Phosphor };
inline constexpr ThemeId BuiltinThemes[] = {ThemeId::Dark, ThemeId::Light, ThemeId::Retro, ThemeId::Terminal,
    ThemeId::Flight, ThemeId::Genesis, ThemeId::Spectr, ThemeId::Phosphor};
enum class ThemeFont { Interface, Technical, Raster };

struct ThemeStyle
{
    float windowRounding = 10, childRounding = 8, frameRounding = 7, popupRounding = 8;
    float scrollbarRounding = 9, grabRounding = 6, tabRounding = 7;
    float windowBorder = 1, childBorder = 1, popupBorder = 1, frameBorder = 0;
    ThemeFont font = ThemeFont::Interface;
    bool squareNeurons = false, straightConnections = false, retroBrainEffects = false;
    bool terminalPanels = false, circuitGraph = false, flightConsole = false, geneticsLab = false, spectr = false;
    bool phosphor = false;
    bool HasSignalConsole() const { return flightConsole || geneticsLab || spectr || phosphor; }
    float neuronRadius = 8, connectionOpacity = .40f;
};

inline const char* ThemeName(ThemeId id)
{
    switch (id)
    {
    case ThemeId::Dark: return Tr("Тёмная");
    case ThemeId::Light: return Tr("Светлая");
    case ThemeId::Retro: return Tr("Ретрофутуризм");
    case ThemeId::Terminal: return Tr("Терминал 1984");
    case ThemeId::Spectr: return Tr("СПЕКТР-89");
    case ThemeId::Phosphor: return Tr("ФОСФОР-78");
    case ThemeId::Genesis: return Tr("ГЕНЕЗИС-88");
    case ThemeId::Flight: return Tr("БОРТ-86");
    default: return Tr("Другая");
    }
}

struct Theme
{
    ThemeId id = ThemeId::Custom;
    ThemePalette palette;
    ThemeStyle style;
    std::array<ImVec4, ImGuiCol_COUNT> imguiColors;
    std::array<ImVec4, ImPlotCol_COUNT> implotColors;
};

// Builds a complete value without requiring an ImGui/ImPlot context.
inline Theme MakeDefaultTheme()
{
    Theme theme;
    theme.id = ThemeId::Dark;
    ImGuiStyle gui;
    ImGui::StyleColorsDark(&gui);
    std::copy_n(gui.Colors, ImGuiCol_COUNT, theme.imguiColors.begin());
    ImPlotStyle plot;
    ImPlot::StyleColorsAuto(&plot);
    std::copy_n(plot.Colors, ImPlotCol_COUNT, theme.implotColors.begin());
    ImVec4* colors = theme.imguiColors.data();
    colors[ImGuiCol_Text] = ImVec4(0.92f, 0.94f, 0.97f, 1.00f);
    colors[ImGuiCol_TextDisabled] = theme.palette.muted;
    colors[ImGuiCol_WindowBg] = theme.palette.panel;
    colors[ImGuiCol_ChildBg] = ImVec4(0.085f, 0.12f, 0.13f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.10f, 0.14f, 0.15f, 1.00f);
    colors[ImGuiCol_Border] = ImVec4(0.22f, 0.28f, 0.29f, 0.75f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.14f, 0.19f, 0.20f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.27f, 0.28f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.23f, 0.33f, 0.32f, 1.00f);
    colors[ImGuiCol_TitleBg] = theme.palette.panel;
    colors[ImGuiCol_TitleBgActive] = theme.palette.panel;
    colors[ImGuiCol_TitleBgCollapsed] = theme.palette.panel;
    colors[ImGuiCol_MenuBarBg] = theme.palette.panel;
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.07f, 0.10f, 0.11f, 0.80f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.29f, 0.37f, 0.38f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.38f, 0.47f, 0.47f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = theme.palette.accent;
    colors[ImGuiCol_CheckMark] = theme.palette.accent;
    colors[ImGuiCol_SliderGrab] = theme.palette.accent;
    colors[ImGuiCol_SliderGrabActive] = theme.palette.accentHovered;
    colors[ImGuiCol_Button] = ImVec4(0.16f, 0.22f, 0.23f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.22f, 0.30f, 0.30f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.26f, 0.36f, 0.35f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.16f, 0.22f, 0.23f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.22f, 0.30f, 0.30f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.26f, 0.36f, 0.35f, 1.00f);
    colors[ImGuiCol_Separator] = ImVec4(0.22f, 0.28f, 0.29f, 0.80f);
    colors[ImGuiCol_SeparatorHovered] = theme.palette.accent;
    colors[ImGuiCol_SeparatorActive] = theme.palette.accentHovered;
    colors[ImGuiCol_ResizeGrip] = ImVec4(0.22f, 0.62f, 0.48f, 0.25f);
    colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.22f, 0.62f, 0.48f, 0.65f);
    colors[ImGuiCol_ResizeGripActive] = theme.palette.accent;
    colors[ImGuiCol_Tab] = ImVec4(0.12f, 0.17f, 0.18f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.22f, 0.30f, 0.30f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.16f, 0.30f, 0.27f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.10f, 0.14f, 0.15f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.15f, 0.23f, 0.23f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.14f, 0.20f, 0.21f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.22f, 0.28f, 0.29f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.19f, 0.25f, 0.26f, 1.00f);
    colors[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.14f, 0.20f, 0.21f, 0.45f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.22f, 0.62f, 0.48f, 0.35f);
    colors[ImGuiCol_NavHighlight] = theme.palette.accent;
    colors[ImGuiCol_PlotHistogram] = theme.palette.success;
    return theme;
}

inline Theme MakeLightTheme()
{
    Theme theme = MakeDefaultTheme();
    theme.id = ThemeId::Light;
    auto& p = theme.palette;
    p.accent = ImVec4(.69f, .86f, .78f, 1);
    p.accentHovered = ImVec4(.61f, .81f, .72f, 1);
    p.accentActive = ImVec4(.55f, .76f, .66f, 1);
    p.success = ImVec4(.08f, .40f, .27f, 1);
    p.warning = ImVec4(.55f, .30f, .02f, 1);
    p.danger = ImVec4(.93f, .73f, .70f, 1);
    p.confirmation = ImVec4(.92f, .68f, .65f, 1);
    p.muted = ImVec4(.35f, .42f, .41f, 1);
    p.panel = ImVec4(.98f, .985f, .97f, 1);
    p.sectionTitle = ImVec4(.17f, .32f, .28f, 1);
    p.desktop = ImVec4(.87f, .91f, .89f, 1);
    p.logBackground = ImVec4(.92f, .95f, .98f, 1);
    p.diagnostic = ImVec4(.48f, .18f, .59f, 1);
    p.predator = ImVec4(.72f, .20f, .17f, 1);
    p.organicFeeder = ImVec4(.13f, .35f, .68f, 1);
    p.mixedFeeder = ImVec4(.48f, .25f, .67f, 1);
    p.lowEnergy = ImVec4(.55f, .38f, .02f, 1);
    p.apples = ImVec4(.58f, .41f, .03f, 1);
    p.organics = ImVec4(.45f, .32f, .62f, 1);
    p.chartEvent = ImVec4(.25f, .35f, .32f, .55f);
    p.brainCanvas = ImVec4(.94f, .96f, .94f, 1);
    p.positiveConnection = ImVec4(.72f, .24f, .16f, 1);
    p.negativeConnection = ImVec4(.13f, .36f, .72f, 1);
    p.neuronTypes = {{{.36f, .45f, .44f, 1}, {.63f, .43f, .12f, 1},
        {.10f, .48f, .33f, 1}, {.17f, .39f, .71f, 1}, {.23f, .30f, .29f, 1}, {.51f, .29f, .65f, 1}}};

    ImGuiStyle gui;
    ImGui::StyleColorsLight(&gui);
    std::copy_n(gui.Colors, ImGuiCol_COUNT, theme.imguiColors.begin());
    auto* c = theme.imguiColors.data();
    c[ImGuiCol_Text] = ImVec4(.12f, .19f, .17f, 1);
    c[ImGuiCol_TextDisabled] = p.muted;
    c[ImGuiCol_WindowBg] = c[ImGuiCol_PopupBg] = p.panel;
    c[ImGuiCol_ChildBg] = ImVec4(.94f, .96f, .94f, 1);
    c[ImGuiCol_Border] = ImVec4(.70f, .77f, .73f, 1);
    c[ImGuiCol_FrameBg] = ImVec4(.88f, .93f, .90f, 1);
    c[ImGuiCol_FrameBgHovered] = ImVec4(.80f, .88f, .83f, 1);
    c[ImGuiCol_FrameBgActive] = ImVec4(.73f, .84f, .77f, 1);
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgCollapsed] = p.panel;
    c[ImGuiCol_TitleBgActive] = c[ImGuiCol_MenuBarBg] = ImVec4(.88f, .93f, .90f, 1);
    c[ImGuiCol_ScrollbarBg] = ImVec4(.91f, .94f, .92f, 1);
    c[ImGuiCol_ScrollbarGrab] = ImVec4(.58f, .68f, .62f, 1);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(.45f, .59f, .51f, 1);
    c[ImGuiCol_ScrollbarGrabActive] = p.success;
    c[ImGuiCol_CheckMark] = c[ImGuiCol_SliderGrab] = p.success;
    c[ImGuiCol_SliderGrabActive] = ImVec4(.05f, .31f, .20f, 1);
    c[ImGuiCol_Button] = c[ImGuiCol_Header] = ImVec4(.85f, .91f, .87f, 1);
    c[ImGuiCol_ButtonHovered] = c[ImGuiCol_HeaderHovered] = p.accentHovered;
    c[ImGuiCol_ButtonActive] = c[ImGuiCol_HeaderActive] = p.accentActive;
    c[ImGuiCol_Separator] = c[ImGuiCol_TableBorderStrong] = ImVec4(.70f, .77f, .73f, 1);
    c[ImGuiCol_SeparatorHovered] = c[ImGuiCol_SeparatorActive] = p.success;
    c[ImGuiCol_ResizeGrip] = ImVec4(.10f, .43f, .30f, .20f);
    c[ImGuiCol_ResizeGripHovered] = ImVec4(.10f, .43f, .30f, .50f);
    c[ImGuiCol_ResizeGripActive] = p.success;
    c[ImGuiCol_Tab] = c[ImGuiCol_TabUnfocused] = ImVec4(.88f, .93f, .90f, 1);
    c[ImGuiCol_TabHovered] = p.accentHovered;
    c[ImGuiCol_TabActive] = c[ImGuiCol_TabUnfocusedActive] = p.accent;
    c[ImGuiCol_TableHeaderBg] = ImVec4(.84f, .90f, .86f, 1);
    c[ImGuiCol_TableBorderLight] = ImVec4(.80f, .85f, .82f, 1);
    c[ImGuiCol_TableRowBgAlt] = ImVec4(.20f, .42f, .31f, .06f);
    c[ImGuiCol_TextSelectedBg] = ImVec4(.18f, .55f, .37f, .25f);
    c[ImGuiCol_NavHighlight] = p.success;
    c[ImGuiCol_PlotLines] = c[ImGuiCol_PlotHistogram] = p.success;
    return theme;
}

// Inspired by the pre-redesign neural display (before f7452c5): black canvas,
// square yellow I/O nodes, straight red/blue connections. Keep the current editor.
inline Theme MakeRetroTheme()
{
    Theme theme = MakeDefaultTheme();
    theme.id = ThemeId::Retro;
    auto& shape = theme.style;
    shape.windowRounding = shape.childRounding = shape.frameRounding = shape.popupRounding = 0;
    shape.scrollbarRounding = shape.grabRounding = shape.tabRounding = 0;
    shape.frameBorder = 1;
    shape.font = ThemeFont::Technical;
    shape.squareNeurons = shape.straightConnections = shape.retroBrainEffects = true;
    shape.neuronRadius = 12;
    shape.connectionOpacity = .90f;
    auto& p = theme.palette;
    p.accent = ImVec4(.12f, .29f, .30f, 1);
    p.accentHovered = ImVec4(.17f, .39f, .40f, 1);
    p.accentActive = ImVec4(.20f, .47f, .44f, 1);
    p.panel = ImVec4(.025f, .045f, .055f, 1);
    p.muted = ImVec4(.55f, .70f, .68f, 1);
    p.sectionTitle = ImVec4(.45f, .91f, .80f, 1);
    p.success = ImVec4(.36f, .90f, .63f, 1);
    p.warning = ImVec4(1, .71f, .26f, 1);
    p.desktop = ImVec4(.008f, .015f, .02f, 1);
    p.logBackground = ImVec4(.015f, .028f, .035f, 1);
    p.brainCanvas = ImVec4(0, 0, 0, 1);
    p.positiveConnection = ImVec4(.73f, .06f, .06f, 1);
    p.negativeConnection = ImVec4(.06f, .16f, .85f, 1);
    p.neuronTypes = {{{.59f, .59f, .59f, 1}, {.92f, .92f, 0, 1}, {.92f, .92f, 0, 1},
        {.08f, .22f, .90f, 1}, {1, 1, 1, 1}, {.70f, .08f, .70f, 1}}};
    auto* c = theme.imguiColors.data();
    c[ImGuiCol_Text] = ImVec4(.82f, .92f, .87f, 1);
    c[ImGuiCol_TextDisabled] = p.muted;
    c[ImGuiCol_WindowBg] = c[ImGuiCol_PopupBg] = p.panel;
    c[ImGuiCol_ChildBg] = p.logBackground;
    c[ImGuiCol_Border] = c[ImGuiCol_Separator] = ImVec4(.22f, .46f, .44f, 1);
    c[ImGuiCol_FrameBg] = ImVec4(.035f, .09f, .10f, 1);
    c[ImGuiCol_FrameBgHovered] = p.accent;
    c[ImGuiCol_FrameBgActive] = p.accentHovered;
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgCollapsed] = p.panel;
    c[ImGuiCol_TitleBgActive] = c[ImGuiCol_MenuBarBg] = ImVec4(.06f, .15f, .16f, 1);
    c[ImGuiCol_ScrollbarBg] = p.panel;
    c[ImGuiCol_ScrollbarGrab] = p.accent;
    c[ImGuiCol_ScrollbarGrabHovered] = p.accentHovered;
    c[ImGuiCol_ScrollbarGrabActive] = p.sectionTitle;
    c[ImGuiCol_CheckMark] = c[ImGuiCol_SliderGrab] = p.sectionTitle;
    c[ImGuiCol_SliderGrabActive] = p.success;
    c[ImGuiCol_Button] = c[ImGuiCol_Header] = ImVec4(.05f, .13f, .14f, 1);
    c[ImGuiCol_ButtonHovered] = c[ImGuiCol_HeaderHovered] = p.accentHovered;
    c[ImGuiCol_ButtonActive] = c[ImGuiCol_HeaderActive] = p.accentActive;
    c[ImGuiCol_SeparatorHovered] = c[ImGuiCol_SeparatorActive] = p.sectionTitle;
    c[ImGuiCol_ResizeGrip] = c[ImGuiCol_ResizeGripHovered] = p.accentHovered;
    c[ImGuiCol_ResizeGripActive] = p.sectionTitle;
    c[ImGuiCol_Tab] = c[ImGuiCol_TabUnfocused] = c[ImGuiCol_FrameBg];
    c[ImGuiCol_TabHovered] = p.accentHovered;
    c[ImGuiCol_TabActive] = c[ImGuiCol_TabUnfocusedActive] = p.accent;
    c[ImGuiCol_TableHeaderBg] = c[ImGuiCol_FrameBg];
    c[ImGuiCol_TableBorderStrong] = c[ImGuiCol_Border];
    c[ImGuiCol_TableBorderLight] = ImVec4(.13f, .27f, .27f, 1);
    c[ImGuiCol_TableRowBgAlt] = ImVec4(.09f, .23f, .22f, .30f);
    c[ImGuiCol_TextSelectedBg] = ImVec4(.20f, .70f, .55f, .35f);
    c[ImGuiCol_NavHighlight] = p.sectionTitle;
    c[ImGuiCol_PlotLines] = c[ImGuiCol_PlotHistogram] = p.success;
    return theme;
}

inline Theme MakeRasterTheme(ThemeId id)
{
    const bool flight = id == ThemeId::Flight;
    const bool lab = id == ThemeId::Genesis;
    Theme theme = MakeRetroTheme();
    theme.id = id;
    auto& style = theme.style;
    style.flightConsole = flight;
    style.geneticsLab = lab;
    style.spectr = id == ThemeId::Spectr;
    style.phosphor = id == ThemeId::Phosphor;
    style.font = ThemeFont::Raster;
    style.terminalPanels = style.circuitGraph = true;
    style.straightConnections = lab;
    style.neuronRadius = style.spectr ? 15.f : 13.f;
    style.connectionOpacity = .60f;

    struct RasterColors { ImVec4 glass, beam, bright, line, faint, key, hover, pressed; };
    const RasterColors labColors{
        ImVec4(.012f,.067f,.051f,1), ImVec4(.384f,1,.624f,1),
        ImVec4(.86f,1,.87f,1), ImVec4(.204f,.506f,.357f,1),
        ImVec4(.063f,.20f,.14f,1), ImVec4(.031f,.118f,.086f,1),
        ImVec4(.08f,.28f,.18f,1), ImVec4(.12f,.37f,.24f,1)};
    const RasterColors flightColors{
        ImVec4(.016f,.094f,.153f,1), ImVec4(.463f,.965f,.886f,1),
        ImVec4(.86f,1,.96f,1), ImVec4(.24f,.46f,.52f,1),
        ImVec4(.09f,.23f,.30f,1), ImVec4(.05f,.19f,.25f,1),
        ImVec4(.10f,.30f,.39f,1), ImVec4(.14f,.38f,.42f,1)};
    const RasterColors terminalColors{
        ImVec4(.063f,.043f,.020f,1), ImVec4(1,.694f,.243f,1),
        ImVec4(1,.83f,.51f,1), ImVec4(.59f,.38f,.12f,1),
        ImVec4(.32f,.20f,.065f,1), ImVec4(.12f,.078f,.028f,1),
        ImVec4(.25f,.15f,.04f,1), ImVec4(.37f,.21f,.04f,1)};
    const RasterColors spectrColors{
        ImVec4(.035f,.078f,.392f,1), ImVec4(.345f,.98f,1,1),
        ImVec4(1,.992f,.918f,1), ImVec4(.60f,.706f,1,1),
        ImVec4(.13f,.21f,.57f,1), ImVec4(.161f,.239f,.706f,1),
        ImVec4(.23f,.35f,.86f,1), ImVec4(.32f,.27f,.76f,1)};
    const RasterColors phosphorColors{
        ImVec4(.012f,.070f,.031f,1), ImVec4(.51f,1,.57f,1),
        ImVec4(.73f,1,.74f,1), ImVec4(.21f,.62f,.29f,1),
        ImVec4(.04f,.21f,.09f,1), ImVec4(.018f,.105f,.047f,1),
        ImVec4(.055f,.29f,.117f,1), ImVec4(.09f,.39f,.16f,1)};
    const auto& [glass, beam, bright, line, faint, key, hover, pressed] =
        style.phosphor ? phosphorColors : style.spectr ? spectrColors : lab ? labColors : flight ? flightColors : terminalColors;
    auto& p = theme.palette;
    p.panel = p.brainCanvas = p.logBackground = glass;
    p.accent = beam;
    p.accentHovered = p.sectionTitle = bright;
    if (style.phosphor)
    {
        style.frameBorder = 0;
        p.desktop = ImVec4(.004f,.035f,.016f,1);
        p.muted = ImVec4(.35f,.78f,.43f,1);
        p.accentActive = p.success = p.apples = p.positiveConnection = beam;
        p.runKey = p.danger = p.confirmation = p.warning = p.diagnostic = p.predator = bright;
        p.lowEnergy = p.organicFeeder = p.negativeConnection = p.muted;
        p.organics = line;
        p.mixedFeeder = ImVec4(.22f,.93f,.34f,1);
        p.chartEvent = ImVec4(beam.x,beam.y,beam.z,.65f);
        p.brainPulsePositive = p.brainPulseNegative = bright;
        p.neuronTypes.fill(beam);
        p.scanline = ImVec4(.2f,1,.3f,.024f);
    }
    else if (style.spectr)
    {
        p.desktop = ImVec4(.008f,.02f,.17f,1);
        p.faceplate = bright;
        p.stripes = {ImVec4(1,.22f,.28f,1), ImVec4(1,.59f,.14f,1), key};
        p.accentActive = p.success = p.positiveConnection = beam;
        p.muted = ImVec4(.69f,.81f,1,1);
        p.warning = p.runKey = p.apples = ImVec4(1,.922f,.294f,1);
        p.negativeConnection = p.diagnostic = p.lowEnergy = ImVec4(1,.459f,.694f,1);
        p.danger = p.confirmation = p.predator = ImVec4(1,.47f,.38f,1);
        p.organicFeeder = p.muted;
        p.organics = p.mixedFeeder = ImVec4(.82f,.62f,1,1);
        p.chartEvent = ImVec4(1,.922f,.294f,.65f);
        p.brainPulsePositive = p.brainPulseNegative = bright;
        p.neuronTypes.fill(bright);
        p.brainGrid = ImVec4(.094f,.157f,.51f,1);
    }
    else if (lab)
    {
        p.desktop = ImVec4(.008f,.035f,.023f,1);
        p.accentActive = p.success = beam;
        p.muted = ImVec4(.55f,.81f,.65f,1);
        p.runKey = p.warning = p.lowEnergy = ImVec4(1,.53f,.81f,1);
        p.danger = p.confirmation = p.predator = ImVec4(1,.46f,.40f,1);
        p.diagnostic = p.apples = ImVec4(.94f,.91f,.42f,1);
        p.organicFeeder = ImVec4(.43f,.85f,1,1);
        p.organics = p.mixedFeeder = ImVec4(.78f,.66f,1,1);
        p.chartEvent = ImVec4(1,.53f,.81f,.65f);
        p.positiveConnection = beam;
        p.negativeConnection = p.muted;
        p.brainPulsePositive = p.brainPulseNegative = bright;
        p.neuronTypes = {beam, bright, bright, beam, beam, beam};
        p.scanline = ImVec4(0,0,0,.10f);
        p.brainGrid = ImVec4(.043f,.145f,.102f,1);
    }
    else if (flight)
    {
        p.desktop = ImVec4(.07f,.12f,.16f,1);
        p.faceplate = ImVec4(.83f,.84f,.78f,1);
        p.chassis = ImVec4(.32f,.39f,.42f,1);
        p.latchedKey = ImVec4(.62f,.80f,.77f,1);
        p.runKey = ImVec4(1,.53f,.30f,1);
        p.stripes = {ImVec4(.74f,.26f,.16f,1), ImVec4(.93f,.44f,.16f,1), ImVec4(.91f,.66f,.20f,1)};
        p.accentActive = p.success = beam;
        p.muted = ImVec4(.55f,.76f,.81f,1);
        p.warning = p.lowEnergy = ImVec4(1,.68f,.33f,1);
        p.danger = p.confirmation = p.predator = ImVec4(1,.49f,.41f,1);
        p.diagnostic = p.apples = ImVec4(1,.85f,.48f,1);
        p.organicFeeder = ImVec4(.45f,.77f,1,1);
        p.organics = p.mixedFeeder = ImVec4(.77f,.68f,1,1);
        p.chartEvent = ImVec4(.82f,.92f,1,.65f);
        p.positiveConnection = beam;
        p.negativeConnection = p.muted;
        p.brainPulsePositive = p.brainPulseNegative = ImVec4(1,.97f,.79f,1);
        p.neuronTypes = {beam, bright, bright, beam, beam, beam};
        p.scanline = ImVec4(0,0,0,.10f);
        p.brainGrid = ImVec4(.047f,.173f,.231f,1);
    }
    else
    {
        p.desktop = ImVec4(.027f, .016f, .006f, 1);
        p.accentActive = ImVec4(.85f, .54f, .15f, 1);
        p.muted = ImVec4(.82f, .585f, .29f, 1);
        p.success = ImVec4(1, .88f, .60f, 1);
        p.danger = p.confirmation = p.warning = p.predator = ImVec4(1, .47f, .20f, 1);
        p.diagnostic = p.lowEnergy = bright;
        p.apples = p.organicFeeder = ImVec4(1, .64f, .10f, 1);
        p.organics = p.mixedFeeder = ImVec4(.80f, .41f, .16f, 1);
        p.chartEvent = ImVec4(1, .81f, .47f, .65f);
        p.positiveConnection = beam;
        p.negativeConnection = ImVec4(1, .54f, .16f, 1);
        p.brainPulsePositive = p.brainPulseNegative = ImVec4(1, .94f, .74f, 1);
        p.neuronTypes = {beam, bright, bright, p.warning, p.success, p.apples};
        p.scanline = ImVec4(1, .6f, .15f, .027f);
        p.brainGrid = faint;
    }

    auto& c = theme.imguiColors;
    c[ImGuiCol_Text] = (flight || style.spectr) ? bright : beam;
    c[ImGuiCol_TextDisabled] = p.muted;
    c[ImGuiCol_WindowBg] = c[ImGuiCol_ChildBg] = c[ImGuiCol_PopupBg] = glass;
    c[ImGuiCol_Border] = c[ImGuiCol_Separator] = line;
    c[ImGuiCol_FrameBg] = c[ImGuiCol_Button] = c[ImGuiCol_Header] = key;
    c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_ButtonHovered] = c[ImGuiCol_HeaderHovered] = hover;
    c[ImGuiCol_FrameBgActive] = c[ImGuiCol_ButtonActive] = c[ImGuiCol_HeaderActive] = pressed;
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = c[ImGuiCol_TitleBgCollapsed] = faint;
    c[ImGuiCol_MenuBarBg] = c[ImGuiCol_ScrollbarBg] = key;
    c[ImGuiCol_ScrollbarGrab] = line;
    c[ImGuiCol_ScrollbarGrabHovered] = p.muted;
    c[ImGuiCol_ScrollbarGrabActive] = c[ImGuiCol_CheckMark] = bright;
    c[ImGuiCol_SliderGrab] = line;
    c[ImGuiCol_SliderGrabActive] = p.muted;
    c[ImGuiCol_SeparatorHovered] = c[ImGuiCol_SeparatorActive] = beam;
    c[ImGuiCol_ResizeGrip] = line;
    c[ImGuiCol_ResizeGripHovered] = c[ImGuiCol_ResizeGripActive] = beam;
    c[ImGuiCol_Tab] = c[ImGuiCol_TabUnfocused] = key;
    c[ImGuiCol_TabHovered] = hover;
    c[ImGuiCol_TabActive] = c[ImGuiCol_TabUnfocusedActive] = pressed;
    c[ImGuiCol_TableHeaderBg] = faint;
    c[ImGuiCol_TableBorderStrong] = line;
    c[ImGuiCol_TableBorderLight] = faint;
    c[ImGuiCol_TableRowBgAlt] = key;
    c[ImGuiCol_TextSelectedBg] = pressed;
    c[ImGuiCol_NavHighlight] = c[ImGuiCol_DragDropTarget] = bright;
    c[ImGuiCol_PlotLines] = c[ImGuiCol_PlotHistogram] = beam;
    c[ImGuiCol_PlotLinesHovered] = c[ImGuiCol_PlotHistogramHovered] = bright;
    theme.implotColors[ImPlotCol_PlotBg] = glass;
    theme.implotColors[ImPlotCol_AxisGrid] = faint;
    theme.implotColors[ImPlotCol_Selection] = bright;
    return theme;
}

inline Theme MakeTerminalTheme() { return MakeRasterTheme(ThemeId::Terminal); }
inline Theme MakeFlightTheme() { return MakeRasterTheme(ThemeId::Flight); }

inline Theme MakeGenesisTheme() { return MakeRasterTheme(ThemeId::Genesis); }

inline Theme MakeSpectrTheme() { return MakeRasterTheme(ThemeId::Spectr); }
inline Theme MakePhosphorTheme() { return MakeRasterTheme(ThemeId::Phosphor); }
inline Theme MakeBuiltinTheme(ThemeId id)
{
    if (id == ThemeId::Phosphor) return MakePhosphorTheme();
    if (id == ThemeId::Spectr) return MakeSpectrTheme();
    if (id == ThemeId::Genesis) return MakeGenesisTheme();
    if (id == ThemeId::Flight) return MakeFlightTheme();
    if (id == ThemeId::Terminal) return MakeTerminalTheme();
    if (id == ThemeId::Light) return MakeLightTheme();
    if (id == ThemeId::Retro) return MakeRetroTheme();
    return MakeDefaultTheme();
}

inline void ApplyThemeStyle(const ThemeStyle& theme)
{
    if (!ImGui::GetCurrentContext()) return;
    auto& style = ImGui::GetStyle();
    style.WindowRounding = theme.windowRounding;
    style.ChildRounding = theme.childRounding;
    style.FrameRounding = theme.frameRounding;
    style.PopupRounding = theme.popupRounding;
    style.ScrollbarRounding = theme.scrollbarRounding;
    style.GrabRounding = theme.grabRounding;
    style.TabRounding = theme.tabRounding;
    style.WindowBorderSize = theme.windowBorder;
    style.ChildBorderSize = theme.childBorder;
    style.PopupBorderSize = theme.popupBorder;
    style.FrameBorderSize = theme.frameBorder;
    auto& io = ImGui::GetIO();
    const char* name = theme.font == ThemeFont::Raster ? "Raster" :
        theme.font == ThemeFont::Technical ? "Technical" : "Interface";
    io.FontDefault = nullptr;
    for (const auto& config : io.Fonts->ConfigData)
        if (!std::strcmp(config.Name, name)) io.FontDefault = config.DstFont;
    // Missing optional technical font falls back to the first interface font.
}

namespace detail
{
inline Theme& ThemeStorage()
{
    static Theme theme = MakeDefaultTheme();
    return theme;
}
}

inline const Theme& GetTheme() { return detail::ThemeStorage(); }
inline const ThemePalette& Palette() { return GetTheme().palette; }

// Call on the UI thread between frames, outside any PushStyleColor scope.
// The application owns a copy: callers may release their theme after applying it.
// Selection survives engine switches and context recreation; it is not world state.
inline void ApplyTheme(const Theme& theme)
{
    detail::ThemeStorage() = theme;
    ApplyThemeStyle(theme.style);
    if (ImGui::GetCurrentContext())
        std::copy(theme.imguiColors.begin(), theme.imguiColors.end(), ImGui::GetStyle().Colors);
    if (ImPlot::GetCurrentContext())
        std::copy(theme.implotColors.begin(), theme.implotColors.end(), ImPlot::GetStyle().Colors);
}
namespace detail
{
inline ThemeId pendingTheme = ThemeId::Custom;
}

// The menu queues its choice while ImGui has active windows/style scopes.
// Commit it before clearing the next SDL frame so the entire frame agrees.
inline void RequestTheme(ThemeId id)
{
    for (auto builtin : BuiltinThemes)
        if (id == builtin) detail::pendingTheme = id;
}
inline bool ApplyPendingTheme()
{
    const auto id = detail::pendingTheme;
    detail::pendingTheme = ThemeId::Custom;
    if (id == ThemeId::Custom) return false;
    ApplyTheme(MakeBuiltinTheme(id));
    return true;
}

} // namespace vlsui
