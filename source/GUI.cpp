
#include "Language.h"
#include "GUI.h"
#include "UITheme.h"
#include "BrainWindow.h"



void InitImGUI()
{
	ImGui::CreateContext();

	io = &ImGui::GetIO();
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
	ImGui::DestroyContext();
}



void GUIStartFrame()
{
	ImGui_ImplSDLRenderer_NewFrame();
	ImGui_ImplSDL2_NewFrame();
	ImGui::NewFrame();
}



void Main::DrawDemoWindow()
{
	ImGui::SetNextWindowBgAlpha(1.0f);
	ImGui::SetNextWindowPos({ 20.0f,20.0f });

	ImGui::ShowDemoWindow();
}

void Main::DrawMainWindow()
{
	ImGui::SetNextWindowBgAlpha(1.0f);
	ImGui::SetNextWindowSize({ GUIWindowWidth * 1.0f, 135.0f });
	ImGui::SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, InterfaceBorder * 1.0f });

	ImGui::Begin(vlsui::Tr("Главное"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		//FPS text 
		ImGui::Text(vlsui::Tr("шаги: %i"), ticknum);
		ImGui::Text(vlsui::Tr("(интервал %i, тиков/с: %i, кадров/с: %i)"), limit_interval, realTPS, realFPS);
		ImGui::Text(vlsui::Tr("Всего объектов: %i"), field->GetNumObjects());
		ImGui::Text(vlsui::Tr("Всего ботов: %i"), field->GetNumBots());

		//Show season name
		/*
		switch (season)
		{
		case summer:
			ImGui::Text(vlsui::Tr("Сезон: лето"));
			break;
		case autumn:
			ImGui::Text(vlsui::Tr("Сезон: осень"));
			break;
		case winter:
			ImGui::Text(vlsui::Tr("Сезон: зима"));
			break;
		case spring:
			ImGui::Text(vlsui::Tr("Сезон: весна"));
			break;
		}

		ImGui::SameLine();
		ImGui::Text(" ( %i )", ChangeSeasonInterval - changeSeasonCounter);*/

		//Neural net params and FOV x
		ImGui::Text(vlsui::Tr("Слоев: %i, нейронов: %i, сдвиг X: %i"), NumNeuronLayers, NeuronsInLayer, field->renderX);

		//Simulation seed and unique id
		ImGui::Text(vlsui::Tr("Зерно: %i, id симуляции: %i"), seed, id);

	}
	ImGui::End();
}


void Main::DrawSystemWindow()
{
	ImGui::SetNextWindowBgAlpha(1.0f);
	ImGui::SetNextWindowSize({ GUIWindowWidth * 1.0f, 70.0f });
	ImGui::SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 140.0f });

	ImGui::Begin(vlsui::Tr("Система"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
	{
		ImGui::TextColored(vlsui::Palette().diagnostic, vlsui::Tr("Платформа"));
		ImGui::SameLine();
		ImGui::Text(" %s", SDL_GetPlatform());

		ImGui::SameLine();

		ImGui::TextColored(vlsui::Palette().diagnostic, vlsui::Tr("Ядер процессора: %d"), SDL_GetCPUCount());

		ImGui::TextColored(vlsui::Palette().diagnostic, vlsui::Tr("Память: %.2f ГБ"), SDL_GetSystemRAM() / 1024.0f);

		ImGui::SameLine();

		ImGui::Text(vlsui::Tr(", потоков: %u"), field->GetNumThreads());
	}
	ImGui::End();
}

void Main::DrawControlsWindow()
{
	ImGui::SetNextWindowBgAlpha(1.0f);
	ImGui::SetNextWindowSize({ GUIWindowWidth * 1.0f, 160.0f });
	ImGui::SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 220.0f });

	ImGui::Begin(vlsui::Tr("Управление"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		if (ImGui::Button((simulate) ? vlsui::Tr("Стоп") : vlsui::Tr("Старт"), { 200, 25 }))
		{
			Pause();
		}

		//Sliders
		ImGui::PushItemWidth(200);
		ImGui::SliderInt(vlsui::Tr("лимит тиков"), &limit_ticks_per_second, 0, GUI_Max_tps, "%d");
		ImGui::SliderInt(vlsui::Tr("лимит кадров"), &limitFPS, 0, GUI_Max_fps, "%d");

		ImGui::SliderInt(vlsui::Tr("энергия ФС"), &(field->photosynthesisReward), 0, GUI_Max_food);
		ImGui::SliderInt(vlsui::Tr("кисть"), &brushSize, GUI_Max_brush, 0, "%d");
	}
	ImGui::End();
}

