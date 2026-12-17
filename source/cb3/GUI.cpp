#include "../Language.h"
#include "GUI.h"
#include "../UITheme.h"
#include "../BrainWindow.h"

namespace cb3
{

using namespace ImGui;


void InitImGUI()
{
	CreateContext();

	io = &GetIO();
	vlsui::AddInterfaceFont(*io);

	ImPlot::CreateContext();

	//io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

	//Setup Dear ImGui style
	vlsui::InitializeLanguages();
	vlsui::InitializeThemePreferences();
	vlsui::InitializeTheme();

	// Setup Platform/Renderer backends
	ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
	ImGui_ImplSDLRenderer_Init(renderer);
}

void DeInitImGUI()
{
	if (vlsui::ApplyPendingTheme())
		vlsui::SaveSelectedThemePreference();
	ImGui_ImplSDLRenderer_Shutdown();
	ImPlot::DestroyContext();
	DestroyContext();
}

void GUIStartFrame()
{
	ImGui_ImplSDLRenderer_NewFrame();
	ImGui_ImplSDL2_NewFrame();
	NewFrame();
}

void Main::DrawDemoWindow()
{
	SetNextWindowBgAlpha(1.0f);
	SetNextWindowPos({ 20.0f,20.0f });

	ShowDemoWindow();
}

void Main::DrawMainWindow()
{
	SetNextWindowBgAlpha(1.0f);
	SetNextWindowSize({ GUIWindowWidth * 1.0f, 175.0f });
	SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, InterfaceBorder * 1.0f });

	Begin(vlsui::Tr("Главное"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		Text(vlsui::Tr("Режим симуляции"));
		if (RadioButton("Classic", false))
		{
			showModeSwitchConfirm = true;
		}
		SameLine();
		RadioButton("CyberBiology3", true);

		//FPS text 
		Text(vlsui::Tr("шаги: %i"), ticknum);
		Text(vlsui::Tr("(интервал %i, тиков/с: %i, кадров/с: %i)"), limit_interval, realTPS, realFPS);
		Text(vlsui::Tr("Всего объектов: %i"), field->GetNumObjects());
		Text(vlsui::Tr("Всего ботов: %i"), field->GetNumBots());

		//Show season name
		if(field->params.useSeasons)
			Text(vlsui::Tr("Сезон: %s ( %i/%i )"), SeasonNames[field->GetSeason()], field->GetSeasonCounter(), field->params.seasonInterval);

		//Neural net params and FOV x
		Text(vlsui::Tr("Слоев: %i, нейронов: %i, сдвиг X: %i"), NumNeuronLayers, NumHiddenNeurons, field->renderX);

		//Simulation seed and unique id
		Text(vlsui::Tr("Зерно: %i, id симуляции: %i"), seed, id);

		//World size and avg lifetime
		Text(vlsui::Tr("Размер мира: %i (%i экранов)"), FieldCellsWidth, (FieldCellsWidth) / (ScreenCellsWidth));

		Text(vlsui::Tr("Средний возраст ботов: %i (макс.: %i)"), field->GetAverageLifetime(), field->params.botMaxLifetime);

	}
	End();
}


void Main::DrawSystemWindow()
{
	SetNextWindowBgAlpha(1.0f);
	SetNextWindowSize({ GUIWindowWidth * 1.0f, 70.0f });
	SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 195.0f });

	Begin(vlsui::Tr("Система"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
	{
		TextColored(vlsui::Palette().diagnostic, vlsui::Tr("Платформа"));
		SameLine();
		Text(" %s", SDL_GetPlatform());

		SameLine();

		TextColored(vlsui::Palette().diagnostic, vlsui::Tr("Ядер процессора: %d"), SDL_GetCPUCount());
		TextColored(vlsui::Palette().diagnostic, vlsui::Tr("Память: %.2f ГБ"), SDL_GetSystemRAM() / 1024.0f);

		SameLine();

		uint threads = field->GetNumThreads();
		Text(vlsui::Tr(", потоков: %i"), threads);
	}
	End();
}

void Main::DrawControlsWindow()
{
	SetNextWindowBgAlpha(1.0f);
	SetNextWindowSize({ GUIWindowWidth * 1.0f, 160.0f });
	SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 275.0f });

	Begin(vlsui::Tr("Управление"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		if (Button((simulate) ? vlsui::Tr("Стоп") : vlsui::Tr("Старт"), { 200, 25 }))
		{
			SwitchPause();
		}

		PushItemWidth(200);
		SliderInt(vlsui::Tr("лимит тиков"), &limit_ticks_per_second, 0, GUI_Max_tps, "%d");
		SliderInt(vlsui::Tr("лимит кадров"), &limitFPS, 0, GUI_Max_fps, "%d");

		SliderInt(vlsui::Tr("энергия ФС"), &(field->params.PSreward), 0, GUI_Max_food);
		SliderInt(vlsui::Tr("кисть"), &brushSize, GUI_Max_brush, 1, "%d");
	}
	End();
}

void Main::DrawSelectionWindow()
{
	SetNextWindowBgAlpha(1.0f);
	SetNextWindowSize({ GUIWindowWidth * 1.0f, 150.0f });
	SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 445.0f });

	Begin(vlsui::Tr("Выбор"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		if (selectedObject)
		{
			if (field->ValidateObjectExistance(selectedObject))
			{
				//Object info
				Text(vlsui::Tr("тип: бот  X: %i, Y: %i"), selectedObject->x, selectedObject->y);
				Text(vlsui::Tr("возраст: %i / %i"), selectedObject->GetLifetime(), field->params.botMaxLifetime);
				Text(vlsui::Tr("энергия: %i (ФС: %i, охота: %i)"), selectedObject->energy,
					((Bot*)selectedObject)->GetEnergyFromPS(), ((Bot*)selectedObject)->GetEnergyFromKills());

				//Mutation markers
				int m[NumberOfMutationMarkers];

				memcpy(m, ((Bot*)selectedObject)->GetMarkers(), sizeof(m));

				Text(vlsui::Tr("метки: {"));

				repeat(NumberOfMutationMarkers)
				{
					SameLine();
					Text("%i", m[i]);
				}

				SameLine();
				Text("}");

				//Color
				Color& c = *((Bot*)selectedObject)->GetColor();

				Text(vlsui::Tr("цвет: {%i, %i, %i}"), c.c[0], c.c[1], c.c[2]);

				SameLine();
				TextColored(ImVec4(((c.c[0] * 1.0f) / 255.0f), ((c.c[1] * 1.0f) / 255.0f), 
					((c.c[2] * 1.0f) / 255.0f), 1.0f), "*****");

				if (Button(vlsui::Tr("Показать мозг"), { 100, 25 }))
				{
					showBrain = !showBrain;
				}

				SameLine();

				if (Button(vlsui::Tr("Новый цвет"), { 70, 25 }))
				{
					field->RepaintBot((Bot*)selectedObject, Color::GetRandomColor(), RepaintTolerance);
				}
			}
			else
			{
				Deselect();
			}
		}
	}
	End();
}

