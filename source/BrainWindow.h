#pragma once

#include "NeuralGraphView.h"

namespace vlsui
{
inline constexpr const char* BrainWindowTitle = "Мозг бота###BotBrainWindow";
enum class BrainAction { None, Step, ToggleRun };

inline BrainAction SignalControls(int& version, bool& filter, bool running)
{
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float unit = (ImGui::GetContentRegionAvail().x - gap*4) / 5;
    const ImVec2 size(unit,36);
    if (ModeButton("ТЕКУЩИЙ", version == 0, size)) version = 0;
    ItemTooltip("Текущий мозг управляет этим ботом.");
    ImGui::SameLine();
    if (ModeButton("НАЧАЛЬНЫЙ", version == 1, size)) version = 1;
    ItemTooltip("Начальный мозг наследуют будущие потомки.");
    ImGui::SameLine();
    if (ModeButton("СВЯЗИ УЗЛА", filter, size)) filter = !filter;
    ItemTooltip("Показать только связи выбранного нейрона.");
    ImGui::SameLine();
    ImGui::BeginDisabled(version != 0 || running);
    const bool step = GetTheme().style.spectr ? ColoredButton("ШАГ", size, Palette().faceplate) : PanelButton("ШАГ", size);
    ImGui::EndDisabled();
    ItemTooltip("Один шаг всей симуляции.");
    ImGui::SameLine();
    ImGui::BeginDisabled(version != 0);
    const bool pause = ColoredButton(running ? "ПАУЗА" : "ПУСК", ImVec2(-1,36), Palette().runKey);
    ImGui::EndDisabled();
    ItemTooltip("Запуск и остановка всей симуляции.");
    return step ? BrainAction::Step : pause ? BrainAction::ToggleRun : BrainAction::None;
}

template <class Brain, class Renderer, class Summary>
BrainAction DrawBrainWindow(bool& open, int& version, Brain* current, Brain* initial, Renderer& renderer,
					 const Summary& summary, float biasScale, float weightScale, bool allowBrainMutation, unsigned tick, bool running)
{
	if (!open)
		return BrainAction::None;
	const ImVec2 display = ImGui::GetIO().DisplaySize;
	const ImVec2 maximum((std::max)(1.0f, display.x - 24.0f), (std::max)(1.0f, display.y - 24.0f));
	ImGui::SetNextWindowSizeConstraints(ImVec2((std::min)(480.0f, maximum.x), (std::min)(320.0f, maximum.y)), maximum);
	ImGui::SetNextWindowSize(ImVec2((std::min)(800.0f, maximum.x), (std::min)(540.0f, maximum.y)),
							 ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(.5f, .5f));
	if (renderer.displaySize.x > 0 && (renderer.displaySize.x != display.x || renderer.displaySize.y != display.y))
	{
		const ImVec2 size((std::min)(renderer.windowSize.x, maximum.x), (std::min)(renderer.windowSize.y, maximum.y));
		ImGui::SetNextWindowPos(
			ImVec2(std::clamp(renderer.windowPosition.x, 12.0f, (std::max)(12.0f, display.x - size.x - 12.0f)),
				   std::clamp(renderer.windowPosition.y, 12.0f, (std::max)(12.0f, display.y - size.y - 12.0f))));
	}
	const bool circuit = GetTheme().style.circuitGraph;
	const bool console = GetTheme().style.HasSignalConsole();
	if (!BeginToolWindow(circuit ? "МОЗГ БОТА###BotBrainWindow" : BrainWindowTitle, &open))
	{
		ImGui::End();
		return BrainAction::None;
	}
	renderer.windowPosition = ImGui::GetWindowPos();
	renderer.windowSize = ImGui::GetWindowSize();
	renderer.displaySize = display;
	if (!open)
	{
		renderer.history.Clear();
		renderer.ResetSelection();
		ImGui::End();
		return BrainAction::None;
	}

	// Compact segmented switch, with both choices visible, in the graph's toolbar.
	if (!console)
	{
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 8));
		if (ModeButton("Текущий", version == 0, ImVec2(92, 28)))
			version = 0;
		ItemTooltip("Мозг, которым бот пользуется сейчас. Правки меняют его поведение; потомки наследуют начальный мозг.");
		ImGui::SameLine();
		if (ModeButton("Начальный", version == 1, ImVec2(104, 28)))
			version = 1;
		ItemTooltip("Наследуемая версия мозга. Правки передаются будущим потомкам; текущий мозг этого бота не заменяется.");
		ImGui::PopStyleVar();
		ImGui::SameLine();
	}
	if (PanelButton("Вписать", ImVec2(82, 28)))
		renderer.view.Fit();
	ItemTooltip("Вписать схему в окно. Колесо — масштаб, средняя кнопка мыши — сдвиг.");
	ImGui::SameLine();
	ImGui::SetNextItemWidth((std::min)(170.0f, ImGui::GetContentRegionAvail().x));
	ImGui::SliderFloat("##BrainZoom", &renderer.view.zoomPercent, 50, 250, "%.0f %%", ImGuiSliderFlags_AlwaysClamp);
	ItemTooltip("Масштаб схемы относительно размера окна");
	if (console)
	{
		ImGui::SameLine();
		ImGui::Checkbox("Эффекты", &renderer.view.effectsEnabled);
		ImGui::SameLine();
		ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ImGui::GetStyle().FramePadding.y);
		if (version == 0) DrawStatus(running);
		else ImGui::TextDisabled("АРХИВ");
        if (GetTheme().style.geneticsLab)
        {
            const float width = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x
                - ImGui::GetItemRectMax().x - ImGui::GetStyle().ItemSpacing.x;
            if (width > 150)
            {
                ImGui::SameLine();
                ImGui::Dummy(ImVec2(width,28));
                const auto pos = ImGui::GetItemRectMin();
                const float end = ImGui::GetItemRectMax().x;
                ImGui::GetWindowDrawList()->AddText(ImVec2(end-72,pos.y+7), ImGui::GetColorU32(Accent()), "ГЕНЕЗИС-88");
                DrawHelix(pos.x+5, end-84, pos.y+14, 11, renderer.view.effectsEnabled && version == 0 ? tick : 0);
            }
        }
	}
	// A version switch invalidates the old selection until Render rebinds it.
	const bool selected = renderer.selectedNeuron &&
		renderer.selectedBrain == (version == 0 ? current : initial)->allNeurons;
	const int historyLayer = selected ? renderer.view.selectedLayer : -1;
	const int historyIndex = selected ? renderer.view.selectedIndex : -1;
	ImGui::BeginDisabled(!renderer.history.CanUndo(version, historyLayer, historyIndex));
	if (PanelButton("Отменить", ImVec2(92, 28)))
		renderer.history.Undo(version, historyLayer, historyIndex, *renderer.selectedNeuron);
	ImGui::EndDisabled();
	ItemTooltip("Отменить изменение только выбранного нейрона");
	ImGui::SameLine();
	ImGui::BeginDisabled(!renderer.history.CanRedo(version, historyLayer, historyIndex));
	if (PanelButton("Повторить", ImVec2(92, 28)))
		renderer.history.Redo(version, historyLayer, historyIndex, *renderer.selectedNeuron);
	ImGui::EndDisabled();
	ItemTooltip("Повторить отменённое изменение только выбранного нейрона");
	ImGui::SameLine();
	ImGui::Text("Только этот нейрон: %zu / %zu", renderer.history.Position(version, historyLayer, historyIndex),
		renderer.history.Size(version, historyLayer, historyIndex));
	ItemTooltip("У каждого нейрона своя история для текущего и начального мозга. Хранится до закрытия окна или смены бота.");
	if (!console) ImGui::Checkbox("Только связи выбранного нейрона", &renderer.view.selectedConnectionsOnly);
    if (!console && GetTheme().style.retroBrainEffects)
    {
        ImGui::SameLine();
        ImGui::Checkbox("Эффекты", &renderer.view.effectsEnabled);
        ItemTooltip("Мигающие уголки и индикатор шагов мира. Импульсы на выбранных связях движутся скачками; на паузе замирают.");
    }
    renderer.view.SetSimulationState(tick, running, version == 0);
	if (!console) ImGui::TextWrapped("%s", version == 0 ? "Текущий мозг управляет этим ботом." : "Начальный мозг наследуют будущие потомки.");

	const bool wide = ImGui::GetContentRegionAvail().x >= 720.0f;
	auto details = [&]() {
		auto neuron = renderer.selectedNeuron;
		if (neuron)
		{
			const bool split = console && !wide && ImGui::BeginTable("##SignalReadout", 2, ImGuiTableFlags_SizingStretchSame);
			if (split) ImGui::TableNextColumn();
			if (console) ImGui::TextColored(Warning(), "НЕЙРОН %02d/%02d", renderer.view.selectedLayer + 1, renderer.view.selectedIndex + 1);
			else ImGui::Text("Слой %d · нейрон %d", renderer.view.selectedLayer + 1, renderer.view.selectedIndex + 1);
			ImGui::TextUnformatted(renderer.selectedNeuronTypeName);
			if (*renderer.selectedNeuronCaption)
				ImGui::TextWrapped("%s", renderer.selectedNeuronCaption);
			if (split) ImGui::TableNextColumn();
			if (console && version != 0) ImGui::TextDisabled("НЕТ СИГНАЛА");
			else ImGui::Text(console ? "СИГНАЛ  %+.3f" : "Значение: %.3f", renderer.selectedNeuronValue);
			if (circuit && version == 0)
				DrawLevel(std::abs(renderer.selectedNeuronValue));
			if (console && version == 0) renderer.view.scope.Draw(split ? 36.0f : 50.0f);
			if (split) ImGui::EndTable();
			if ((int)neuron->type == 5)
				ImGui::Text("Память: %.3f", renderer.selectedNeuronMemory);
			ImGui::Text("Смещение: %.3f", neuron->bias * biasScale);
			SectionTitle("Связи");
			if (ImGui::BeginTable("##NeuronConnections", 3, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_RowBg))
			{
				ImGui::TableSetupColumn("Слой");
				ImGui::TableSetupColumn("Нейрон");
				ImGui::TableSetupColumn("Вес");
				ImGui::TableHeadersRow();
				for (unsigned i = 0; i < neuron->numConnections; ++i)
				{
					const auto& edge = neuron->allConnections[i];
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("%d", edge.dest_layer + 1);
					ImGui::TableSetColumnIndex(1);
					ImGui::Text("%d", edge.dest_neuron + 1);
					ImGui::TableSetColumnIndex(2);
					ImGui::Text("%+.3f", edge.weight * weightScale);
				}
				ImGui::EndTable();
			}
			const bool editable = (int)neuron->type != 1 && (int)neuron->type != 2;
			ImGui::BeginDisabled(!editable);
			if (PanelButton("Случайный", ImVec2(HalfWidth(), 30)))
				renderer.history.Record(version, renderer.view.selectedLayer, renderer.view.selectedIndex,
					*neuron, [&] { neuron->SetRandom(); });
			ImGui::SameLine();
			if (PanelButton("Обнулить", ImVec2(-1, 30)))
				renderer.history.Record(version, renderer.view.selectedLayer, renderer.view.selectedIndex,
					*neuron, [&] { neuron->SetZero(); });
			ImGui::EndDisabled();
		}
		else
		{
			ImGui::TextUnformatted("Выберите нейрон");
			ImGui::TextWrapped("ЛКМ выбирает нейрон. ПКМ открывает меню нейрона или связи.");
		}
		if (allowBrainMutation && PanelButton("Мутировать мозг", ImVec2(-1, 30)))
			renderer.history.RecordBrain(version, *(version == 0 ? current : initial),
				[&] { (version == 0 ? current : initial)->Mutate(); });
		if (ImGui::CollapsingHeader("Сводка бота"))
		{
			ImGui::Text("Простые: %d", summary.simple);
			ImGui::Text("Радиальные: %d", summary.radialBasis);
			ImGui::Text("Случайные: %d", summary.random);
			ImGui::Text("Память: %d", summary.memory);
			ImGui::Text("Нейронов: %d", summary.neurons);
			ImGui::Text("Тупиковых: %d", summary.deadend);
			ImGui::Text("Связей: %d", summary.connections);
		}
	};
	const float controlsHeight = console ? 36.0f + ImGui::GetStyle().ItemSpacing.y : 0;
	const float bodyHeight =
		(std::max)(120.0f, ImGui::GetContentRegionAvail().y - controlsHeight - 2.0f * ImGui::GetStyle().CellPadding.y - 4.0f);
	if (wide && ImGui::BeginTable("##BrainBody", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchProp))
	{
		ImGui::TableSetupColumn("##Graph", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableSetupColumn("##Neuron", ImGuiTableColumnFlags_WidthFixed, 230.0f);
		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);
		renderer.Render(version == 0 ? current : initial, ImVec2(0, (std::max)(100.0f, bodyHeight - 28.0f)));
		ImGui::TextColored(NeuralGraphView::Positive(), circuit ? "+ Сплошная" : "+ Связи");
		ImGui::SameLine();
		ImGui::TextColored(NeuralGraphView::Negative(), circuit ? "- Пунктир" : "- Связи");
		if (console && ImGui::GetContentRegionAvail().x > 270)
		{
			ImGui::SameLine();
			ImGui::TextColored(Warning(), "Выбрано");
		}
		ImGui::TableSetColumnIndex(1);
		ImGui::BeginChild("##NeuronDetails", ImVec2(0, bodyHeight), false);
		details();
		ImGui::EndChild();
		ImGui::EndTable();
	}
	else if (!wide)
	{
		renderer.Render(version == 0 ? current : initial,
						ImVec2(0, (std::max)(120.0f, (ImGui::GetContentRegionAvail().y - controlsHeight) * (circuit ? .67f : .58f))));
		ImGui::BeginChild("##NeuronDetails", ImVec2(0, -controlsHeight), false);
		details();
		ImGui::EndChild();
	}
	// Keep popup IDs outside the responsive table: menus survive a layout resize.
	renderer.DrawEditor(version == 0 ? current : initial, version);
	const auto action = console ? SignalControls(version, renderer.view.selectedConnectionsOnly, running) : BrainAction::None;
	ImGui::End();
	return action;
}
} // namespace vlsui
