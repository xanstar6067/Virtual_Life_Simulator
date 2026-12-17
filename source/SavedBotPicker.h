#pragma once
#include "Language.h"

#include "UITheme.h"
#include "SimulationMode.h"
#include <filesystem>
#include <string>

namespace vlsui
{
// Keep selection distinct from both striped rows and hover in every theme.
template<class File>
bool DrawSaveRow(const File& file, bool selected, bool inTable)
{
    if (selected)
    {
        const ImVec4 fill = ImGui::GetStyleColorVec4(ImGuiCol_Text);
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_WindowBg));
        ImGui::PushStyleColor(ImGuiCol_Header, fill);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, fill);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, fill);
    }

    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float height = ImGui::GetTextLineHeight();
    ImGui::PushID(&file);
    const bool pressed = ImGui::Selectable("##save", selected,
        inTable ? ImGuiSelectableFlags_SpanAllColumns : ImGuiSelectableFlags_None,
        ImVec2(0, height));
    ImGui::PopID();
    auto* draw = ImGui::GetWindowDrawList();
    const ImU32 ink = ImGui::GetColorU32(ImGuiCol_Text);
    if (selected)
        draw->AddTriangleFilled(ImVec2(pos.x + 2, pos.y + height * .2f),
            ImVec2(pos.x + height * .65f, pos.y + height * .5f),
            ImVec2(pos.x + 2, pos.y + height * .8f), ink);
    draw->AddText(ImVec2(pos.x + height, pos.y), ink, file.nameShort.c_str());

    if (inTable)
    {
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(file.fileSize.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(Tr(file.modeText.c_str()));
        ImGui::TableSetColumnIndex(3);
        ImGui::TextUnformatted(file.modifiedTimeText.c_str());
    }
    if (selected) ImGui::PopStyleColor(4);
    return pressed;
}

// Paths survive library refreshes; browsing saves never changes the spawn source.
struct SavedBotPicker
{
    std::filesystem::path sourcePath, candidatePath;
    std::string sourceName, candidateName, error;
    bool openRequested = false;

    void Open()
    {
        candidatePath = sourcePath;
        candidateName = sourceName;
        error.clear();
        openRequested = true;
    }

    void ClearSource()
    {
        sourcePath.clear();
        sourceName.clear();
    }

    template<class Files>
    void RefreshSource(const Files& files, SimulationMode mode)
    {
        if (sourcePath.empty()) return;
        for (const auto& file : files)
            if (file.pathFull == sourcePath && file.fileType == "бот" && file.mode == mode)
            {
                sourceName = file.nameShort;
                return;
            }
        ClearSource();
    }

    template<class Files, class Accept, class Refresh>
    void Draw(const Files& files, SimulationMode mode, Accept accept, Refresh refresh)
    {
        const char* title = Tr("Выберите бота##SavedBotPicker");
        if (openRequested)
        {
            ImGui::OpenPopup(title);
            openRequested = false;
        }
        const auto display = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowSize(ImVec2(display.x < 660 ? display.x - 24 : 620,
            display.y < 480 ? display.y - 24 : 440), ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2(display.x * .5f, display.y * .5f), ImGuiCond_Appearing, ImVec2(.5f, .5f));
        bool open = true;
        if (!ImGui::BeginPopupModal(title, &open, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings)) return;

        ImGui::TextWrapped(Tr("Выберите сохранённого бота для размещения в мире."));
        ImGui::TextDisabled(Tr("Режим: %s"), SimulationModeName(mode));
        if (ImGui::Button(Tr("Обновить"))) refresh();
        bool hasBots = false, hasCandidate = false;
        ImGui::BeginChild("##SavedBotList", ImVec2(0, ImGui::GetContentRegionAvail().y - 115), true);
        for (const auto& file : files)
        {
            if (file.fileType != "бот" || file.mode != mode) continue;
            hasBots = true;
            hasCandidate |= file.pathFull == candidatePath;
            if (DrawSaveRow(file, file.pathFull == candidatePath, false))
            {
                candidatePath = file.pathFull;
                candidateName = file.nameShort;
                hasCandidate = true;
                error.clear();
            }
        }
        if (!hasBots)
            ImGui::TextWrapped(Tr("Сохранённых ботов пока нет. Выберите бота в мире и сохраните его через «Сохранения»."));
        ImGui::EndChild();
        if (error.empty())
            ImGui::TextWrapped(Tr("После выбора нажмите на пустую клетку. Можно разместить несколько копий."));
        else
            ImGui::TextWrapped("%s", error.c_str());

        ImGui::BeginDisabled(!hasCandidate);
        if (ColoredButton(Tr("Размещать"), ImVec2(150, 34), Accent()))
        {
            if (accept(candidatePath))
            {
                sourcePath = candidatePath;
                sourceName = candidateName;
                ImGui::CloseCurrentPopup();
            }
            else
                error = Tr("Не удалось загрузить бота. Выберите другой файл или обновите список.");
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button(Tr("Отмена"), ImVec2(110, 34)) || ImGui::IsKeyPressed(ImGuiKey_Escape))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
};
}