void Main::DrawDisplayWindow()
{
	SetNextWindowBgAlpha(1.0f);
	SetNextWindowSize({ GUIWindowWidth * 1.0f, 100.0f});
	SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 605.0f });

	Begin(vlsui::Tr("Вид"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		BeginGroup();

		Text(vlsui::Tr("Режим:"));

		RadioButton(vlsui::Tr("Обычный"), (int*)&renderType, 0);
		SameLine();
		RadioButton(vlsui::Tr("Хищники"), (int*)&renderType, 1);

		RadioButton(vlsui::Tr("Энергия"), (int*)&renderType, 2);
		SameLine();
		RadioButton(vlsui::Tr("Без отрис."), (int*)&renderType, 3);

		EndGroup();
	}
	End();
}

void Main::DrawLogWindow()
{
	SetNextWindowBgAlpha(1.0f);
	SetNextWindowSize({ GUIWindowWidth * 1.0f, 120.0f });
	SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 715.0f});

	Begin(vlsui::Tr("Журнал"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		PushStyleColor(ImGuiCol_ChildBg, vlsui::Palette().logBackground);

		BeginChild("scrolling", ImVec2(265, 85), true);
		{
			TextUnformatted(logText.Buf.Data);

			if (GetScrollY() >= GetScrollMaxY())
				SetScrollHereY(1.0f);
		}
		EndChild();

		PopStyleColor();
	}
	End();
}

void Main::DrawMouseFunctionWindow()
{
	SetNextWindowBgAlpha(1.0f);
	SetNextWindowSize({ GUIWindowWidth * 1.0f, 100.0f});
	SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 845.0f });

	Begin(vlsui::Tr("Действие мыши"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		BeginGroup();

		RadioButton(vlsui::Tr("Выбрать"), (int*)&mouseFunc, 0);
		SameLine();
		RadioButton(vlsui::Tr("Удалить"), (int*)&mouseFunc, 1);

		RadioButton(vlsui::Tr("Камень"), (int*)&mouseFunc, 2);
		SameLine();
		RadioButton(vlsui::Tr("Из файла"), (int*)&mouseFunc, 3);

		RadioButton(vlsui::Tr("Мутировать"), (int*)&mouseFunc, 4);

		EndGroup();
	}
	End();
}