void Main::DrawSelectionWindow()
{
	ImGui::SetNextWindowBgAlpha(1.0f);
	ImGui::SetNextWindowSize({ GUIWindowWidth * 1.0f, 150.0f });
	ImGui::SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 390.0f });

	ImGui::Begin(vlsui::Tr("Выбор"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		if (selectedObject)
		{
			if (field->ValidateObjectExistance(selectedObject))
			{
				//Object info
				ImGui::Text(vlsui::Tr("тип: бот  X: %i, Y: %i"), selectedObject->x, selectedObject->y);
				ImGui::Text(vlsui::Tr("возраст: %i / %i"), selectedObject->GetLifetime(), MaxBotLifetime);
				ImGui::Text(vlsui::Tr("энергия: %i (ФС: %i, охота: %i)"), selectedObject->energy, ((Bot*)selectedObject)->GetEnergyFromPS(), ((Bot*)selectedObject)->GetEnergyFromKills());

				//Mutation markers
				int m[NumberOfMutationMarkers];
				memcpy(m, ((Bot*)selectedObject)->GetMarkers(), sizeof(m));
				ImGui::Text(vlsui::Tr("метки: {"));

				repeat(NumberOfMutationMarkers)
				{
					ImGui::SameLine();
					ImGui::Text("%i", m[i]);
				}

				ImGui::SameLine();
				ImGui::Text("}");

				//Color
				Uint8 c[3];

				memcpy(c, ((Bot*)selectedObject)->GetColor(), sizeof(c));
				ImGui::Text(vlsui::Tr("цвет: {%i, %i, %i}"), c[0], c[1], c[2]);

				ImGui::SameLine();
				ImGui::TextColored(ImVec4(((c[0] * 1.0f) / 255.0f), ((c[1] * 1.0f) / 255.0f), ((c[2] * 1.0f) / 255.0f), 1.0f), "*****");

				ImGui::SameLine();
				if (ImGui::Button(vlsui::Tr("Новый"), { 55, 20 }))
				{
					field->RepaintBot((Bot*)selectedObject, Bot::GetRandomColor(), 1);
				}

				if (ImGui::Button(vlsui::Tr("Показать мозг"), { 120, 25 }))
				{
					showBrain = !showBrain;
				}
			}
			else
			{
				Deselect();
			}
		}
	}
	ImGui::End();
}

void Main::DrawRenderWindow()
{
	ImGui::SetNextWindowBgAlpha(1.0f);
	ImGui::SetNextWindowSize({ GUIWindowWidth * 1.0f, 140.0f});
	ImGui::SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 550.0f });

	ImGui::Begin(vlsui::Tr("Вид"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		ImGui::BeginGroup();

		ImGui::Text(vlsui::Tr("Режим:"));

		if (ImGui::BeginTable("##RenderModes", 2))
		{
			ImGui::TableSetupColumn("##RenderModeLeft", ImGuiTableColumnFlags_WidthFixed, 105.0f);
			ImGui::TableSetupColumn("##RenderModeRight", ImGuiTableColumnFlags_WidthFixed, 105.0f);

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::RadioButton(vlsui::Tr("Обычный"), (int*)&renderType, 0);
			ImGui::TableSetColumnIndex(1);
			ImGui::RadioButton(vlsui::Tr("Охота"), (int*)&renderType, 1);

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::RadioButton(vlsui::Tr("Энергия"), (int*)&renderType, 2);
			ImGui::TableSetColumnIndex(1);
			ImGui::RadioButton(vlsui::Tr("Без отрис."), (int*)&renderType, 3);

			ImGui::EndTable();
		}

		ImGui::EndGroup();
	}
	ImGui::End();
}

void Main::DrawConsoleWindow()
{
	ImGui::SetNextWindowBgAlpha(1.0f);
	ImGui::SetNextWindowSize({ GUIWindowWidth * 1.0f, 120.0f });
	ImGui::SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 700.0f});

	ImGui::Begin(vlsui::Tr("Журнал"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		ImGui::PushStyleColor(ImGuiCol_ChildBg, vlsui::Palette().logBackground);

		ImGui::BeginChild("scrolling", ImVec2(240, 80), true);
		{
			ImGui::TextUnformatted(logText.Buf.Data);

			if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
				ImGui::SetScrollHereY(1.0f);
		}
		ImGui::EndChild();

		ImGui::PopStyleColor();
	}
	ImGui::End();
}