void Main::DrawAdditionalsWindow()
{
	SetNextWindowBgAlpha(1.0f);
	SetNextWindowSize({ GUIWindowWidth * 1.0f, 100.0f });
	SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 955.0f });

	Begin(vlsui::Tr("Окна"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{

		if (Button(vlsui::Tr("Файлы"), { 85, 30 }))
		{
			LoadFilenames();

			showSaveLoad = !showSaveLoad;
		}
		SameLine();

		if (Button(vlsui::Tr("Опасное"), { 85, 30 }))
		{
			showDangerous = !showDangerous;
		}
		SameLine();

		if (Button(vlsui::Tr("Среда"), { 85, 30 }))
		{
			showAdaptation = !showAdaptation;
		}

		if (Button(vlsui::Tr("График"), { 85, 30 }))
		{
			showChart = !showChart;
		}
		SameLine();

		if (Button(vlsui::Tr("Автоадапт."), { 85, 30 }))
		{
			showAutomaticAdaptation = !showAutomaticAdaptation;
		}

		SameLine();

		if (Button("Classic", { 85, 30 }))
		{
			showModeSwitchConfirm = true;
		}

	}
	End();
}

void Main::DrawSidePanelWindow()
{
	RecordChartSample();
	const auto layout = vlsui::CalculateLayout(windowWidth, windowHeight);
	int displayMode = (int)renderType;
	const auto actions =
		vlsui::DrawWorkspaceHeader(layout, simulate, limit_ticks_per_second, GUI_Max_tps, showFirstPopulationHint, ticknum);
	if (actions.seed)
		SpawnInitialPopulation();
	if (actions.pause)
		SwitchPause();
	if (actions.step)
		MakeStep();
	if (actions.saves)
	{
		LoadFilenames();
		showSaveLoad = true;
	}
	bool chooseBot = false;
	mouseFunc = (MouseFunction)vlsui::DrawWorkspaceTools(layout, (int)mouseFunc, brushSize, 1,
		savedBotPicker.sourceName.c_str(), chooseBot);
	if (chooseBot)
	{
		LoadFilenames();
		savedBotPicker.Open();
	}

	// Tick counters are stale after editing a paused world. Refresh only the
	// displayed counts; this does not step the world or alter simulation state.
	static unsigned displayedBots = 0, displayedObjects = 0;
	static double nextCountRefresh = 0.0;
	static const Field *countedField = nullptr;
	if (simulate)
	{
		displayedBots = field->GetNumBots();
		displayedObjects = field->GetNumObjects();
	}
	else if (field != countedField || ImGui::GetTime() >= nextCountRefresh || actions.seed || actions.step)
	{
		displayedBots = displayedObjects = 0;
		for (int x = 0; x < FieldCellsWidth; ++x)
			for (int y = 0; y < FieldCellsHeight; ++y)
				if (const auto object = field->GetObjectLocalCoords(x, y))
				{
					++displayedObjects;
					if (object->type() == bot)
						++displayedBots;
				}
		nextCountRefresh = ImGui::GetTime() + 0.25;
		countedField = field;
	}

	vlsui::BeginWorkspaceWindow("##WorkspaceInspector", layout.inspector);
	if (ImGui::BeginTabBar("##InspectorTabs"))
	{
		if (ImGui::BeginTabItem(vlsui::Tr("Организм"), nullptr,
								revealSelection ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None))
		{
			ImGui::BeginChild("##OrganismInspectorContent", ImVec2(0.0f, 0.0f), false);
			vlsui::SectionTitle(vlsui::Tr("Выбранный объект"));
			if (selectedObject && field->ValidateObjectExistance(selectedObject))
			{
				auto* selectedBot = (Bot*)selectedObject;
				vlsui::DrawFeedingTitle(selectedBot->GetEnergyFromPS(), selectedBot->GetEnergyFromKills(),
					selectedBot->GetEnergyFromOrganics());
				ImGui::Text(vlsui::Tr("Бот  •  X %i  •  Y %i"), selectedObject->x, selectedObject->y);
				ImGui::Text(vlsui::Tr("Возраст: %i / %i"), selectedObject->GetLifetime(), field->params.botMaxLifetime);
				ImGui::Text(vlsui::Tr("Энергия: %i / %i"), selectedObject->energy, field->params.botMaxEnergy);
				vlsui::DrawLevel((float)selectedObject->energy / field->params.botMaxEnergy);
				vlsui::DrawFeedingSources(selectedBot->GetEnergyFromPS(), selectedBot->GetEnergyFromKills(),
					selectedBot->GetEnergyFromOrganics());

				ImGui::TextDisabled(vlsui::Tr("Метки родства"));
				for (int i = 0; i < NumberOfMutationMarkers; ++i)
				{
					if (i)
						ImGui::SameLine();
					ImGui::Text("%i", ((Bot *)selectedObject)->GetMarkers()[i]);
				}
				Color &color = *((Bot *)selectedObject)->GetColor();
				ImGui::ColorButton("##Cb3BotColor",
								   ImVec4(color.c[0] / 255.0f, color.c[1] / 255.0f, color.c[2] / 255.0f, 1.0f),
								   ImGuiColorEditFlags_NoTooltip, ImVec2(28.0f, 28.0f));
				ImGui::SameLine();
				if (vlsui::PanelButton(vlsui::Tr("Цвет линии"), ImVec2(130.0f, 28.0f)))
					field->RepaintBot((Bot *)selectedObject, Color::GetRandomColor(), RepaintTolerance);
				vlsui::ItemTooltip(vlsui::Tr("Перекрасить выбранного бота и его близких родственников в случайный цвет."));
				ImGui::SameLine();
				if (vlsui::PanelButton(vlsui::Tr("Мозг"), ImVec2(-1.0f, 28.0f)))
					showBrain = !showBrain;
			}
			else
			{
				if (selectedObject)
					Deselect();
				ImGui::TextDisabled(vlsui::Tr("Ничего не выбрано."));
				ImGui::TextWrapped(vlsui::Tr("Выберите инструмент «Выбор» справа и нажмите на бота в мире."));
			}

			ImGui::EndChild();
			ImGui::EndTabItem();
		}
		revealSelection = false;
		if (ImGui::BeginTabItem(vlsui::Tr("Среда")))
		{
			ImGui::BeginChild("##EnvironmentInspectorContent", ImVec2(0.0f, 0.0f), false);

			vlsui::SectionTitle(vlsui::Tr("Условия мира"));
			ImGui::TextDisabled(vlsui::Tr("Уровень океана"));
			ImGui::SetNextItemWidth(-1.0f);
			ImGui::SliderInt("##InspectorOcean", &field->params.oceanLevel, 0, FieldCellsHeight, vlsui::Tr("%d клеток"));
			ImGui::TextDisabled(vlsui::Tr("Уровень ила / грязи"));
			ImGui::SetNextItemWidth(-1.0f);
			ImGui::SliderInt("##InspectorMud", &field->params.mudLevel, 0, FieldCellsHeight, vlsui::Tr("%d клеток"));
			ImGui::TextDisabled(vlsui::Tr("Энергия фотосинтеза"));
			ImGui::SetNextItemWidth(-1.0f);
			ImGui::SliderInt("##InspectorPS", &field->params.PSreward, 0, GUI_Max_food, "%d");
			ImGui::Checkbox(vlsui::Tr("Появление яблок"), &field->params.spawnApples);
			if (vlsui::PanelButton(vlsui::Tr("Все условия среды"), ImVec2(-1.0f, 34.0f)))
				showAdaptation = true;
			vlsui::ItemTooltip(vlsui::Tr("C · ограничения размножения, отбор, органика и остальные условия"));
			vlsui::SectionTitle(vlsui::Tr("Отрисовка"));
			ImGui::TextDisabled(vlsui::Tr("Лимит кадров в секунду"));
			ImGui::SetNextItemWidth(-1.0f);
			ImGui::SliderInt("##InspectorFPS", &limitFPS, 0, GUI_Max_fps, vlsui::Tr("%d кадров/с"));
			ImGui::TextWrapped(vlsui::Tr("0 — без ограничения. Режимы просмотра и отключение отрисовки находятся на нижней панели."));
			if (vlsui::PanelButton(vlsui::Tr("Автоадаптация"), ImVec2(-1.0f, 34.0f)))
				showAutomaticAdaptation = true;

			ImGui::EndChild();
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem(vlsui::Tr("Мир")))
		{
			ImGui::BeginChild("##WorldInspectorContent", ImVec2(0.0f, 0.0f), false);
			vlsui::SectionTitle(vlsui::Tr("Состояние мира"));
			if (ImGui::BeginTable("##Cb3Metrics", 2, ImGuiTableFlags_SizingStretchSame))
			{
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::TextDisabled(vlsui::Tr("Шаг"));
				ImGui::Text("%u", ticknum);
				ImGui::TableSetColumnIndex(1);
				ImGui::TextDisabled(vlsui::Tr("Скорость"));
				ImGui::Text("%u TPS / %u FPS", realTPS, realFPS);

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::TextDisabled(vlsui::Tr("Объекты"));
				ImGui::Text("%i", displayedObjects);
				ImGui::TableSetColumnIndex(1);
				ImGui::TextDisabled(vlsui::Tr("Боты"));
				ImGui::Text("%i", displayedBots);

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::TextDisabled(vlsui::Tr("Средний возраст"));
				ImGui::Text("%i", field->GetAverageLifetime());
				ImGui::TableSetColumnIndex(1);
				ImGui::TextDisabled(vlsui::Tr("Размер мира"));
				ImGui::Text(vlsui::Tr("%i клеток"), FieldCellsWidth);
				ImGui::EndTable();
			}

			if (field->params.useSeasons)
			{
				ImGui::TextDisabled(vlsui::Tr("Сезон: %s  •  %i / %i"), SeasonNames[field->GetSeason()], field->GetSeasonCounter(),
									field->params.seasonInterval);
			}

			vlsui::SectionTitle(vlsui::Tr("Быстрые действия"));
			float actionWidth = vlsui::HalfWidth();
			if (vlsui::PanelButton(vlsui::Tr("Стена"), ImVec2(actionWidth, 34.0f)))
				PlaceWorldWall();
			vlsui::ItemTooltip(vlsui::Tr("Вертикальная стена (F2)"));
			ImGui::SameLine();
			if (vlsui::PanelButton(vlsui::Tr("Органика"), ImVec2(actionWidth, 34.0f)))
				DropWorldOrganics();
			vlsui::ItemTooltip(vlsui::Tr("Добавить органику (F3)"));
			if (vlsui::PanelButton(vlsui::Tr("Камни"), ImVec2(actionWidth, 34.0f)))
				SpawnWorldRocks();
			vlsui::ItemTooltip(vlsui::Tr("Случайные камни (F4)"));
			ImGui::SameLine();
			if (vlsui::ColoredButton(vlsui::Tr("Мутация F11"), ImVec2(actionWidth, 34.0f), vlsui::Warning()))
				MutateWholeWorld();
			vlsui::ItemTooltip(vlsui::Tr("Солнечная вспышка — мутировать ботов (F11)"));

			vlsui::SectionTitle(vlsui::Tr("Быстрое сохранение"), vlsui::Tr("отдельный слот CyberBiology3"));
			if (vlsui::PanelButton(vlsui::Tr("Сохранить F5"), ImVec2(actionWidth, 34.0f)))
				QuickSaveWorld();
			vlsui::ItemTooltip(vlsui::Tr("F5 — перезаписывает быстрый слот CyberBiology3"));
			ImGui::SameLine();
			const bool hasCb3QuickSave = std::filesystem::exists(QuicksaveFilename);
			ImGui::BeginDisabled(!hasCb3QuickSave);
			if (vlsui::PanelButton(vlsui::Tr("Загрузить F9"), ImVec2(actionWidth, 34.0f)))
				QuickLoadWorld();
			ImGui::EndDisabled();
			vlsui::ItemTooltip(hasCb3QuickSave ? vlsui::Tr("F9 — заменяет текущий мир быстрым сохранением")
											   : vlsui::Tr("Быстрое сохранение CyberBiology3 еще не создано"));

			if (ImGui::CollapsingHeader(vlsui::Tr("Техническая информация")))
			{
				int logicalProcessors = SDL_GetCPUCount();
				ImGui::Text(vlsui::Tr("Платформа: %s"), SDL_GetPlatform());
				ImGui::Text(vlsui::Tr("Процессоры: %d"), logicalProcessors);
				ImGui::Text(vlsui::Tr("Память: %.2f ГБ"), SDL_GetSystemRAM() / 1024.0f);
				const uint simulationThreads = field->GetNumThreads();
				ImGui::Text(vlsui::Tr("Потоки симуляции: %u"), simulationThreads);
				if (simulationThreads > (uint)logicalProcessors)
				{
					ImGui::TextColored(vlsui::Warning(), vlsui::Tr("Потоков больше, чем процессоров"));
				}
				ImGui::TextDisabled("Seed %u  •  ID %u", seed, id);
				ImGui::TextDisabled(vlsui::Tr("Слоев %i  •  нейронов %i"), NumNeuronLayers, NumHiddenNeurons);
			}

			ImGui::EndChild();
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem(vlsui::Tr("Ещё")))
		{
			ImGui::BeginChild("##WindowsInspectorContent", ImVec2(0.0f, 0.0f), false);
			vlsui::DrawLanguageMenu();
			vlsui::DrawThemeMenu();
			vlsui::SectionTitle(vlsui::Tr("Окна"));
			if (ImGui::BeginTable("##Cb3Windows", 2, ImGuiTableFlags_SizingStretchSame))
			{
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				if (vlsui::PanelButton(vlsui::Tr("Сохранения"), ImVec2(-1.0f, 34.0f)))
				{
					LoadFilenames();
					showSaveLoad = !showSaveLoad;
				}
				ImGui::TableSetColumnIndex(1);
				if (vlsui::PanelButton(vlsui::Tr("Инструменты"), ImVec2(-1.0f, 34.0f)))
					showDangerous = !showDangerous;

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				if (vlsui::PanelButton(vlsui::Tr("Среда"), ImVec2(-1.0f, 34.0f)))
					showAdaptation = !showAdaptation;
				ImGui::TableSetColumnIndex(1);
				if (vlsui::PanelButton(vlsui::Tr("График"), ImVec2(-1.0f, 34.0f)))
					showChart = !showChart;

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				if (vlsui::PanelButton(vlsui::Tr("Автоадаптация"), ImVec2(-1.0f, 34.0f)))
					showAutomaticAdaptation = !showAutomaticAdaptation;
				ImGui::TableSetColumnIndex(1);
				if (vlsui::PanelButton(vlsui::Tr("Выход"), ImVec2(-1.0f, 34.0f)))
					feedback.Confirm(vlsui::Tr("Выйти из приложения?"), vlsui::Tr("Текущий мир будет закрыт. Сохраните эксперимент перед выходом."), [this] { terminate = true; });
				ImGui::EndTable();
			}

			vlsui::SectionTitle(vlsui::Tr("Режим симуляции"));
			if (vlsui::ColoredButton(vlsui::Tr("Перейти в Classic"), ImVec2(-1.0f, 36.0f), vlsui::Accent()))
			{
				showModeSwitchConfirm = true;
			}

			if (ImGui::CollapsingHeader(vlsui::Tr("Журнал")))
			{
				ImGui::BeginChild("##Cb3Log", ImVec2(0.0f, 100.0f), true);
				ImGui::TextUnformatted(logText.Buf.Data);
				if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
					ImGui::SetScrollHereY(1.0f);
				ImGui::EndChild();
			}

			ImGui::EndChild();
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
	ImGui::End();

	vlsui::DrawWorkspaceFooter(layout, "CyberBiology3", simulate, displayedBots, displayedObjects, ticknum, realTPS, realFPS,
		displayMode, showChart, [this](const ImVec2& size) { chart.PlotPreview(size, showChart); });
	renderType = (RenderTypes)displayMode;

	if (showFirstPopulationHint && ticknum == 0 && mouseFunc == mouse_select && renderType != noRender)
	{
		if (vlsui::DrawEmptyWorld(layout.world))
			SpawnInitialPopulation();
	}
}

void Main::DrawSavedBotPicker()
{
	savedBotPicker.Draw(allFilenames, SimulationMode::CyberBiology3, [this](const std::filesystem::path& path)
	{
		std::unique_ptr<Object> object(saver.LoadObject(path));
		if (!object || object->type() != bot) return false;
		mouseFunc = mouse_from_file;
		return true;
	}, [this] { LoadFilenames(); });
}

void Main::DrawSaveLoadWindow()
{
	if (!showSaveLoad)
	{
		saveFileNameInputActive = false;
		return;
	}

	SetNextWindowBgAlpha(1.0f);
	vlsui::PrepareToolWindow(ImVec2(900.0f, 640.0f), ImVec2(700.0f, 520.0f));

	vlsui::BeginToolWindow(vlsui::Tr("Сохранения и загрузка"), &showSaveLoad);
	{
		TextColored(vlsui::Accent(), "CYBERBIOLOGY3");
		SameLine();
		TextDisabled("/ SavedObjects/CyberBiology3");
		TextDisabled(vlsui::Tr("Сохранения этого режима отделены от Classic и используют собственный быстрый слот."));

		vlsui::SectionTitle(vlsui::Tr("Новое сохранение"), vlsui::Tr("пустое имя создаст имя по дате и времени"));
		bool newNameInputActive = false;
		const bool canSaveBot = selectedObject && field->ValidateObjectExistance(selectedObject);

		if (BeginTable("##Cb3CreateSave", 3, ImGuiTableFlags_SizingStretchProp))
		{
			TableSetupColumn("##Cb3SaveName", ImGuiTableColumnFlags_WidthStretch, 1.7f);
			TableSetupColumn("##Cb3SaveWorld", ImGuiTableColumnFlags_WidthStretch, 1.0f);
			TableSetupColumn("##Cb3SaveBot", ImGuiTableColumnFlags_WidthStretch, 1.0f);
			TableNextRow();
			TableSetColumnIndex(0);
			SetNextItemWidth(-1.0f);
			InputTextWithHint("##Cb3NewSaveName", vlsui::Tr("Имя нового сохранения"), newSaveFileName, sizeof(newSaveFileName));
			newNameInputActive = IsItemActive();

			TableSetColumnIndex(1);
			if (vlsui::ColoredButton(vlsui::Tr("Сохранить мир"), ImVec2(-1.0f, 34.0f), vlsui::Accent()))
				SaveWorldToNamedFile();

			TableSetColumnIndex(2);
			BeginDisabled(!canSaveBot);
			if (Button(vlsui::Tr("Сохранить бота"), ImVec2(-1.0f, 34.0f)))
				SaveSelectedObjectToNamedFile();
			EndDisabled();
			vlsui::ItemTooltip(canSaveBot ? vlsui::Tr("Сохранить выбранного бота") : vlsui::Tr("Сначала выберите бота в мире"));
			EndTable();
		}

		vlsui::SectionTitle(vlsui::Tr("Библиотека сохранений"));
		if (vlsui::ModeButton(vlsui::Tr("Миры"), !showBotSaves, ImVec2(110, 30)))
		{
			if (showBotSaves) SelectFile(-1);
			showBotSaves = false;
		}
		ImGui::SameLine();
		if (vlsui::ModeButton(vlsui::Tr("Боты"), showBotSaves, ImVec2(110, 30)))
		{
			if (!showBotSaves) SelectFile(-1);
			showBotSaves = true;
		}
		int visibleFiles = 0;
		for (const auto& file : allFilenames)
			if (showBotSaves ? file.fileType == "бот" : file.isWorld) ++visibleFiles;
		TextDisabled(vlsui::Tr("Файлов: %d"), visibleFiles);
		SameLine();
		const float refreshWidth = 105.0f;
		SetCursorPosX(GetWindowContentRegionMax().x - refreshWidth);
		if (Button(vlsui::Tr("Обновить"), ImVec2(refreshWidth, 0.0f)))
			LoadFilenames();

		float fileTableHeight = GetContentRegionAvail().y - 190.0f;
		if (fileTableHeight < 100.0f)
			fileTableHeight = 100.0f;

		if (BeginTable("##SaveFilesCB3", 4,
			ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
			ImGuiTableFlags_Resizable, ImVec2(0.0f, fileTableHeight)))
		{
			TableSetupColumn(vlsui::Tr("Имя"), ImGuiTableColumnFlags_WidthStretch);
			TableSetupColumn(vlsui::Tr("Размер"), ImGuiTableColumnFlags_WidthFixed, 70.0f);
			TableSetupColumn(vlsui::Tr("Режим"), ImGuiTableColumnFlags_WidthFixed, 115.0f);
			TableSetupColumn(vlsui::Tr("Дата"), ImGuiTableColumnFlags_WidthFixed, 125.0f);
			TableHeadersRow();

			if (visibleFiles == 0)
			{
				TableNextRow();
				TableSetColumnIndex(0);
				TextDisabled(showBotSaves ? vlsui::Tr("Сохранённых ботов пока нет") : vlsui::Tr("Сохранённых миров пока нет"));
			}

			for (int i = 0; i < allFilenames.size(); ++i)
			{
				if (showBotSaves ? allFilenames[i].fileType != "бот" : !allFilenames[i].isWorld) continue;
				TableNextRow();
				TableSetColumnIndex(0);

				if (vlsui::DrawSaveRow(allFilenames[i], allFilenames[i].isSelected, true))
					SelectFile(i);
			}

			EndTable();
		}

		bool renameInputActive = false;
		if (selectedFile)
		{
			if (BeginTable("##Cb3RenameRow", 3, ImGuiTableFlags_SizingStretchProp))
			{
				TableSetupColumn("##Cb3RenameLabel", ImGuiTableColumnFlags_WidthFixed, 85.0f);
				TableSetupColumn("##Cb3RenameInput", ImGuiTableColumnFlags_WidthStretch);
				TableSetupColumn("##Cb3RenameButton", ImGuiTableColumnFlags_WidthFixed, 145.0f);
				TableNextRow();
				TableSetColumnIndex(0);
				AlignTextToFramePadding();
				TextUnformatted(vlsui::Tr("Имя файла"));
				TableSetColumnIndex(1);
				SetNextItemWidth(-1.0f);
				InputText("##RenameFileNameCB3", renameFileName, sizeof(renameFileName));
				renameInputActive = IsItemActive();
				TableSetColumnIndex(2);
				if (Button(vlsui::Tr("Переименовать"), ImVec2(-1.0f, 0.0f)))
					RenameSelectedFile();
				EndTable();
			}
		}
		else
		{
			TextDisabled(vlsui::Tr("Выберите сохранение, чтобы загрузить, переименовать или удалить его."));
		}

		saveFileNameInputActive = newNameInputActive || renameInputActive;
		const bool canLoadSelected = selectedFile && selectedFile->mode == SimulationMode::CyberBiology3;

		if (selectedFile && !canLoadSelected)
		{
			TextColored(vlsui::Warning(), vlsui::Tr("Файл создан в другом режиме и не может быть загружен в CyberBiology3."));
		}

		if (BeginTable("##Cb3FileActions", 2, ImGuiTableFlags_SizingStretchSame))
		{
			TableNextRow();
			TableSetColumnIndex(0);
			BeginDisabled(!canLoadSelected);
			const char* loadLabel = showBotSaves
				? (selectedObject ? vlsui::Tr("Заменить выбранного бота…") : vlsui::Tr("Загрузить бота")) : vlsui::Tr("Загрузить мир…");
			if (vlsui::ColoredButton(loadLabel, ImVec2(-1.0f, 34.0f), vlsui::Accent()))
			{
				if (selectedFile->isWorld)
				{
					RequestWorldLoad(selectedFile->pathFull);
				}
				else
				{
					const auto botPath = selectedFile->pathFull;
					auto loadBot = [this, botPath] {
						Object* loadedObject = saver.LoadObject(botPath);

						if (loadedObject)
						{
							int targetX = loadedObject->x;
							int targetY = loadedObject->y;

							if (selectedObject && field->ValidateObjectExistance(selectedObject))
							{
								targetX = selectedObject->x;
								targetY = selectedObject->y;
								Deselect();
								field->RemoveObject(targetX, targetY);
							}
							else if (selectedObject)
							{
								Deselect();
							}

							loadedObject->x = targetX;
							loadedObject->y = targetY;

							if (field->IsInBounds(targetX, targetY) && field->AddObject(loadedObject))
							{
								selectedObject = loadedObject;
								revealSelection = true;
								field->TrackObject(selectedObject);
								showFirstPopulationHint = false;
								LogPrint(vlsui::Tr("Объект загружен\r\n"));
							}
							else
							{
								delete loadedObject;
								LogPrint(vlsui::Tr("Ошибка загрузки объекта: клетка занята или вне поля\r\n"), false, true);
							}
						}
						else
							LogPrint(vlsui::Tr("Ошибка загрузки объекта\r\n"), false, true);
					};
					if (selectedObject && field->ValidateObjectExistance(selectedObject))
						feedback.Confirm(vlsui::Tr("Заменить выбранного бота?"), vlsui::Tr("Выбранный бот будет удалён и заменён ботом из файла. Для размещения копий на пустых клетках используйте инструмент «Из файла»."), loadBot);
					else
						loadBot();
				}
			}
			EndDisabled();

			TableSetColumnIndex(1);
			BeginDisabled(!selectedFile);
			if (Button(vlsui::Tr("Удалить в корзину"), ImVec2(-1.0f, 34.0f)))
				DeleteSelectedFile();
			EndDisabled();
			EndTable();
		}

		if (selectedFile && selectedFile->isWorld && canLoadSelected)
		{
			TextDisabled(vlsui::Tr("Частичная загрузка добавляет данные к текущему миру без замены параметров."));
			if (BeginTable("##Cb3PartialLoadActions", 2, ImGuiTableFlags_SizingStretchSame))
			{
				TableNextRow();
				TableSetColumnIndex(0);
				if (Button(vlsui::Tr("Добавить только ландшафт"), ImVec2(-1.0f, 34.0f)))
				{
					ObjectSaver::WorldParams ret = saver.LoadWorld(field, selectedFile->pathFull,
						false, false, true, false);

					if (ret.id != -1)
					{
						if (ret.width != FieldCellsWidth)
							LogPrint(vlsui::Tr("Ландшафт загружен (ширина не совпадает)\r\n"));
						else
							LogPrint(vlsui::Tr("Ландшафт загружен\r\n"));
					}
					else
						LogPrint(vlsui::Tr("Ошибка загрузки ландшафта\r\n"), false, true);
				}

				TableSetColumnIndex(1);
				if (Button(vlsui::Tr("Добавить только ботов"), ImVec2(-1.0f, 34.0f)))
				{
					ObjectSaver::WorldParams ret = saver.LoadWorld(field, selectedFile->pathFull,
						false, false, false, true);

					if (ret.id != -1)
					{
						if (ret.width != FieldCellsWidth)
							LogPrint(vlsui::Tr("Боты загружены (ширина не совпадает)\r\n"));
						else
							LogPrint(vlsui::Tr("Боты загружены\r\n"));
					}
					else
						LogPrint(vlsui::Tr("Ошибка загрузки ботов\r\n"), false, true);
				}
				EndTable();
			}
		}
	}
	End();
}

void Main::DrawDangerousWindow()
{
    if (!showDangerous) return;
    vlsui::PrepareToolWindow(ImVec2(460, 240), ImVec2(340, 200));
    vlsui::BeginToolWindow(vlsui::Tr("Инструменты"), &showDangerous);
    ImGui::TextWrapped(vlsui::Tr("Эти действия меняют весь мир. Перед выполнением появится подтверждение."));
    if (vlsui::ColoredButton(vlsui::Tr("Очистить мир…"), ImVec2(-1, 36), vlsui::Palette().danger))
        feedback.Confirm(vlsui::Tr("Очистить мир?"), vlsui::Tr("Будут удалены все объекты, обнулено время и очищена история графиков. Параметры среды также вернутся к начальным значениям."), [this] {
            ClearWorld(); field->params.Reset();
            LogPrint(vlsui::Tr("Мир очищен\r\n"));
        });
    if (ImGui::Button(vlsui::Tr("Удалить всех ботов…"), ImVec2(-1, 36)))
        feedback.Confirm(vlsui::Tr("Удалить всех ботов?"), vlsui::Tr("Все живые боты будут удалены без превращения в органику. Камни и пища останутся."), [this] {
            Deselect();
            for (int x = 0; x < FieldCellsWidth; ++x)
                for (int y = 0; y < FieldCellsHeight; ++y)
                    if (auto* o = field->GetObjectLocalCoords(x, y); o && o->type() == bot)
                        field->RemoveObject(x, y);
            RecordChartSample(true, vlsui::Tr("Боты удалены вручную"));
            LogPrint(vlsui::Tr("Все боты удалены\r\n"));
        });
    if (ImGui::Button(vlsui::Tr("Обнулить время…"), ImVec2(-1, 36)))
        feedback.Confirm(vlsui::Tr("Обнулить время?"), vlsui::Tr("Счётчик тиков начнётся с нуля, история графиков будет очищена. Объекты и их возраст сохранятся."), [this] {
            ticknum = 0;
            chart.ClearChart();
            RecordChartSample(true, vlsui::Tr("Время обнулено"));
            LogPrint(vlsui::Tr("Время обнулено, начата новая история графиков\r\n"));
        });
    ImGui::End();
}

void Main::DrawAdaptationWindow()
{
    if (!showAdaptation) return;
    vlsui::PrepareToolWindow(ImVec2(620, 720), ImVec2(460, 460));
    vlsui::BeginToolWindow(vlsui::Tr("Условия среды"), &showAdaptation);
    ImGui::TextWrapped(vlsui::Tr("Изменения действуют сразу. Вероятности: 0 %% — правило отключено, 100 %% — срабатывает при каждой проверке."));
    ImGui::TextWrapped(vlsui::Tr("Наведите на настройку для пояснения. Ctrl + щелчок по шкале — точный ввод."));
    auto& p = field->params;
    if (ImGui::CollapsingHeader(vlsui::Tr("Отбор по движению")))
    {
        vlsui::IntegerSetting(vlsui::Tr("Удаление от места рождения перед делением в воде"), &p.adaptation_StepsNumToDivide_Winds,
            0, 200, vlsui::Tr("%d клеток по X"), vlsui::Tr("Для размножения в воде бот должен отдалиться от места рождения по X на это расстояние. Считается расстояние, а не число сделанных шагов. 0 — ограничение отключено."));
        vlsui::ProbabilitySlider(vlsui::Tr("Гибель при недостатке движений по X"), &p.adaptation_forceBotMovementsX,
            vlsui::Tr("После первых 3 тиков: если число движений по X меньше (возраст − 3) / 3, бот может погибнуть с этой вероятностью в каждом тике."));
        vlsui::ProbabilitySlider(vlsui::Tr("Гибель при недостатке движений по Y"), &p.adaptation_forceBotMovementsY,
            vlsui::Tr("После первых 3 тиков: если число движений по Y меньше (возраст − 3) / 3, бот может погибнуть с этой вероятностью в каждом тике."));
    }
    if (ImGui::CollapsingHeader(vlsui::Tr("Вода, суша и размножение"), ImGuiTreeNodeFlags_DefaultOpen))
    {
        vlsui::ProbabilitySlider(vlsui::Tr("Вероятность запрета рождения на суше"), &p.adaptation_landBirthBlock,
            vlsui::Tr("Отменяет попытку размножения на суше с указанной вероятностью."));
        vlsui::ProbabilitySlider(vlsui::Tr("Вероятность запрета рождения в воде"), &p.adaptation_seaBirthBlock,
            vlsui::Tr("Отменяет попытку размножения в воде над слоем ила. На ил это правило не распространяется."));
        vlsui::ProbabilitySlider(vlsui::Tr("Вероятность блокировки фотосинтеза в воде"), &p.adaptation_PSInOceanBlock,
            vlsui::Tr("Бот не получит энергию при попытке фотосинтеза в воде над илом."));
        vlsui::ProbabilitySlider(vlsui::Tr("Вероятность блокировки фотосинтеза в иле"), &p.adaptation_PSInMudBlock,
            vlsui::Tr("Бот не получит энергию при попытке фотосинтеза в слое ила."));

        vlsui::ProbabilitySlider(vlsui::Tr("Запрет рождения без 4 фотосинтезов на суше"), &p.adaptation_botShouldDoPSOnLandOnceToMultiply,
            vlsui::Tr("Пока бот не выполнил фотосинтез на суше хотя бы 4 раза, попытка размножения блокируется с указанной вероятностью."));
        vlsui::IntegerSetting(vlsui::Tr("Глубина океана"), &p.oceanLevel, 0, FieldCellsHeight, vlsui::Tr("%d клеток"),
            vlsui::Tr("Число нижних рядов мира, занятых водой. 0 — воды нет."));
        vlsui::IntegerSetting(vlsui::Tr("Толщина слоя ила"), &p.mudLevel, 0, FieldCellsHeight, vlsui::Tr("%d клеток"),
            vlsui::Tr("Число нижних рядов, считающихся илом. Ил виден внутри водной области."));
    }
    if (ImGui::CollapsingHeader(vlsui::Tr("Пища")))
    {
        vlsui::ProbabilitySlider(vlsui::Tr("Вероятность органики после гибели бота"), &p.adaptation_organicSpawnRate,
            vlsui::Tr("При естественной гибели бот может оставить органику с оставшейся положительной энергией. Это не частота случайного появления пищи."));
        vlsui::IntegerSetting(vlsui::Tr("Энергия нового яблока"), &p.appleEnergy, 1, 200, vlsui::Tr("%d ед."),
            vlsui::Tr("Запас энергии яблок, которые появятся после изменения настройки."));
        ImGui::Checkbox(vlsui::Tr("Создавать яблоки"), &p.spawnApples);
        vlsui::ItemTooltip(vlsui::Tr("Разрешить появление новых яблок на суше. Уже существующие яблоки сохраняются."));
    }
    if (ImGui::CollapsingHeader(vlsui::Tr("Жизнь и наследование")))
    {
        vlsui::IntegerSetting(vlsui::Tr("Предельный возраст бота"), &p.botMaxLifetime, MaxBotLifetime_Min, MaxBotLifetime_Max, vlsui::Tr("%d тиков"),
            vlsui::Tr("При достижении этого возраста бот погибает."));
        vlsui::IntegerSetting(vlsui::Tr("Предельный запас энергии"), &p.botMaxEnergy, 100, 2000, vlsui::Tr("%d ед."),
            vlsui::Tr("Верхняя граница энергии бота."));
        vlsui::IntegerSetting(vlsui::Tr("Задержка размножения"), &p.fertility_delay, 0, p.botMaxLifetime, vlsui::Tr("%d тиков"),
            vlsui::Tr("Минимальный возраст размножения для новых ботов. Между рождениями эта задержка не повторяется; уже живущие боты сохраняют прежний порог."));
        ImGui::Checkbox(vlsui::Tr("Без мутаций при рождении"), &p.noMutations);
        vlsui::ItemTooltip(vlsui::Tr("Отключает наследственные мутации при рождении. Ручные изменения мозга и мутаген остаются доступны."));
        ImGui::Checkbox(vlsui::Tr("Гибель при попытке атаки"), &p.noPredators);
        vlsui::ItemTooltip(vlsui::Tr("Бот погибает, когда мозг выбирает атаку, даже если перед ним нет жертвы. Это жёсткий отбор против атакующего поведения."));
    }
    if (ImGui::CollapsingHeader(vlsui::Tr("Сезоны")))
    {
        ImGui::Checkbox(vlsui::Tr("Использовать сезоны"), &p.useSeasons);
        vlsui::ItemTooltip(vlsui::Tr("Периодически меняет награду за фотосинтез на суше. Под водой сезонный множитель не применяется."));
        vlsui::IntegerSetting(vlsui::Tr("Интервал смены сезона"), &p.seasonInterval, 200, 4000, vlsui::Tr("%d тиков"),
            vlsui::Tr("Число тиков между сменами сезона при включённых сезонах."));
    }
    ImGui::Spacing();
    if (ImGui::Button(vlsui::Tr("Вернуть начальные условия…"), ImVec2(-1, 34)))
        feedback.Confirm(vlsui::Tr("Сбросить условия среды?"), vlsui::Tr("Параметры среды вернутся к начальным значениям режима. Объекты и время мира сохранятся."), [this] {
            field->params.Reset();
            RecordChartSample(true, vlsui::Tr("Условия среды сброшены"));
            LogPrint(vlsui::Tr("Начальные условия среды восстановлены\r\n"));
        });
    ImGui::End();
}

void Main::DrawChartWindow()
{
	chart.DrawWindow(showChart);
}


void Main::DrawBotBrainWindow()
{
    // The selected bot keeps its last neuron values for the window (the
    // network values themselves are only a temporary buffer during think()).
    const bool selectedBot = selectedObject && selectedObject->type() == bot &&
        field->ValidateObjectExistance(selectedObject);
    Bot::SetObservedBot(selectedBot ? (Bot*)selectedObject : nullptr);

    if (!showBrain)
    {
        nn_renderer.history.Clear();
        nn_renderer.ResetSelection();
        if (selectedBot) ((Bot*)selectedObject)->CompactBrain();
        return;
    }
    if (!selectedBot)
    {
        Deselect();
        return;
    }
    auto bot = (Bot*)selectedObject;
    nn_renderer.history.SetOwner(selectedObject);
    // Views give the bot its own genome copy: edits do not touch relatives.
    auto current = bot->GetActiveBrain();
    auto initial = bot->GetInitialBrain();
    const auto action = vlsui::DrawBrainWindow(showBrain, brainToShow, &current, &initial,
        nn_renderer, bot->GetNeuronSummary(), BiasMultiplier, WeightMultiplier, true, ticknum, simulate);
    bot->RecheckBrain();
    if (!showBrain)
    {
        nn_renderer.history.Clear();
        nn_renderer.ResetSelection();
        bot->CompactBrain();
    }
    // A tick can remove the selected bot. Finish all brain access first.
    if (action == vlsui::BrainAction::ToggleRun) SwitchPause();
    if (action == vlsui::BrainAction::Step) MakeStep();
}

void Main::DrawAAWindow()
{
	if (showAutomaticAdaptation)
	{
		auto_adapt->DrawWindow(&showAutomaticAdaptation);
	}
}

void Main::DrawFieldScrollbars()
{
	field->ClampViewOffset();

	SDL_Rect viewport = field->GetViewportRect();
	int maxViewX = field->GetMaxViewX();
	int maxViewY = field->GetMaxViewY();

	if ((maxViewX <= 0) and (maxViewY <= 0))
	{
		return;
	}

	ImGuiWindowFlags flags =
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoScrollWithMouse;

	PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
	PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));

	if (maxViewX > 0)
	{
		SetNextWindowBgAlpha(1.0f);
		SetNextWindowPos({ viewport.x * 1.0f, (viewport.y + viewport.h) * 1.0f });
		SetNextWindowSize({ viewport.w * 1.0f, FieldScrollbarSize * 1.0f });

		Begin("##FieldScrollXWindowCB3", NULL, flags);
		{
			PushItemWidth(viewport.w * 1.0f);
			SliderInt("##FieldScrollXCB3", &Field::viewX, 0, maxViewX, "");
			PopItemWidth();
		}
		End();
	}

	if (maxViewY > 0)
	{
		SetNextWindowBgAlpha(1.0f);
		SetNextWindowPos({ (viewport.x + viewport.w) * 1.0f, viewport.y * 1.0f });
		SetNextWindowSize({ FieldScrollbarSize * 1.0f, viewport.h * 1.0f });

		Begin("##FieldScrollYWindowCB3", NULL, flags);
		{
			VSliderInt("##FieldScrollYCB3", { FieldScrollbarSize * 1.0f, viewport.h * 1.0f }, &Field::viewY, 0, maxViewY, "");
		}
		End();
	}

	PopStyleVar(3);

	field->ClampViewOffset();
}

void Main::DrawModeSwitchWindow()
{
}

void Main::DrawModeSwitchConfirmWindow()
{
	if (showModeSwitchConfirm)
	{
		OpenPopup(vlsui::Tr("Подтверждение смены режима##CB3"));
		showModeSwitchConfirm = false;
	}

	if (BeginPopupModal(vlsui::Tr("Подтверждение смены режима##CB3"), NULL, ImGuiWindowFlags_AlwaysAutoResize))
	{
		TextWrapped(vlsui::Tr("Переключение режима остановит текущую симуляцию и создаст новый мир Classic. Текущий мир не конвертируется."));

		if (Button(vlsui::Tr("Переключить"), { 120, 30 }))
		{
			requestedMode = SimulationMode::Classic;
			modeSwitchRequested = true;
			CloseCurrentPopup();
		}

		SameLine();

		if (Button(vlsui::Tr("Отмена"), { 90, 30 }))
		{
			CloseCurrentPopup();
		}

		EndPopup();
	}
}

void Main::DrawWindows()
{
	//ImGUI demo window
	#ifdef ShowGUIDemoWindow
		DrawDemoWindow();
	#endif

	DrawSidePanelWindow();
	DrawFieldScrollbars();
	DrawModeSwitchWindow();

	//Below windows that are hidden at startup

	DrawSaveLoadWindow();
	DrawDangerousWindow();
	DrawAdaptationWindow();
	DrawChartWindow();
	DrawBotBrainWindow();
	DrawAAWindow();
	DrawModeSwitchConfirmWindow();
	DrawSavedBotPicker();
	feedback.Draw();
}

void Main::MouseClick()
{
	if (!feedback.HasConfirmation() && !io->WantCaptureMouse)
	{
		if (field->IsInBoundsScreenCoords(mouseState.mouseX, mouseState.mouseY))
		{
			Point fieldCoords = field->ScreenCoordsToLocal(mouseState.mouseX, mouseState.mouseY);

			if (fieldCoords.x < 0)
			{
				fieldCoords.x = 0;
			}
			else if (fieldCoords.x >= FieldCellsWidth)
			{
				fieldCoords.x = FieldCellsWidth - 1;
			}

			Object* obj = field->GetObjectLocalCoords(fieldCoords.x, fieldCoords.y);

			if (mouseFunc == mouse_select)
			{
				if (obj)
				{
					if (obj->type() == bot)
					{
						if (selectedObject != obj)
						{
							const bool reopenBrain = showBrain;
							Deselect();
							showBrain = reopenBrain;
						}
						selectedObject = obj;
						revealSelection = true;
						field->TrackObject(selectedObject);
					}
				}
				else
				{
					Deselect();
				}
			}
			else if (mouseFunc == mouse_remove)
			{
				Deselect();
				BrushIterate(fieldCoords, [](uint X, uint Y, Field* field) 
					{ 
						field->RemoveObject(X, Y); 
					}
				);
			}
			else if (mouseFunc == mouse_place_rock)
			{
				BrushIterate(fieldCoords, [](uint X, uint Y, Field* field) 
					{ 
						field->ObjectAddOrReplace(new Rock(X, Y)); 
					}
				);
			}
			else if (mouseFunc == mouse_from_file)
			{
				if (!obj)
				{
					std::unique_ptr<Object> loaded(saver.LoadObject(savedBotPicker.sourcePath));
					if (!loaded || loaded->type() != bot)
					{
						savedBotPicker.ClearSource();
						LoadFilenames();
						savedBotPicker.Open();
						return;
					}
					loaded->x = fieldCoords.x;
					loaded->y = fieldCoords.y;
					loaded->energy = field->params.botMaxEnergy;
					if (field->AddObject(loaded.get()))
					{
						loaded.release();
						showFirstPopulationHint = false;
						LogPrint(vlsui::Tr("Объект загружен\r\n"));
					}
				}
			}
			else if (mouseFunc == mouse_force_mutation)
			{
				BrushIterate(fieldCoords, [](uint X, uint Y, Field* field)
					{
						Bot* obj = (Bot*)field->GetObjectLocalCoords(X, Y);

						if (obj)
						{
							if (obj->type() == bot)
							{
								obj->Mutagen();
							}
						}
					}
				);
			}
		}
	}
}

bool Main::Render()
{	
	//Limit FPS
	TimePoint currentTickFps = clock.now();

	if (renderType == noRender)
	{
		fpsInterval = 1000 / GUI_FPSWhenNoRender;
	}
	else
	{
		if (limitFPS > 0)
		{
			fpsInterval = 1000 / limitFPS;
		}
		else
		{
			fpsInterval = 0;
		}
	}

	if (TimeMSBetween(currentTickFps, lastTickFps) < fpsInterval)
	{
		return false;
	}
	else
	{
		lastTickFps = currentTickFps;
	}

	if (selectedObject &&
		(!field->ValidateObjectExistance(selectedObject) || selectedObject->type() != bot))
	{
		Deselect();
	}

	//Begin frame

	//Clear background
	UpdateWindowSize();
	SDLBeginScene();

	//Render
	if (renderType != noRender)
	{
		field->draw(renderType);

		//Highlight selected object
		HighlightSelection();

		++fpsCounter;
	}

	// Capture the phase used by HighlightSelection before advancing the field cursor.
	nn_renderer.view.fieldCursorVisible = cursorShow;
	SelectionShadowScreen();

	//Draw GUI
	GUIStartFrame();

	DrawWindows();

	EndFrame();

	//Present scene
	SDLPresentScene();

	//Calculate fps
	if (TimeMSBetween(currentTickFps, lastSecondTickFps) >= 1000)
	{
		lastSecondTickFps = currentTickFps;

		realFPS = fpsCounter;
		fpsCounter = 0;
	}

	return true;
}

void Main::RunWithNoRender()
{
	limit_ticks_per_second = 0;
	renderType = noRender;

	Start();
}

void Main::RunWithMinimumRender()
{
	limit_ticks_per_second = 0;
	limitFPS = 25;
	renderType = natural;

	Start();
}

void Main::Print(string s)
{
	LogPrint(s.c_str());
}


void Main::ClearWorld()
{
	Deselect();

	field->RemoveAllObjects();
	showFirstPopulationHint = true;

	ticknum = 0;
	chart.ClearChart();
	RecordChartSample(true, vlsui::Tr("Мир очищен"));
}


}