void Main::DrawMouseFunctionWindow()
{
	ImGui::SetNextWindowBgAlpha(1.0f);
	ImGui::SetNextWindowSize({ GUIWindowWidth * 1.0f, 130.0f});
	ImGui::SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 830.0f });

	ImGui::Begin(vlsui::Tr("Действие мыши"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{
		ImGui::BeginGroup();

		if (ImGui::BeginTable("##MouseFunctions", 2))
		{
			ImGui::TableSetupColumn("##MouseFunctionLeft", ImGuiTableColumnFlags_WidthFixed, 105.0f);
			ImGui::TableSetupColumn("##MouseFunctionRight", ImGuiTableColumnFlags_WidthFixed, 105.0f);

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::RadioButton(vlsui::Tr("Выбрать"), (int*)&mouseFunc, 0);
			ImGui::TableSetColumnIndex(1);
			ImGui::RadioButton(vlsui::Tr("Удалить"), (int*)&mouseFunc, 1);

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::RadioButton(vlsui::Tr("Камень"), (int*)&mouseFunc, 2);
			ImGui::TableSetColumnIndex(1);
			ImGui::RadioButton(vlsui::Tr("Из файла"), (int*)&mouseFunc, 3);

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::RadioButton(vlsui::Tr("Мутировать"), (int*)&mouseFunc, 4);

			ImGui::EndTable();
		}

		ImGui::EndGroup();
	}
	ImGui::End();
}

void Main::DrawAdditionalsWindow()
{
	ImGui::SetNextWindowBgAlpha(1.0f);
	ImGui::SetNextWindowSize({ 320.0f, 115.0f });
	ImGui::SetNextWindowPos({ (2 * FieldX + FieldWidth) * 1.0f, 945.0f });

	ImGui::Begin(vlsui::Tr("Окна"), NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
	{

		const ImVec2 windowButtonSize = { 92, 28 };

		if (ImGui::Button(vlsui::Tr("Файлы"), windowButtonSize))
		{
			LoadFilenames();

			showSaveLoad = !showSaveLoad;
		}
		ImGui::SameLine();

		if (ImGui::Button(vlsui::Tr("Инструменты"), windowButtonSize))
		{
			showDangerous = !showDangerous;
		}
		ImGui::SameLine();

		if (ImGui::Button(vlsui::Tr("Среда"), windowButtonSize))
		{
			showAdaptation = !showAdaptation;
		}

		if (ImGui::Button(vlsui::Tr("График"), windowButtonSize))
		{
			showChart = !showChart;
		}
		ImGui::SameLine();

		if (ImGui::Button(vlsui::Tr("Инфо"), windowButtonSize))
		{
			showInfo = !showInfo;
		}

		ImGui::SameLine();

		if (ImGui::Button(vlsui::Tr("Выход"), windowButtonSize))
		{
			showExitConfirm = true;
		}

	}
	ImGui::End();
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
		Pause();
	if (actions.step)
		MakeStep();
	if (actions.saves)
	{
		LoadFilenames();
		showSaveLoad = true;
	}
	bool chooseBot = false;
	mouseFunc = (MouseFunction)vlsui::DrawWorkspaceTools(layout, (int)mouseFunc, brushSize, 0,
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
					if (object->type == bot)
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
				ImGui::Text(vlsui::Tr("Возраст: %i / %i"), selectedObject->GetLifetime(), MaxBotLifetime);
				ImGui::Text(vlsui::Tr("Энергия: %i / %i"), selectedObject->energy, MaxPossibleEnergyForABot);
				vlsui::DrawLevel((float)selectedObject->energy / MaxPossibleEnergyForABot);
				vlsui::DrawFeedingSources(selectedBot->GetEnergyFromPS(), selectedBot->GetEnergyFromKills(),
					selectedBot->GetEnergyFromOrganics());

				ImGui::TextDisabled(vlsui::Tr("Метки родства"));
				for (int i = 0; i < NumberOfMutationMarkers; ++i)
				{
					if (i)
						ImGui::SameLine();
					ImGui::Text("%i", ((Bot *)selectedObject)->GetMarkers()[i]);
				}
				Uint8 color[3];
				memcpy(color, ((Bot *)selectedObject)->GetColor(), sizeof(color));
				ImGui::ColorButton("##ClassicBotColor",
								   ImVec4(color[0] / 255.0f, color[1] / 255.0f, color[2] / 255.0f, 1.0f),
								   ImGuiColorEditFlags_NoTooltip, ImVec2(28.0f, 28.0f));
				ImGui::SameLine();
				if (vlsui::PanelButton(vlsui::Tr("Цвет линии"), ImVec2(130.0f, 28.0f)))
				{
					field->RepaintBot((Bot *)selectedObject, Bot::GetRandomColor(), 1);
				}
				vlsui::ItemTooltip(vlsui::Tr("Перекрасить выбранного бота и его близких родственников в случайный цвет."));
				ImGui::SameLine();
				if (vlsui::PanelButton(vlsui::Tr("Мозг"), ImVec2(-1.0f, 28.0f)))
				{
					showBrain = !showBrain;
				}
			}
			else
			{
				if (selectedObject)
				{
					Deselect();
				}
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
			ImGui::SliderInt("##InspectorPS", &field->photosynthesisReward, 0, GUI_Max_food, "%d");
			ImGui::Checkbox(vlsui::Tr("Появление яблок"), &field->params.spawnApples);
			if (vlsui::PanelButton(vlsui::Tr("Все условия среды"), ImVec2(-1.0f, 34.0f)))
				showAdaptation = true;
			vlsui::ItemTooltip(vlsui::Tr("C · ограничения размножения, отбор, органика и остальные условия"));
			vlsui::SectionTitle(vlsui::Tr("Отрисовка"));
			ImGui::TextDisabled(vlsui::Tr("Лимит кадров в секунду"));
			ImGui::SetNextItemWidth(-1.0f);
			ImGui::SliderInt("##InspectorFPS", &limitFPS, 0, GUI_Max_fps, vlsui::Tr("%d кадров/с"));
			ImGui::TextWrapped(vlsui::Tr("0 — без ограничения. Режимы просмотра и отключение отрисовки находятся на нижней панели."));

			ImGui::EndChild();
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem(vlsui::Tr("Мир")))
		{
			ImGui::BeginChild("##WorldInspectorContent", ImVec2(0.0f, 0.0f), false);
			vlsui::SectionTitle(vlsui::Tr("Состояние мира"));
			if (ImGui::BeginTable("##ClassicMetrics", 2, ImGuiTableFlags_SizingStretchSame))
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
				ImGui::EndTable();
			}

			vlsui::SectionTitle(vlsui::Tr("Быстрые действия"));
			float actionWidth = vlsui::HalfWidth();
			if (vlsui::PanelButton(vlsui::Tr("Стена"), ImVec2(actionWidth, 34.0f)))
			{
				PlaceWorldWall();
			}
			vlsui::ItemTooltip(vlsui::Tr("Вертикальная стена в X=0 (F2)"));
			ImGui::SameLine();
			if (vlsui::PanelButton(vlsui::Tr("Органика"), ImVec2(actionWidth, 34.0f)))
			{
				DropWorldOrganics();
			}
			vlsui::ItemTooltip(vlsui::Tr("Насыпать органику в верхней части мира (F3)"));

			vlsui::SectionTitle(vlsui::Tr("Быстрое сохранение"), vlsui::Tr("отдельный слот Classic"));
			if (vlsui::PanelButton(vlsui::Tr("Сохранить F5"), ImVec2(actionWidth, 34.0f)))
			{
				QuickSaveWorld();
			}
			vlsui::ItemTooltip(vlsui::Tr("F5 — перезаписывает быстрый слот Classic"));
			ImGui::SameLine();
			const bool hasClassicQuickSave = std::filesystem::exists(QuicksaveFilename);
			ImGui::BeginDisabled(!hasClassicQuickSave);
			if (vlsui::PanelButton(vlsui::Tr("Загрузить F9"), ImVec2(actionWidth, 34.0f)))
			{
				QuickLoadWorld();
			}
			ImGui::EndDisabled();
			vlsui::ItemTooltip(hasClassicQuickSave ? vlsui::Tr("F9 — заменяет текущий мир быстрым сохранением")
												   : vlsui::Tr("Быстрое сохранение Classic еще не создано"));

			if (ImGui::CollapsingHeader(vlsui::Tr("Техническая информация")))
			{
				ImGui::Text(vlsui::Tr("Платформа: %s"), SDL_GetPlatform());
				ImGui::Text(vlsui::Tr("Процессоры: %d"), SDL_GetCPUCount());
				ImGui::Text(vlsui::Tr("Память: %.2f ГБ"), SDL_GetSystemRAM() / 1024.0f);
				ImGui::Text(vlsui::Tr("Потоки симуляции: %u"), field->GetNumThreads());
				ImGui::TextDisabled("Seed %i  •  ID %i", seed, id);
				ImGui::TextDisabled(vlsui::Tr("Слоев %i  •  нейронов %i"), NumNeuronLayers, NeuronsInLayer);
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
			if (ImGui::BeginTable("##ClassicWindows", 2, ImGuiTableFlags_SizingStretchSame))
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
				if (vlsui::PanelButton(vlsui::Tr("Справка"), ImVec2(-1.0f, 34.0f)))
					showInfo = !showInfo;
				ImGui::TableSetColumnIndex(1);
				if (vlsui::PanelButton(vlsui::Tr("Выход"), ImVec2(-1.0f, 34.0f)))
					showExitConfirm = true;
				ImGui::EndTable();
			}

			vlsui::SectionTitle(vlsui::Tr("Режим симуляции"));
			if (vlsui::ColoredButton(vlsui::Tr("Перейти в CyberBiology3"), ImVec2(-1.0f, 36.0f), vlsui::Accent()))
			{
				RequestSimulationMode(SimulationMode::CyberBiology3);
			}

			if (ImGui::CollapsingHeader(vlsui::Tr("Журнал")))
			{
				ImGui::BeginChild("##ClassicLog", ImVec2(0.0f, 100.0f), true);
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

	vlsui::DrawWorkspaceFooter(layout, "Classic", simulate, displayedBots, displayedObjects, ticknum, realTPS, realFPS,
		displayMode, showChart, [this](const ImVec2& size) { chart.PlotPreview(size, showChart); });
	renderType = (RenderTypes)displayMode;

	if (showFirstPopulationHint && ticknum == 0 && mouseFunc == mouse_select && renderType != noRender)
	{
		if (vlsui::DrawEmptyWorld(layout.world))
			SpawnInitialPopulation();
	}
}

void Main::DrawFieldScrollbars()
{
	field->ClampViewOffset();

	SDL_Rect viewport = field->GetViewportRect();
	int maxViewX = field->GetMaxViewX();
	int maxViewY = field->GetMaxViewY();

	if ((maxViewX <= 0) && (maxViewY <= 0))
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

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));

	if (maxViewX > 0)
	{
		ImGui::SetNextWindowBgAlpha(1.0f);
		ImGui::SetNextWindowPos({ viewport.x * 1.0f, (viewport.y + viewport.h) * 1.0f });
		ImGui::SetNextWindowSize({ viewport.w * 1.0f, FieldScrollbarSize * 1.0f });

		ImGui::Begin("##FieldScrollXWindow", NULL, flags);
		{
			ImGui::PushItemWidth(viewport.w * 1.0f);
			ImGui::SliderInt("##FieldScrollX", &Field::viewX, 0, maxViewX, "");
			ImGui::PopItemWidth();
		}
		ImGui::End();
	}

	if (maxViewY > 0)
	{
		ImGui::SetNextWindowBgAlpha(1.0f);
		ImGui::SetNextWindowPos({ (viewport.x + viewport.w) * 1.0f, viewport.y * 1.0f });
		ImGui::SetNextWindowSize({ FieldScrollbarSize * 1.0f, viewport.h * 1.0f });

		ImGui::Begin("##FieldScrollYWindow", NULL, flags);
		{
			ImGui::VSliderInt("##FieldScrollY", { FieldScrollbarSize * 1.0f, viewport.h * 1.0f }, &Field::viewY, 0, maxViewY, "");
		}
		ImGui::End();
	}

	ImGui::PopStyleVar(3);

	field->ClampViewOffset();
}

void Main::DrawSavedBotPicker()
{
	savedBotPicker.Draw(allFilenames, activeMode, [this](const std::filesystem::path& path)
	{
		std::unique_ptr<Object> object(saver.LoadObject(path));
		if (!object || object->type != bot) return false;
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

	ImGui::SetNextWindowBgAlpha(1.0f);
	vlsui::PrepareToolWindow(ImVec2(860.0f, 600.0f), ImVec2(680.0f, 480.0f));

	vlsui::BeginToolWindow(vlsui::Tr("Сохранения и загрузка"), &showSaveLoad);
	{
		ImGui::TextColored(vlsui::Accent(), "CLASSIC");
		ImGui::SameLine();
		ImGui::TextDisabled("/ SavedObjects");
		ImGui::TextDisabled(vlsui::Tr("Сохранения этого режима отделены от CyberBiology3 и используют собственный быстрый слот."));

		vlsui::SectionTitle(vlsui::Tr("Новое сохранение"), vlsui::Tr("пустое имя создаст имя по дате и времени"));
		bool newNameInputActive = false;
		const bool canSaveBot = selectedObject && field->ValidateObjectExistance(selectedObject);

		if (ImGui::BeginTable("##ClassicCreateSave", 3, ImGuiTableFlags_SizingStretchProp))
		{
			ImGui::TableSetupColumn("##ClassicSaveName", ImGuiTableColumnFlags_WidthStretch, 1.7f);
			ImGui::TableSetupColumn("##ClassicSaveWorld", ImGuiTableColumnFlags_WidthStretch, 1.0f);
			ImGui::TableSetupColumn("##ClassicSaveBot", ImGuiTableColumnFlags_WidthStretch, 1.0f);
			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::SetNextItemWidth(-1.0f);
			ImGui::InputTextWithHint("##ClassicNewSaveName", vlsui::Tr("Имя нового сохранения"), newSaveFileName, sizeof(newSaveFileName));
			newNameInputActive = ImGui::IsItemActive();

			ImGui::TableSetColumnIndex(1);
			if (vlsui::ColoredButton(vlsui::Tr("Сохранить мир"), ImVec2(-1.0f, 34.0f), vlsui::Accent()))
			{
				SaveWorldToNamedFile();
			}

			ImGui::TableSetColumnIndex(2);
			ImGui::BeginDisabled(!canSaveBot);
			if (ImGui::Button(vlsui::Tr("Сохранить бота"), ImVec2(-1.0f, 34.0f)))
			{
				SaveSelectedObjectToNamedFile();
			}
			ImGui::EndDisabled();
			vlsui::ItemTooltip(canSaveBot ? vlsui::Tr("Сохранить выбранного бота") : vlsui::Tr("Сначала выберите бота в мире"));
			ImGui::EndTable();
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
		ImGui::TextDisabled(vlsui::Tr("Файлов: %d"), visibleFiles);
		ImGui::SameLine();
		const float refreshWidth = 105.0f;
		ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - refreshWidth);
		if (ImGui::Button(vlsui::Tr("Обновить"), ImVec2(refreshWidth, 0.0f)))
		{
			LoadFilenames();
		}

		float fileTableHeight = ImGui::GetContentRegionAvail().y - 145.0f;
		if (fileTableHeight < 100.0f)
			fileTableHeight = 100.0f;

		if (ImGui::BeginTable("##SaveFiles", 4,
			ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
			ImGuiTableFlags_Resizable, ImVec2(0.0f, fileTableHeight)))
		{
			ImGui::TableSetupColumn(vlsui::Tr("Имя"), ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn(vlsui::Tr("Размер"), ImGuiTableColumnFlags_WidthFixed, 70.0f);
			ImGui::TableSetupColumn(vlsui::Tr("Режим"), ImGuiTableColumnFlags_WidthFixed, 130.0f);
			ImGui::TableSetupColumn(vlsui::Tr("Дата"), ImGuiTableColumnFlags_WidthFixed, 125.0f);
			ImGui::TableHeadersRow();

			if (visibleFiles == 0)
			{
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::TextDisabled(showBotSaves ? vlsui::Tr("Сохранённых ботов пока нет") : vlsui::Tr("Сохранённых миров пока нет"));
			}

			for (int i = 0; i < allFilenames.size(); ++i)
			{
				if (showBotSaves ? allFilenames[i].fileType != "бот" : !allFilenames[i].isWorld) continue;
				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);
				if (vlsui::DrawSaveRow(allFilenames[i], allFilenames[i].isSelected, true))
					SelectFile(i);
			}

			ImGui::EndTable();
		}

		bool renameInputActive = false;
		if (selectedFile)
		{
			if (ImGui::BeginTable("##ClassicRenameRow", 3, ImGuiTableFlags_SizingStretchProp))
			{
				ImGui::TableSetupColumn("##ClassicRenameLabel", ImGuiTableColumnFlags_WidthFixed, 85.0f);
				ImGui::TableSetupColumn("##ClassicRenameInput", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("##ClassicRenameButton", ImGuiTableColumnFlags_WidthFixed, 145.0f);
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::AlignTextToFramePadding();
				ImGui::TextUnformatted(vlsui::Tr("Имя файла"));
				ImGui::TableSetColumnIndex(1);
				ImGui::SetNextItemWidth(-1.0f);
				ImGui::InputText("##RenameFileName", renameFileName, sizeof(renameFileName));
				renameInputActive = ImGui::IsItemActive();
				ImGui::TableSetColumnIndex(2);
				if (ImGui::Button(vlsui::Tr("Переименовать"), ImVec2(-1.0f, 0.0f)))
				{
					RenameSelectedFile();
				}
				ImGui::EndTable();
			}
		}
		else
		{
			ImGui::TextDisabled(vlsui::Tr("Выберите сохранение, чтобы загрузить, переименовать или удалить его."));
		}

		saveFileNameInputActive = newNameInputActive || renameInputActive;
		const bool canLoadSelected = selectedFile && selectedFile->mode == activeMode;

		if (selectedFile && !canLoadSelected)
		{
			ImGui::TextColored(vlsui::Warning(), vlsui::Tr("Файл создан в другом или устаревшем режиме и не может быть загружен в Classic."));
		}

		if (ImGui::BeginTable("##ClassicFileActions", 2, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::BeginDisabled(!canLoadSelected);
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
			ImGui::EndDisabled();

			ImGui::TableSetColumnIndex(1);
			ImGui::BeginDisabled(!selectedFile);
			if (ImGui::Button(vlsui::Tr("Удалить в корзину"), ImVec2(-1.0f, 34.0f)))
			{
				DeleteSelectedFile();
			}
			ImGui::EndDisabled();
			ImGui::EndTable();
		}
	}
	ImGui::End();
}

void Main::DrawDangerousWindow()
{
    if (!showDangerous) return;
    vlsui::PrepareToolWindow(ImVec2(460, 240), ImVec2(340, 200));
    vlsui::BeginToolWindow(vlsui::Tr("Инструменты"), &showDangerous);
    ImGui::TextWrapped(vlsui::Tr("Эти действия меняют весь мир. Перед выполнением появится подтверждение."));
    if (vlsui::ColoredButton(vlsui::Tr("Очистить мир…"), ImVec2(-1, 36), vlsui::Palette().danger))
        feedback.Confirm(vlsui::Tr("Очистить мир?"), vlsui::Tr("Будут удалены все объекты, обнулено время и очищена история графиков. Условия среды сохранятся."), [this] {
            ClearWorld();
            LogPrint(vlsui::Tr("Мир очищен\r\n"));
        });
    if (ImGui::Button(vlsui::Tr("Удалить всех ботов…"), ImVec2(-1, 36)))
        feedback.Confirm(vlsui::Tr("Удалить всех ботов?"), vlsui::Tr("Все живые боты будут удалены без превращения в органику. Камни и пища останутся."), [this] {
            Deselect();
            for (int x = 0; x < FieldCellsWidth; ++x)
                for (int y = 0; y < FieldCellsHeight; ++y)
                    if (auto* o = field->GetObjectLocalCoords(x, y); o && o->type == bot)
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
        vlsui::ProbabilitySlider(vlsui::Tr("Гибель без движения вправо в воде"), &p.adaptation_DeathChance_Winds,
            vlsui::Tr("При проверке в воде бот может погибнуть, если за период ни разу не увеличил координату X."));
        vlsui::IntegerSetting(vlsui::Tr("Период проверки движения вправо"), &p.adaptation_StepsNum_Winds, 0, 20, vlsui::Tr("%d + 1 тиков в воде"),
            vlsui::Tr("Проверка выполняется через значение + 1 тиков пребывания в воде. 0 — проверка каждый тик в воде."));
        vlsui::ProbabilitySlider(vlsui::Tr("Гибель при недостатке движений по Y"), &p.adaptation_forceBotMovements,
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
        vlsui::ProbabilitySlider(vlsui::Tr("Запрет рождения без посещения суши"), &p.adaptation_botShouldBeOnLandOnceToMultiply,
            vlsui::Tr("Если бот ещё не был на суше, рождение отменяется с этой вероятностью. В Classic энергия на попытку размножения при этом уже потрачена."));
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

    ImGui::Spacing();
    if (ImGui::Button(vlsui::Tr("Вернуть начальные условия…"), ImVec2(-1, 34)))
        feedback.Confirm(vlsui::Tr("Сбросить условия среды?"), vlsui::Tr("Настройки отбора, воды, ила и пищи вернутся к начальным значениям. Награда за фотосинтез, объекты и время мира сохранятся."), [this] {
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


void Main::DrawInfoWindow()
{
	if (showInfo)
	{
		ImGui::SetNextWindowBgAlpha(1.0f);
		vlsui::PrepareToolWindow(ImVec2(720.0f, 700.0f), ImVec2(560.0f, 500.0f));

		vlsui::BeginToolWindow(vlsui::Tr("Инфо"), &showInfo);
		{
			ImGui::Text(vlsui::Tr("Горячие клавиши"));

			if (ImGui::BeginTable("##Hotkeys", 2,
				ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
				ImGuiTableFlags_Resizable, ImVec2(0.0f, 390.0f)))
			{
				ImGui::TableSetupColumn(vlsui::Tr("Клавиша"), ImGuiTableColumnFlags_WidthFixed, 165.0f);
				ImGui::TableSetupColumn(vlsui::Tr("Действие"), ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableHeadersRow();

				struct hotkey_info
				{
					const char* key;
					const char* action;
				};

				const hotkey_info hotkeys[] =
				{
					{ vlsui::Tr("Space или Pause"), vlsui::Tr("Старт/стоп симуляции") },
					{ "Num +", vlsui::Tr("Один шаг вперед, если симуляция на паузе") },
					{ "F1", vlsui::Tr("Создать стартовую группу случайных ботов") },
					{ "F2", vlsui::Tr("Поставить вертикальную стену из камней в X=0") },
					{ "F3", vlsui::Tr("Насыпать органику в верхней части мира") },
					{ "Num 1", vlsui::Tr("Обычный режим вида") },
					{ "Num 2", vlsui::Tr("Режим \"Охота\"") },
					{ "Num 3", vlsui::Tr("Режим \"Энергия\"") },
					{ "Num 4", vlsui::Tr("Без отрисовки поля") },
					{ "Left / Right", vlsui::Tr("Двигать камеру по X") },
					{ "Shift + Left / Right", vlsui::Tr("Двигать камеру быстрее") },
					{ "Home", vlsui::Tr("Сбросить сдвиг камеры к X=0") },
					{ "PageUp / PageDown", vlsui::Tr("Прыжок камеры по X") },
					{ "End", vlsui::Tr("Прыгнуть к первому найденному боту") },
					{ "Z", vlsui::Tr("Окно файлов") },
					{ "X", vlsui::Tr("Окно опасных действий") },
					{ "C", vlsui::Tr("Окно среды") },
					{ "V", vlsui::Tr("Окно графика") },
					{ "B", vlsui::Tr("Окно мозга выбранного бота") },
				};

				const int numHotkeys = (int)(sizeof(hotkeys) / sizeof(hotkeys[0]));

				for (int i = 0; i < numHotkeys; ++i)
				{
					ImGui::TableNextRow();

					ImGui::TableSetColumnIndex(0);
					ImGui::TextUnformatted(hotkeys[i].key);

					ImGui::TableSetColumnIndex(1);
					ImGui::TextWrapped(hotkeys[i].action);
				}

				ImGui::EndTable();
			}

			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();
			ImGui::Text(vlsui::Tr("Мышь"));

			if (ImGui::BeginTable("##MouseControlsInfo", 2,
				ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable,
				ImVec2(0.0f, 0.0f)))
			{
				ImGui::TableSetupColumn(vlsui::Tr("Действие"), ImGuiTableColumnFlags_WidthFixed, 165.0f);
				ImGui::TableSetupColumn(vlsui::Tr("Описание"), ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableHeadersRow();

				struct mouse_info
				{
					const char* input;
					const char* action;
				};

				const mouse_info mouseControls[] =
				{
					{ vlsui::Tr("ЛКМ по клетке"), vlsui::Tr("Выполнить выбранную функцию мыши: выбрать бота, удалить, поставить камень, загрузить объект из файла или мутировать.") },
					{ vlsui::Tr("Колесико"), vlsui::Tr("Приблизить или отдалить поле относительно курсора. Отдаление ограничено размером области поля в окне.") },
					{ vlsui::Tr("Зажать СКМ"), vlsui::Tr("Перетаскивать поле для просмотра увеличенного участка.") },
				};

				const int numMouseControls = (int)(sizeof(mouseControls) / sizeof(mouseControls[0]));

				for (int i = 0; i < numMouseControls; ++i)
				{
					ImGui::TableNextRow();

					ImGui::TableSetColumnIndex(0);
					ImGui::TextUnformatted(mouseControls[i].input);

					ImGui::TableSetColumnIndex(1);
					ImGui::TextWrapped(mouseControls[i].action);
				}

				ImGui::EndTable();
			}
		}
		ImGui::End();
	}
}

void Main::DrawExitConfirmWindow()
{
	if (showExitConfirm)
	{
		ImGui::OpenPopup(vlsui::Tr("Подтверждение выхода"));
		showExitConfirm = false;
	}

	if (ImGui::BeginPopupModal(vlsui::Tr("Подтверждение выхода"), NULL, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::Text(vlsui::Tr("Выйти из приложения?"));

		if (ImGui::Button(vlsui::Tr("Да"), { 90, 30 }))
		{
			terminate = true;
			ImGui::CloseCurrentPopup();
		}

		ImGui::SameLine();

		if (ImGui::Button(vlsui::Tr("Нет"), { 90, 30 }))
		{
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}

void Main::DrawModeSwitchConfirmWindow()
{
	if (showModeSwitchConfirm)
	{
		ImGui::OpenPopup(vlsui::Tr("Подтверждение смены режима"));
		showModeSwitchConfirm = false;
	}

	if (ImGui::BeginPopupModal(vlsui::Tr("Подтверждение смены режима"), NULL, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::TextWrapped(vlsui::Tr("Переключение режима остановит текущую симуляцию и создаст новый мир %s. Текущий мир не конвертируется."),
			SimulationModeName(pendingMode));

		if (ImGui::Button(vlsui::Tr("Переключить"), { 120, 30 }))
		{
			SwitchSimulationMode(pendingMode);
			ImGui::CloseCurrentPopup();
		}

		ImGui::SameLine();

		if (ImGui::Button(vlsui::Tr("Отмена"), { 90, 30 }))
		{
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}

void Main::DrawBotBrainWindow()
{
    // The selected bot keeps its last neuron values for the window (the
    // network values themselves are only a temporary buffer during think()).
    const bool selectedBot = selectedObject && selectedObject->type == bot &&
        field->ValidateObjectExistance(selectedObject);
    Bot::SetObservedBot(selectedBot ? (Bot*)selectedObject : nullptr);

    if (!showBrain)
    {
        nn_renderer.history.Clear();
        nn_renderer.ResetSelection();
        return;
    }
    if (!selectedBot)
    {
        Deselect();
        return;
    }
    auto selected = (Bot*)selectedObject;
    nn_renderer.history.SetOwner(selectedObject);
    // Views give the bot its own genome copy: edits do not touch relatives.
    auto current = selected->GetActiveBrain();
    auto initial = selected->GetInitialBrain();
    const auto action = vlsui::DrawBrainWindow(showBrain, brainToShow, &current, &initial,
        nn_renderer, selected->GetNeuronSummary(), 1.0f, 1.0f, false, ticknum, simulate);
    selected->RecheckBrain();
    // A tick can remove the selected bot. Finish all brain access first.
    if (action == vlsui::BrainAction::ToggleRun) Pause();
    if (action == vlsui::BrainAction::Step) MakeStep();
}

void Main::DrawWindows()
{
	//ImGUI demo window
	#ifdef ShowGUIDemoWindow
		DrawDemoWindow();
	#endif

	DrawSidePanelWindow();
	DrawFieldScrollbars();

	//Below windows that are hidden at startup

	DrawSaveLoadWindow();
	DrawDangerousWindow();
	DrawAdaptationWindow();
	DrawChartWindow();
	DrawBotBrainWindow();
	DrawInfoWindow();
	DrawExitConfirmWindow();
	DrawModeSwitchConfirmWindow();
	DrawSavedBotPicker();
	feedback.Draw();
}

void Main::HandleFieldNavigation()
{
	if (feedback.HasConfirmation()) return;
	if (!IsClassicMode())
	{
		if (cb3Runtime)
		{
			cb3Runtime->HandleFieldNavigation();
			CheckRuntimeRequests();
		}
		return;
	}

	bool middleDown = (mouseState.buttons & SDL_BUTTON(SDL_BUTTON_MIDDLE)) != 0;
	bool mouseOverField = field->IsInBoundsScreenCoords(mouseState.mouseX, mouseState.mouseY);

	if ((mouseState.wheel != 0) && mouseOverField && !io->WantCaptureMouse)
	{
		field->ZoomAtScreenPoint(mouseState.mouseX, mouseState.mouseY, mouseState.wheel);
	}

	if (middleDown)
	{
		if (!fieldPanActive)
		{
			if (mouseOverField && !io->WantCaptureMouse)
			{
				fieldPanActive = true;
				fieldPanMouseX = mouseState.mouseX;
				fieldPanMouseY = mouseState.mouseY;
			}
		}
		else
		{
			field->PanView(mouseState.mouseX - fieldPanMouseX, mouseState.mouseY - fieldPanMouseY);
			fieldPanMouseX = mouseState.mouseX;
			fieldPanMouseY = mouseState.mouseY;
		}
	}
	else
	{
		fieldPanActive = false;
	}
}

void Main::MouseClick()
{
	if (!IsClassicMode())
	{
		if (cb3Runtime)
		{
			cb3Runtime->HandleMouseClick();
			CheckRuntimeRequests();
		}
		return;
	}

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
					if (obj->type == bot)
					{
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

				for (int cx = -brushSize; cx < brushSize + 1; ++cx)
				{
					for (int cy = -brushSize; cy < brushSize + 1; ++cy)
					{
						if (field->IsInBounds(fieldCoords.x + cx, fieldCoords.y + cy))
							field->RemoveObject(fieldCoords.x + cx, fieldCoords.y + cy);
					}
				}
			}
			else if (mouseFunc == mouse_place_rock)
			{
				for (int cx = -brushSize; cx < brushSize + 1; ++cx)
				{
					for (int cy = -brushSize; cy < brushSize + 1; ++cy)
					{
						if (field->IsInBounds(fieldCoords.x + cx, fieldCoords.y + cy))
						{
							obj = field->GetObjectLocalCoords(fieldCoords.x + cx, fieldCoords.y + cy);

							if (!obj)
							{
								field->AddObject(new Rock(fieldCoords.x + cx, fieldCoords.y + cy));
							}
						}
					}
				}
			}
			else if (mouseFunc == mouse_from_file)
			{
				if (!obj)
				{
					std::unique_ptr<Object> loaded(saver.LoadObject(savedBotPicker.sourcePath));
					if (!loaded || loaded->type != bot)
					{
						savedBotPicker.ClearSource();
						LoadFilenames();
						savedBotPicker.Open();
						return;
					}
					loaded->x = fieldCoords.x;
					loaded->y = fieldCoords.y;
					loaded->energy = MaxPossibleEnergyForABot;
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
				for (int cx = -brushSize; cx < brushSize + 1; ++cx)
				{
					for (int cy = -brushSize; cy < brushSize + 1; ++cy)
					{
						if (field->IsInBounds(fieldCoords.x + cx, fieldCoords.y + cy))
						{
							Bot* obj = (Bot*)field->GetObjectLocalCoords(fieldCoords.x + cx, fieldCoords.y + cy);

							if (obj)
							{
								if (obj->type == bot)
								{
									obj->Mutagen();
								}
							}
						}
					}
				}
			}
		}
	}
}

bool Main::Render()
{
	if (!IsClassicMode())
	{
		if (cb3Runtime)
		{
			bool rendered = cb3Runtime->Render();
			CheckRuntimeRequests();
			return rendered;
		}
		return false;
	}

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
		(!field->ValidateObjectExistance(selectedObject) || selectedObject->type != bot))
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

	ImGui::EndFrame();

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


void Main::ClearWorld()
{
	if (!IsClassicMode() || !field)
	{
		return;
	}

	Deselect();

	field->RemoveAllObjects();
	showFirstPopulationHint = true;

	ticknum = 0;
	chart.ClearChart();
	RecordChartSample(true, vlsui::Tr("Мир очищен"));
}
