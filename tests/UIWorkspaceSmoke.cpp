// Headless integration checks: renders the real UI into RAM using SDL software
// rendering. It never creates a desktop window, captures the screen, or sends input.
#ifdef TEST_CB3
#include "../source/cb3/Main.h"
#else
#include "../source/Main.h"
#endif
#include "../source/UITheme.h"
#include "../source/BrainWindow.h"
#include "../source/EcosystemChart.h"
#include "imgui_internal.h"
#include "implot_internal.h"
#include <SDL_image.h>

#include <cassert>
#include <crtdbg.h>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <filesystem>

#undef main

#ifdef TEST_CB3
namespace cb3
{
#endif

struct InterfaceSmokeTest
{
    // Test-owned editable snapshots keep assertions independent of production
    // storage and never allocate expanded arrays inside population genomes.
    struct BrainSnapshot
    {
        NeuronRow initial[NumNeuronLayers];
        NeuronRow active[NumNeuronLayers];
        bool activeIsOptimizedInitial;
        BrainSnapshot(const BrainGenome& g) : activeIsOptimizedInitial(g.activeIsOptimizedInitial)
        {
#ifdef TEST_CB3
            g.ReadInitial(initial); g.ReadActive(active);
#else
            memcpy(initial, g.initial, sizeof(initial)); memcpy(active, g.active, sizeof(active));
#endif
        }
        bool SameNeurons(const BrainSnapshot& other) const
        {
            return brain::SameNeurons(initial, other.initial) && brain::SameNeurons(active, other.active);
        }
        bool SameNeurons(const BrainGenome& other) const { return SameNeurons(BrainSnapshot(other)); }
    };
    // Exercise AddObject on a real worker tick without depending on random brains.
    struct BirthProbe : Object
    {
        BirthProbe(int x, int y) : Object(x, y)
        {
#ifndef TEST_CB3
            type = abstract;
#endif
        }
        int tick() override
        {
            auto* child = new Bot(x + 1, y, 500);
            auto state = child->GetPersistentState();
            state.stunned = 1000;
            child->SetPersistentState(state);
            assert(pField->AddObject(child));
            return 1;
        }
    };

    static void CreateTextures()
    {
#ifdef TEST_CB3
        ImageFactory::CreateImages();
#else
        Apple::CreateImage();
        Bot::CreateImage();
        Organics::CreateImage();
#endif
    }

    static void Frame(Main& app, SDL_Surface* surface, float x = -100, float y = -100, bool down = false, int button = 0)
    {
        windowWidth = surface->w;
        windowHeight = surface->h;
        io->DisplaySize = ImVec2((float)windowWidth, (float)windowHeight);
        io->DeltaTime = 1.0f / 60.0f;
        io->MousePos = ImVec2(x, y);
        for (int i = 0; i < 3; ++i) io->MouseDown[i] = down && i == button;
        SDLBeginScene();
        ImGui_ImplSDLRenderer_NewFrame();
        ImGui::NewFrame();
        if (app.renderType != noRender) app.field->draw(app.renderType);
        app.DrawWindows();
        ImGui::Render();
        ImGui_ImplSDLRenderer_RenderDrawData(ImGui::GetDrawData());
        SDL_RenderPresent(renderer);
        const auto header = ImGui::FindWindowByName("##WorkspaceHeader");
        assert(header && !header->ScrollbarX && !header->ScrollbarY);
        assert(header->Size.y == 64 && header->ContentSize.y <= 36.0f);
        assert(ImGui::FindWindowByName("##WorkspaceInspector"));
        assert(ImGui::FindWindowByName("##WorkspaceTools"));
        const auto layout = vlsui::CalculateLayout(windowWidth, windowHeight);
        assert(layout.world.x == 10 && layout.tools.x > layout.inspector.x);
        const auto footer = ImGui::FindWindowByName("##WorkspaceFooter");
        if (footer && footer->ScrollbarY)
        {
            std::fprintf(stderr, "Footer overflow at %dx%d: content %.1f, available %.1f\n",
                windowWidth, windowHeight, footer->ContentSize.y, footer->InnerRect.GetHeight());
            IMG_SavePNG(surface, "footer-overflow.png");
        }
        assert(footer && !footer->ScrollbarX && !footer->ScrollbarY);
    }

    static void Click(Main& app, SDL_Surface* surface, float x, float y, int button = 0)
    {
        Frame(app, surface, x, y);
        Frame(app, surface, x, y, true, button);
        Frame(app, surface, x, y, false, button);
    }

    static void ConfirmAction(Main& app, SDL_Surface* surface, bool accept)
    {
        assert(app.feedback.HasConfirmation());
        Frame(app, surface); Frame(app, surface);
        const auto popup = ImGui::FindWindowByName(vlsui::ActionFeedback::ConfirmationTitle);
        assert(popup && popup->Active);
        assert(popup->Pos.x >= 0 && popup->Pos.x + popup->Size.x <= surface->w);
        const float x = popup->WorkRect.Min.x + popup->WorkRect.GetWidth() * (accept ? .75f : .25f);
        Click(app, surface, x, popup->DC.CursorMaxPos.y - 17);
        assert(!app.feedback.HasConfirmation());
    }

    static void CheckActionFeedback(Main& app, SDL_Surface* surface)
    {
        app.feedback.ClearNotices();
        const auto originalCount = CountBots(app);
        const auto originalTick = app.ticknum;
        app.QuickSaveWorld();
        assert(!app.feedback.Success().empty());
        app.SelectFile(-1);
        app.RenameSelectedFile();
        assert(app.feedback.Error() == "Файл не выбран");
        app.QuickSaveWorld();
        assert(app.feedback.Error() == "Файл не выбран"); // Success must not hide an error.
        app.showSaveLoad = true;
        Frame(app, surface); Frame(app, surface);
        assert(IMG_SavePNG(surface, "action-error.png") == 0);
        const auto notice = ImGui::FindWindowByName("##ActionNotice");
        assert(notice && notice->Active && !(notice->Flags & ImGuiWindowFlags_NoInputs));
        const float line = ImGui::GetTextLineHeight(), spacing = ImGui::GetStyle().ItemSpacing.y;
        Click(app, surface, notice->WorkRect.Min.x + 90,
            notice->WorkRect.Min.y + 2 * (line + spacing) + ImGui::GetFrameHeight() * .5f);
        assert(app.feedback.Error().empty());
        Frame(app, surface);
        assert(ImGui::FindWindowByName("##ActionNotice")->Flags & ImGuiWindowFlags_NoInputs);
        app.showSaveLoad = false;
        app.feedback.ClearNotices();

        // Open the actual destructive-action button, then cancel by Escape and button.
        app.showDangerous = true;
        Frame(app, surface); Frame(app, surface);
        const auto tools = ImGui::FindWindowByName("Инструменты");
        const char* description = "Эти действия меняют весь мир. Перед выполнением появится подтверждение.";
        const float textHeight = ImGui::CalcTextSize(description, nullptr, false, tools->WorkRect.GetWidth()).y;
        const float x = tools->WorkRect.GetCenter().x;
        const float y = tools->WorkRect.Min.y + textHeight + spacing + 18;
        Click(app, surface, x, y);
        assert(app.feedback.HasConfirmation() && CountBots(app) == originalCount);
        assert(!app.MakeStep() && app.ticknum == originalTick);
        Frame(app, surface); Frame(app, surface);
        assert(ImGui::FindWindowByName(vlsui::ActionFeedback::ConfirmationTitle)->Active);
        assert(IMG_SavePNG(surface, "action-confirmation.png") == 0);
        BrainEscape(app, surface);
        assert(!app.feedback.HasConfirmation() && CountBots(app) == originalCount);
        Click(app, surface, x, y);
        ConfirmAction(app, surface, false);
        assert(CountBots(app) == originalCount && app.ticknum == originalTick);
        Click(app, surface, x, y + 44);
        ConfirmAction(app, surface, false);
        assert(CountBots(app) == originalCount);
        Click(app, surface, x, y + 44);
        ConfirmAction(app, surface, true);
        assert(CountBots(app) == 0 && app.ticknum == originalTick);
        app.QuickLoadWorld(); ConfirmAction(app, surface, true);
        Click(app, surface, x, y + 88);
        ConfirmAction(app, surface, true);
        assert(CountBots(app) == originalCount && app.ticknum == 0);
        assert(app.chart.history.samples.size() == 1 && app.chart.history.samples.back().lastTick == 0);
        app.QuickLoadWorld(); ConfirmAction(app, surface, true);
        Click(app, surface, x, y);
        ConfirmAction(app, surface, true);
        assert(CountBots(app) == 0 && app.ticknum == 0);
        app.showDangerous = false;
        app.QuickLoadWorld();
        assert(CountBots(app) == 0);
        app.SelectFile(-1); app.allFilenames.clear(); // Pending load owns its path.
        ConfirmAction(app, surface, true);
        assert(CountBots(app) == originalCount && app.ticknum == originalTick);
        app.LoadFilenames();

        // Merely viewing percentages must not round or change stored engine values.
        const auto originalParams = app.field->params;
        app.field->params.adaptation_landBirthBlock = 333;
        app.showAdaptation = true;
        app.feedback.ClearNotices();
        Frame(app, surface); Frame(app, surface);
        const auto environment = ImGui::FindWindowByName("Условия среды");
        assert(environment && environment->Active && !environment->ScrollbarX);
        assert(app.field->params.adaptation_landBirthBlock == 333);
        assert(IMG_SavePNG(surface, "environment-explained.png") == 0);
        ImGui::SetScrollY(environment, environment->ScrollMax.y);
        Frame(app, surface); Frame(app, surface);
        auto resetConditions = [&] {
            Click(app, surface, environment->WorkRect.GetCenter().x, environment->DC.CursorMaxPos.y - 17);
        };
        resetConditions(); ConfirmAction(app, surface, false);
        assert(app.field->params.adaptation_landBirthBlock == 333);
        resetConditions(); ConfirmAction(app, surface, true);
        assert(app.field->params.adaptation_landBirthBlock == 0 && CountBots(app) == originalCount);
        app.showAdaptation = false;
        app.field->params = originalParams;
        app.feedback.ClearNotices();
        Frame(app, surface);
    }

    static unsigned CountBots(Main& app)
    {
        unsigned count = 0;
        for (int x = 0; x < FieldCellsWidth; ++x)
            for (int y = 0; y < FieldCellsHeight; ++y)
                if (auto obj = app.field->GetObjectLocalCoords(x, y))
                {
#ifdef TEST_CB3
                    count += obj->type() == bot;
#else
                    count += obj->type == bot;
#endif
                }
        return count;
    }

    static void CheckDisplayModes(Main& app, SDL_Surface* surface)
    {
        const auto footer = ImGui::FindWindowByName("##WorkspaceFooter");
        const auto layout = vlsui::CalculateLayout(windowWidth, windowHeight);
        const auto table = ImGui::TableFindByID(footer->GetID("##WorkspaceStats"));
        assert(table);
        float x = layout.compact
            ? footer->Pos.x + footer->WindowPadding.x + ImGui::CalcTextSize("Режим просмотра").x + ImGui::GetStyle().ItemSpacing.x
            : table->Columns[1].WorkMinX;
        const float y = layout.compact ? footer->Pos.y + footer->WindowPadding.y + 15.0f
            : table->OuterRect.Min.y + ImGui::GetTextLineHeight() + ImGui::GetStyle().ItemSpacing.y + 15.0f;
        const auto originalCount = CountBots(app);
        for (int mode = 0; mode < 4; ++mode)
        {
            const float width = ImGui::CalcTextSize(vlsui::DisplayModeNames[mode]).x + ImGui::GetStyle().FramePadding.x * 2.0f;
            assert(x + width <= footer->Pos.x + footer->Size.x - footer->WindowPadding.x);
            Click(app, surface, x + width * 0.5f, y);
            assert((int)app.renderType == mode);
            assert(CountBots(app) == originalCount);
            x += width + ImGui::GetStyle().ItemSpacing.x;
        }
        app.renderType = (RenderTypes)0;
        Frame(app, surface);
    }

    static void CheckFeeding(Main& app, SDL_Surface* surface)
    {
        const auto bot = (Bot*)app.selectedObject;
        const auto originalState = bot->GetPersistentState();
        struct Example { int ps, prey, organic; vlsui::FeedingType type; };
        using enum vlsui::FeedingType;
        for (const auto& example : {Example{0, 0, 0, Unknown}, {19, 0, 0, Unknown},
            {20, 0, 0, Photosynthetic}, {0, 50, 0, Predator}, {0, 0, 50, Organic},
            {100, 100, 100, Mixed}, {40, 20, 0, Photosynthetic}, {39, 21, 0, Mixed}})
        {
            auto state = originalState;
            state.energyFromPS = example.ps;
            state.energyFromPredation = example.prey;
            state.energyFromOrganics = example.organic;
            bot->SetPersistentState(state);
            Frame(app, surface);
            assert(bot->GetEnergyFromOrganics() == example.organic);
            assert(vlsui::ClassifyFeeding(bot->GetEnergyFromPS(), bot->GetEnergyFromKills(), bot->GetEnergyFromOrganics()) == example.type);
            if (example.type == Predator) assert(IMG_SavePNG(surface, "predator-inspector.png") == 0);
            if (example.type == Photosynthetic) assert(IMG_SavePNG(surface, "photosynthetic-inspector.png") == 0);
        }
        bot->SetPersistentState(originalState);
    }

#ifdef TEST_CB3
    struct MutationProbe : Bot
    {
        using Bot::Bot;
        void LegacyMutagen()
        {
            ChangeMutationMarker();
            BrainGenome* own = genome.MakeUnique();
            for (uint i = 0; i < (1 + RandomVal(MutateNeuronsMaximum + 1)); ++i)
                brain::Mutate(own->EditInitial());
            own->activeIsOptimizedInitial = false;
#ifdef ChangeColorSlightly
            color.RandomChange(BotColorChangeMin, BotColorChangeMax);
#endif
#ifdef UseRandomColorOccasionaly
            if (RandomPercentX10(RandomColorChancePercentX10)) RandomizeColor();
#endif
            UpdateActiveBrain();
        }
        void SetMemoryPattern() { memset(brainMemory, 1, sizeof(brainMemory)); }
        void AssertMutationState(const MutationProbe& other) const
        {
            assert(!memcmp(mutationMarkers, other.mutationMarkers, sizeof(mutationMarkers)));
            assert(nextMarker == other.nextMarker);
            assert(!memcmp(color.c, other.color.c, sizeof(color.c)));
            assert(!memcmp(color.change_vector, other.color.change_vector, sizeof(color.change_vector)));
            assert(!memcmp(brainMemory, other.brainMemory, sizeof(brainMemory)));
            for (const auto& row : brainMemory) for (int8_t m : row) assert(m == 0);
            assert(GetGenome().SameNeurons(other.GetGenome()));
            assert(GetGenome().activeIsOptimizedInitial && other.GetGenome().activeIsOptimizedInitial);
        }
    };

    static void CheckCb3MutationSharing(Main& app)
    {
        app.ClearWorld();
        const bool noMutations = app.field->params.noMutations;
        app.field->params.noMutations = false;
        size_t sharedNoOps = 0, changed = 0, editedNoOps = 0;
        for (unsigned fixture = 0; fixture < 3; ++fixture)
        {
            srand(932 + fixture);
            MutationProbe parent(20, 20, 500);
            if (fixture == 0)
            {
                auto initial = parent.GetInitialBrain();
                for (uint l = 0; l < NumNeuronLayers; ++l)
                    for (auto& n : initial.allNeurons[l]) n.SetZero();
                // A newborn rebuilds the active brain from this empty initial brain.
                MutationProbe empty(20, 20, 500, &parent, false);
                parent.ShareGenome(empty.GetGenomeRef());
            }
            if (fixture == 2)
            {
                parent.GetActiveBrain().allNeurons[NeuronOutputLayerIndex][0].bias = 77;
                parent.RecheckBrain();
                assert(!parent.GetGenome().activeIsOptimizedInitial);
            }
            auto state = parent.GetPersistentState();
            state.nextMarker = NumberOfMutationMarkers - 1; // Exercise marker wrap.
            parent.SetPersistentState(state);
            const BrainSnapshot original(parent.GetGenome());
            for (unsigned seed = 0; seed < 512; ++seed)
            {
                srand(seed);
                MutationProbe expected(21, 20, 500, &parent, false);
                expected.LegacyMutagen();
                const int expectedRandom = rand();
                srand(seed);
                MutationProbe actual(21, 20, 500, &parent, true);
                assert(rand() == expectedRandom);
                actual.AssertMutationState(expected);
                const bool same = brain::SameNeurons(BrainSnapshot(actual.GetGenome()).initial, original.initial);
                assert((actual.GetGenomeRef().get() == parent.GetGenomeRef().get()) ==
                    (same && original.activeIsOptimizedInitial));
                assert(original.SameNeurons(parent.GetGenome()));
                if (!same) ++changed;
                else if (original.activeIsOptimizedInitial) ++sharedNoOps;
                else ++editedNoOps;
                if (same && original.activeIsOptimizedInitial)
                {
                    // The brain inspector keeps its observed parent's genome private.
                    Bot::SetObservedBot(&parent);
                    srand(seed);
                    MutationProbe observedChild(21, 20, 500, &parent, true);
                    assert(rand() == expectedRandom);
                    assert(observedChild.GetGenomeRef().get() != parent.GetGenomeRef().get());
                    observedChild.AssertMutationState(expected);
                    Bot::SetObservedBot(nullptr);
                }

                // Mutagen must clear private memory and update color/markers even
                // when no brain changes. Use matching bots sharing the parent genome.
                expected.ShareGenome(parent.GetGenomeRef());
                actual.ShareGenome(parent.GetGenomeRef());
                expected.SetMemoryPattern(); actual.SetMemoryPattern();
                srand(seed + 9000); expected.LegacyMutagen();
                const int afterMutagen = rand();
                srand(seed + 9000); actual.Mutagen();
                assert(rand() == afterMutagen);
                actual.AssertMutationState(expected);
            }
        }
        assert(sharedNoOps && changed && editedNoOps);
        std::printf("CB3 bot mutations: %zu shared no-ops, %zu changed, %zu edited-active no-ops\n",
            sharedNoOps, changed, editedNoOps);
        app.field->params.noMutations = noMutations;
    }

    static void CheckCb3Brain(Main& app)
    {
        BotNeuralNet brain;
        // A unit-weight input feeds every output, including sums outside -1..1.
        for (uint i = 0; i < NumOutputNeurons; ++i)
            brain.allNeurons[0][0].AddConnection(NeuronOutputLayerIndex, i, 50);
        for (int bias : {-50, 0, 50})
        {
            for (uint i = 0; i < NumOutputNeurons; ++i)
                brain.allNeurons[NeuronOutputLayerIndex][i].bias = bias;
            for (float sum : {-5.0f, -0.51f, -0.5f, -0.49f, 0.0f, 0.49f, 0.5f, 0.51f, 5.0f})
            {
                BrainInput input{};
                input.energy = sum;
                brain.Process(input);
                const auto output = brain.GetOutput();
                const float value = sum + bias * BiasMultiplier;
                for (uint i = 0; i < NumOutputNeurons; ++i)
                {
                    const int expected = i < 2
                        ? (value >= 0.5f ? 1 : value <= -0.5f ? -1 : 0)
                        : (value >= 0.5f ? 1 : 0);
                    assert(output.fields[i] == expected);
                    assert(brain.allValues[NeuronOutputLayerIndex][i] == expected);
                }
            }
        }

        // Exercise the actual lookup and turn for all eight headings and no turn.
        uint tick = 2000;
        for (int x = -1; x <= 1; ++x)
            for (int y = -1; y <= 1; ++y)
            {
                app.ClearWorld();
                auto* organism = new Bot(20, 20, 500);
                const auto active = organism->GetActiveBrain();
                for (uint layer = 0; layer < NumNeuronLayers; ++layer)
                    for (auto& neuron : active.allNeurons[layer])
                        neuron.SetZero();
                active.allNeurons[NeuronOutputLayerIndex][0].bias = x * 100;
                active.allNeurons[NeuronOutputLayerIndex][1].bias = y * 100;
                const int target = RotationsReverse[x + 1][y + 1];
                auto state = organism->GetPersistentState();
                state.direction = target < 0 ? 3 : (target + 1) % 8;
                state.stunned = 0;
                organism->SetPersistentState(state);
                assert(app.field->AddObject(organism));
                app.field->tick(tick++);
                assert(app.field->GetObjectLocalCoords(20, 20) == organism);
                assert(organism->GetDirection() == (target < 0 ? 3 : target));
                assert(organism->energy == 500 - EveryTickEnergyPenalty - (target < 0 ? 0 : RotateCost));
            }

        // The real Bot path uses the shared plan, exposes the same observed
        // values, and falls back while a direct editable view is outstanding.
        app.ClearWorld();
        auto* planned = new Bot(20, 20, 500);
        assert(app.field->AddObject(planned));
        Bot::SetObservedBot(planned);
        auto view = planned->GetActiveBrain();
        for (uint layer = 0; layer < NumNeuronLayers; ++layer)
            for (auto& neuron : view.allNeurons[layer]) neuron.SetZero();
        view.allNeurons[0][0].AddConnection(1, 0, 50);
        view.allNeurons[1][0].type = NeuronType::memory;
        view.allNeurons[1][0].AddConnection(NeuronOutputLayerIndex, 0, 50);
        view.allNeurons[0][1].AddConnection(1, 1, 50);
        view.allNeurons[1][1].type = NeuronType::random;
        view.allNeurons[1][1].AddConnection(NeuronOutputLayerIndex, 1, 50);
        planned->RecheckBrain();
        assert(planned->GetGenome().ExecutionStorageBytes() > 0);
        auto compareThink = [&](float energy) {
            NeuronValueRow values[NumNeuronLayers];
            NeuronMemoryRow memory[NumNeuronLayers];
            memcpy(memory, planned->GetBrainMemory(), sizeof(memory));
            BrainInput input{}; input.energy = energy; input.age = .5f;
            srand(1729);
            brain::Process(BrainSnapshot(planned->GetGenome()).active, values, memory, input);
            auto expected = brain::GetOutput(values);
            int expectedRandom = rand();
            srand(1729);
            auto actual = planned->think(input);
            assert(rand() == expectedRandom);
            assert(!memcmp(&expected, &actual, sizeof(expected)));
            assert(!memcmp(values, view.allValues, sizeof(values)));
            assert(!memcmp(memory, planned->GetBrainMemory(), sizeof(memory)));
        };
        for (float value : {1.01f, 0.0f, -1.01f, 1.0f}) compareThink(value);
        view = planned->GetActiveBrain();
        view.allNeurons[NeuronOutputLayerIndex][0].bias = -100;
        compareThink(0.0f); // Before RecheckBrain: stale plan must not be used.
        planned->RecheckBrain();
        compareThink(0.0f);
        Bot::SetObservedBot(nullptr);
        app.ClearWorld();
    }
#endif

    // Relatives share one brain genome until one of them changes (copy-on-write).
    static void CheckGenomeSharing(Main& app)
    {
        app.ClearWorld();
#ifdef TEST_CB3
        const bool noMutations = app.field->params.noMutations;
        app.field->params.noMutations = false;
#endif
        auto* parent = new Bot(20, 20, 500);
        const auto* genome = parent->GetGenomeRef().get();
        assert(genome->RefCount() == 1 && genome->activeIsOptimizedInitial);
#ifdef TEST_CB3
        assert(genome->NeuronStorageBytes() > 0 && genome->EditableStorageBytes() == 0);
#endif

        // A child without mutation only adds a reference to the parent's genome.
        auto* twin = new Bot(21, 20, 500, parent, false);
        assert(twin->GetGenomeRef().get() == genome && genome->RefCount() == 2);
        assert(!memcmp(BrainSnapshot(twin->GetGenome()).active, BrainSnapshot(parent->GetGenome()).active, sizeof(BrainSnapshot(*genome).active)));

        // A changed mutant gets its own copy, the parent is not changed.
        NeuronRow parentInitial[NumNeuronLayers];
        memcpy(parentInitial, BrainSnapshot(*genome).initial, sizeof(parentInitial));
        auto* mutant = new Bot(22, 20, 500, parent, true);
#ifdef TEST_CB3
        for (int i = 0; i < 1000 && mutant->GetGenomeRef().get() == genome; ++i)
            mutant->Mutagen();
#endif
        assert(mutant->GetGenomeRef().get() != genome && genome->RefCount() == 2);
        assert(!memcmp(parentInitial, BrainSnapshot(*genome).initial, sizeof(parentInitial)));
        assert(mutant->GetGenome().activeIsOptimizedInitial);

        // Editing one relative (brain window view) copies, the other keeps the brain.
        const Neuron parentNeuron = BrainSnapshot(*genome).active[1][0];
        const auto edited = twin->GetActiveBrain();
#ifdef TEST_CB3
        assert(twin->GetGenome().EditableStorageBytes() == 2 * sizeof(parentInitial));
#endif
        assert(twin->GetGenomeRef().get() != genome && genome->RefCount() == 1);
        edited.allNeurons[1][0].SetZero();
        edited.allNeurons[1][0].bias = 77;
        assert(!memcmp(&parentNeuron, &BrainSnapshot(*genome).active[1][0], sizeof(Neuron)));
        twin->RecheckBrain();
        assert(!twin->GetGenome().activeIsOptimizedInitial);
        // Its child must not inherit the edited active brain, only the initial one.
        auto* grandchild = new Bot(23, 20, 500, twin, false);
        assert(grandchild->GetGenomeRef().get() != twin->GetGenomeRef().get());
        assert(grandchild->GetGenome().activeIsOptimizedInitial);

        // Global mutation of a sharing bot copies too.
        auto* sibling = new Bot(24, 20, 500, parent, false);
        assert(sibling->GetGenomeRef().get() == genome && genome->RefCount() == 2);
#ifdef TEST_CB3
        for (int i = 0; i < 1000 && sibling->GetGenomeRef().get() == genome; ++i)
            sibling->Mutagen();
#else
        // Classic Mutagen mutates the genes with a 10% chance.
        for (int i = 0; i < 1000 && sibling->GetGenomeRef().get() == genome; ++i)
            sibling->Mutagen();
#endif
        assert(sibling->GetGenomeRef().get() != genome && genome->RefCount() == 1);
        assert(!memcmp(parentInitial, BrainSnapshot(*genome).initial, sizeof(parentInitial)));

        // Memory stays per bot and is cleared for a newborn.
        const auto parentBrain = parent->GetActiveBrain();
        parentBrain.allMemory[1][0] = 1;
        auto* newborn = new Bot(25, 20, 500, parent, false);
        assert(newborn->GetBrainMemory()[1][0] == 0 && parent->GetBrainMemory()[1][0] == 1);

        for (Bot* b : {parent, twin, mutant, grandchild, sibling, newborn})
            delete b;
#ifdef TEST_CB3
        app.field->params.noMutations = noMutations;
#endif
    }

    static void CheckTelemetry(Main& app, SDL_Surface* surface)
    {
        app.ClearWorld();
        assert(app.field->AddObject(new BirthProbe(0, 10)));
        const auto before = app.field->GetTelemetryTotals();
        app.field->tick(1000);
        const auto born = app.field->GetTelemetryTotals();
        assert(born.births == before.births + 1);
        assert(born.added == before.added);
        auto* child = app.field->GetObjectLocalCoords(1, 10);
        assert(child);
        app.field->RemoveObject(1, 10);
        const auto removed = app.field->GetTelemetryTotals();
        assert(removed.deaths == born.deaths && removed.removed == born.removed + 1);

        auto* dying = new Bot(10, 10, 500);
        auto dyingState = dying->GetPersistentState();
        dyingState.stunned = 0;
        dying->SetPersistentState(dyingState);
        dying->energy = 0;
        assert(app.field->AddObject(dying));
        app.field->tick(1001);
        assert(!app.field->GetObjectLocalCoords(10, 10));
        assert(app.field->GetTelemetryTotals().deaths == removed.deaths + 1);

        app.ClearWorld();
        for (int i = 0; i < 5; ++i)
        {
            auto* organism = new Bot(20 + i, 20, (i + 1) * 50);
            auto state = organism->GetPersistentState();
            state.energyFromPS = i == 0 || i == 3 ? 50 : 0;
            state.energyFromPredation = i == 1 || i == 3 ? 50 : 0;
            state.energyFromOrganics = i == 2 || i == 3 ? 50 : 0;
            organism->SetPersistentState(state);
            organism->SetLifetime(i * 10);
            assert(app.field->AddObject(organism));
        }
        const auto snapshot = app.field->ReadTelemetry(25);
        assert(snapshot.values[vlsui::Bots] == 5);
        for (int metric = vlsui::Photosynthetic; metric <= vlsui::UnknownFeeders; ++metric)
            assert(std::abs(snapshot.values[metric] - 20.0) < .001);
        assert(snapshot.values[vlsui::MeanEnergy] == 150);
        assert(snapshot.values[vlsui::AverageAge] == 20);
        assert(snapshot.values[vlsui::LowEnergy] == 20);
        app.ClearWorld();
        const auto empty = app.field->ReadTelemetry(0);
        assert(!std::isfinite(empty.values[vlsui::MeanEnergy]));
        assert(!std::isfinite(empty.values[vlsui::LowEnergy]));
        assert(!std::isfinite(empty.values[vlsui::Photosynthetic]));
        app.QuickLoadWorld();
        ConfirmAction(app, surface, true);
    }

    static void CheckHistory()
    {
        vlsui::TelemetryHistory history;
        double expectedSum = 0, min = 1e30, max = -1e30;
        for (int i = 0; i < 25000; ++i)
        {
            vlsui::TelemetrySnapshot point;
            point.tick = i * 25;
            point.values[vlsui::Bots] = i == 7 ? 1000000 : 1000 + i % 300;
            expectedSum += point.values[vlsui::Bots];
            min = (std::min)(min, point.values[vlsui::Bots]); max = (std::max)(max, point.values[vlsui::Bots]);
            history.Add(point);
        }
        assert(history.samples.size() <= vlsui::TelemetryHistory::Capacity);
        assert(history.samples.front().firstTick == 0 && history.samples.back().lastTick == 24999 * 25);
        assert(history.samples.back().weight == 1);
        double actualSum = 0, actualMin = 1e30, actualMax = -1e30;
        uint64_t observations = 0;
        for (const auto& sample : history.samples)
        {
            actualSum += sample.value[vlsui::Bots] * sample.weight;
            actualMin = (std::min)(actualMin, sample.minimum[vlsui::Bots]); actualMax = (std::max)(actualMax, sample.maximum[vlsui::Bots]);
            observations += sample.weight;
        }
        assert(observations == 25000 && std::abs(actualSum - expectedSum) < .001);
        assert(actualMin == min && actualMax == max);

        vlsui::EcosystemChart chart;
        vlsui::TelemetrySnapshot point;
        point.tick = 100; point.totals = {10, 20, 50, 30};
        chart.Observe(point.tick, point.totals, {}, [&] { return point; }, true);
        point.tick = 125; point.totals = {15, 23, 57, 39};
        chart.Observe(point.tick, point.totals, {}, [&] { return point; }, true);
        const auto& latest = chart.history.samples.back();
        assert(latest.value[vlsui::Births] == 20 && latest.value[vlsui::Deaths] == 12);
        assert(!chart.events.empty());
        const size_t size = chart.history.samples.size();
        point.values[vlsui::Bots] = 500;
        chart.Observe(point.tick, point.totals, {}, [&] { return point; }, true);
        assert(chart.history.samples.size() == size && chart.history.samples.back().value[vlsui::Bots] == 500);
    }

    static void ChartFixture(Main& app)
    {
        app.chart.ClearChart();
        app.ticknum = 20000;
        app.RecordChartSample(true);
        app.chart.history.Clear();
        for (int i = 0; i <= 200; ++i)
        {
            vlsui::TelemetrySnapshot point;
            point.tick = i * 100;
            const double drop = std::exp(-std::pow((i - 125) / 18.0, 2));
            point.values[vlsui::Bots] = 80000 + i * 150 - 30000 * drop;
            point.values[vlsui::Apples] = 5000 + 1500 * std::sin(i / 10.0);
            point.values[vlsui::Organics] = 2000 + 15000 * drop;
            point.values[vlsui::Photosynthetic] = 65 - i * .12;
            point.values[vlsui::Predators] = 10 + i * .08;
            point.values[vlsui::OrganicFeeders] = 8;
            point.values[vlsui::MixedFeeders] = 15 + i * .04;
            point.values[vlsui::UnknownFeeders] = 2;
            point.values[vlsui::MeanEnergy] = 350 - 220 * drop;
            point.values[vlsui::LowEnergy] = 2 + 45 * drop;
            point.values[vlsui::AverageAge] = 60 + 10 * std::sin(i / 15.0);
            point.values[vlsui::Births] = 200 + 60 * std::sin(i / 12.0);
            point.values[vlsui::Deaths] = 180 + 160 * drop;
            point.values[vlsui::AnyPredators] = point.values[vlsui::Bots] * .3;
            app.chart.history.Add(point);
        }
        app.chart.AddEvent(10000, "ФС", "Фотосинтез: 8 → 3");
    }

    static void CheckCharts(Main& app, SDL_Surface* surface, const char* prefix)
    {
        const auto originalTick = app.ticknum;
        ChartFixture(app);
        app.showChart = true;
        Frame(app, surface); Frame(app, surface);
        // Click the real mode and period selectors in the chart window.
        auto select = [&](int column, int choice) {
            auto* window = ImGui::FindWindowByName(vlsui::ChartWindowTitle);
            const auto* table = ImGui::TableFindByID(window->GetID("##ChartControls"));
            const float x = (table->Columns[column].WorkMinX + table->Columns[column].WorkMaxX) * .5f;
            const float y = table->OuterRect.Min.y + table->CellPaddingY + ImGui::GetTextLineHeight() + ImGui::GetStyle().ItemSpacing.y + 11;
            Click(app, surface, x, y);
            Frame(app, surface, x, y); // Let ImGui finish measuring the popup before reading its position.
            const auto* popup = ImGui::FindWindowByName("##Combo_00");
            assert(popup && popup->Active);
            const float row = ImGui::GetTextLineHeightWithSpacing();
            Click(app, surface, popup->Pos.x + 80, popup->Pos.y + popup->WindowPadding.y + row * choice + ImGui::GetTextLineHeight() * .5f);
        };
        select(0, 2);
        assert(app.chart.mode == 2);
        select(1, 1);
        assert(app.chart.period == 1);
        app.chart.period = 0;
        for (int mode = 0; mode < 4; ++mode)
        {
            app.chart.mode = mode;
            app.chart.autoFollow = true;
            Frame(app, surface); Frame(app, surface);
            auto* window = ImGui::FindWindowByName(vlsui::ChartWindowTitle);
            assert(window && window->Active && !(window->Flags & ImGuiWindowFlags_NoMove));
            if (window->ScrollbarY) std::fprintf(stderr, "Chart overflow %s mode %d content %.1f available %.1f\n", prefix, mode, window->ContentSize.y, window->InnerRect.GetHeight());
            char imageName[100]; snprintf(imageName, sizeof(imageName), "%s-chart-%d.png", prefix, mode);
            assert(IMG_SavePNG(surface, imageName) == 0);
            assert(!window->ScrollbarX && !window->ScrollbarY);
            const char* plotId = mode == 2 ? "##EnergyHistory" : "##EcosystemHistory";
            auto* plot = ImPlot::GetCurrentContext()->Plots.GetByKey(window->GetID(plotId));
            assert(plot);
            const ImVec2 hover = plot->PlotRect.GetCenter();
            Frame(app, surface, hover.x, hover.y);
            bool tooltip = false;
            for (const auto* candidate : GImGui->Windows)
                tooltip |= candidate->Active && (candidate->Flags & ImGuiWindowFlags_Tooltip);
            assert(tooltip);
            assert(plot->Axes[ImAxis_X1].Range.Max == 20000);
            app.chart.period = 1;
            Frame(app, surface);
            assert(app.chart.VisibleTicks().first == 15000);
            app.chart.period = 0;
        }
        app.chart.mode = 0;
        app.chart.showAge = true;
        Frame(app, surface); Frame(app, surface);
        assert(!ImGui::FindWindowByName(vlsui::ChartWindowTitle)->ScrollbarY);
        app.chart.showAge = false;
        // Undefined energy and composition after extinction must never reach
        // the SDL renderer as NaN geometry, and must not become zero readings.
        auto emptyPoint = app.field->ReadTelemetry(app.ticknum);
        emptyPoint.tick = 20025;
        emptyPoint.values[vlsui::Bots] = 0;
        for (int metric = vlsui::Photosynthetic; metric <= vlsui::LowEnergy; ++metric)
            emptyPoint.values[metric] = std::numeric_limits<double>::quiet_NaN();
        app.chart.history.Add(emptyPoint);
        for (int mode : {1, 2})
        {
            app.chart.mode = mode;
            Frame(app, surface);
            for (int list = 0; list < ImGui::GetDrawData()->CmdListsCount; ++list)
                for (const auto& vertex : ImGui::GetDrawData()->CmdLists[list]->VtxBuffer)
                    assert(std::isfinite(vertex.pos.x) && std::isfinite(vertex.pos.y));
        }
        app.showChart = false;
        app.chart.mode = 0;
        app.ticknum = originalTick;
        app.chart.ClearChart();
        app.RecordChartSample(true);
        Frame(app, surface);
    }

    static void ClickBrainEdit(Main& app, SDL_Surface* surface, bool randomize, bool mutate = false)
    {
        Frame(app, surface); // Refresh table geometry after a connection count changes.
        const auto parent = ImGui::FindWindowByName(vlsui::BrainWindowTitle);
        ImGuiWindow* details = nullptr;
        for (auto child : parent->DC.ChildWindows)
            if (strstr(child->Name, "##NeuronDetails")) details = child;
        assert(details);
        const auto table = ImGui::TableFindByID(details->GetID("##NeuronConnections"));
        assert(table);
        const float x = details->WorkRect.Min.x + details->WorkRect.GetWidth() * (mutate ? .5f : randomize ? .25f : .75f);
        const float y = table->OuterRect.Max.y + ImGui::GetStyle().ItemSpacing.y + 15.0f
            + (mutate ? 30.0f + ImGui::GetStyle().ItemSpacing.y : 0.0f);
        Click(app, surface, x, y);
    }

    static void CheckBrainEdits(Main& app, SDL_Surface* surface)
    {
        const auto bot = (Bot*)app.selectedObject;
        auto& history = app.nn_renderer.history;
        assert(history.Empty());
        const auto window = ImGui::FindWindowByName(vlsui::BrainWindowTitle);
        const float x = window->Pos.x + window->WindowPadding.x;
        const float y = window->Pos.y + window->TitleBarHeight() + window->WindowPadding.y
            + 28.0f + ImGui::GetStyle().ItemSpacing.y + 14.0f;
        auto undo = [&] { Click(app, surface, x + 46, y); };
        auto redo = [&] { Click(app, surface, x + 92 + ImGui::GetStyle().ItemSpacing.x + 46, y); };
        auto select = [&](int index) {
            const auto point = app.nn_renderer.view.NeuronPosition(1, index);
            Click(app, surface, point.x, point.y);
            assert(app.nn_renderer.selectedNeuron);
        };
        auto roll = [&] {
            const int index = app.nn_renderer.view.selectedIndex;
            const auto count = history.Position(app.brainToShow, 1, index);
            for (int attempt = 0; attempt < 20 && history.Position(app.brainToShow, 1, index) == count; ++attempt)
                ClickBrainEdit(app, surface, true);
            assert(history.Position(app.brainToShow, 1, index) == count + 1);
        };

        // Three edits of A, followed by two edits of B, remain independent.
        roll();
        const Neuron a1 = BrainSnapshot(bot->GetGenome()).active[1][0];
        roll();
        const Neuron a2 = BrainSnapshot(bot->GetGenome()).active[1][0];
        roll();
        const Neuron a3 = BrainSnapshot(bot->GetGenome()).active[1][0];
        assert(history.Size(0, 1, 0) == 3);
        select(3);
        assert(!history.CanUndo(0, 1, 3));
        roll();
        const Neuron b1 = BrainSnapshot(bot->GetGenome()).active[1][3];
        roll();
        BrainSnapshot bothEdited(bot->GetGenome());
        assert(history.Size(0, 1, 3) == 2);
        select(0);
        auto active = bot->GetActiveBrain();
        active.allMemory[1][0] = 1;
        undo();
        undo();
        BrainSnapshot expected(bothEdited);
        expected.active[1][0] = a1;
        assert(expected.SameNeurons(bot->GetGenome()));
        assert(bot->GetBrainMemory()[1][0] == 1);
        redo();
        redo();
        assert(bothEdited.SameNeurons(bot->GetGenome()));

        // Branching B's history must preserve A's redo branch.
        undo();
        select(3);
        undo();
        expected.active[1][0] = a2;
        expected.active[1][3] = b1;
        assert(expected.SameNeurons(bot->GetGenome()));
        roll();
        assert(!history.CanRedo(0, 1, 3) && history.CanRedo(0, 1, 0));
        BrainSnapshot branched(bot->GetGenome());
        select(0);
        redo();
        branched.active[1][0] = a3;
        assert(branched.SameNeurons(bot->GetGenome()));

        // Clear and repeated no-op clear affect only A's timeline.
        const auto beforeClear = history.Size(0, 1, 0);
        ClickBrainEdit(app, surface, false);
        const auto afterClear = history.Size(0, 1, 0);
        BrainSnapshot cleared(bot->GetGenome());
        ClickBrainEdit(app, surface, false);
        assert(history.Size(0, 1, 0) == afterClear);
        if (afterClear > beforeClear)
        {
            undo();
            assert(branched.SameNeurons(bot->GetGenome()));
            redo();
            assert(cleared.SameNeurons(bot->GetGenome()));
        }

        // The same neuron in the initial brain has a separate timeline.
        const float switchY = window->Pos.y + window->TitleBarHeight() + window->WindowPadding.y + 14;
        Click(app, surface, x + 146, switchY);
        assert(!app.nn_renderer.selectedNeuron);
        // Disabled controls cannot apply the previous version's selection.
        undo();
        assert(cleared.SameNeurons(bot->GetGenome()));
        select(0);
        assert(!history.CanUndo(1, 1, 0));
        roll();
        BrainSnapshot initialEdited(bot->GetGenome());
        undo();
        assert(app.brainToShow == 1 && cleared.SameNeurons(bot->GetGenome()));
        redo();
        assert(initialEdited.SameNeurons(bot->GetGenome()));
        Click(app, surface, x + 46, switchY);
        select(0);
        assert(history.Size(0, 1, 0) == afterClear);
        assert(history.Size(0, 1, 3) == 2 && history.Size(1, 1, 0) == 1);

#ifdef TEST_CB3
        // Mutation records each changed neuron, without erasing older histories.
        BrainSnapshot beforeMutation(bot->GetGenome());
        for (int attempt = 0; attempt < 20 && beforeMutation.SameNeurons(bot->GetGenome()); ++attempt)
            ClickBrainEdit(app, surface, false, true);
        BrainSnapshot mutated(bot->GetGenome());
        int changed = 0;
        for (int layer = 0; layer < (int)NumNeuronLayers; ++layer)
            for (int index = 0; index < (int)neuronsInLayer[layer]; ++index)
            {
                BrainSnapshot expectedUndo(mutated);
                expectedUndo.active[layer][index] = beforeMutation.active[layer][index];
                if (expectedUndo.SameNeurons(mutated)) continue;
                assert(history.CanUndo(0, layer, index));
                auto brainView = bot->GetActiveBrain();
                history.Undo(0, layer, index, brainView.allNeurons[layer][index]);
                assert(expectedUndo.SameNeurons(bot->GetGenome()));
                history.Redo(0, layer, index, brainView.allNeurons[layer][index]);
                assert(mutated.SameNeurons(bot->GetGenome()));
                ++changed;
            }
        assert(changed > 0);
        assert(history.Size(0, 1, 0) >= afterClear && history.Size(1, 1, 0) == 1);
#endif

        // Owner changes, deselection, and closing release all per-neuron histories.
        history.SetOwner(&expected);
        assert(history.Empty());
        Frame(app, surface);
        roll();
        app.Deselect();
        assert(history.Empty());
        app.selectedObject = bot;
        app.field->TrackObject(bot);
        app.showBrain = true;
        app.brainToShow = 0;
        Frame(app, surface);
        select(0);
        roll();
        assert(!history.Empty());
    }

    static ImGuiWindow* BrainPopup()
    {
        const auto& popups = ImGui::GetCurrentContext()->OpenPopupStack;
        assert(!popups.empty() && popups.back().Window && popups.back().Window->Active);
        return popups.back().Window;
    }

    static void ClickBrainMenu(Main& app, SDL_Surface* surface, int row, int separators = 0)
    {
        const auto popup = BrainPopup();
        const float line = ImGui::GetTextLineHeight(), spacing = ImGui::GetStyle().ItemSpacing.y;
        const float y = popup->Pos.y + popup->WindowPadding.y + line + 2*spacing + row*(line+spacing) + separators*spacing + line*.5f;
        Click(app, surface, popup->Pos.x + popup->Size.x*.5f, y);
        Frame(app, surface);
    }

    static void BrainEscape(Main& app, SDL_Surface* surface)
    {
        io->AddKeyEvent(ImGuiKey_Escape, true);
        Frame(app, surface);
        io->AddKeyEvent(ImGuiKey_Escape, false);
        Frame(app, surface);
    }

    static void ClickWeightFooter(Main& app, SDL_Surface* surface, bool apply)
    {
        Frame(app, surface);
        const auto popup = BrainPopup();
        Click(app, surface, popup->WorkRect.Min.x + 60 + (apply ? 0 : 120+ImGui::GetStyle().ItemSpacing.x),
            popup->DC.CursorMaxPos.y-14);
        Frame(app, surface);
    }

    static void CheckBrainGraphEditing(Main& app, SDL_Surface* surface)
    {
        auto bot = (Bot*)app.selectedObject;
        auto current = bot->GetActiveBrain();
        for (int layer = 0; layer < (int)NumNeuronLayers; ++layer)
#ifdef TEST_CB3
            for (int index = 0; index < (int)neuronsInLayer[layer]; ++index)
#else
            for (int index = 0; index < NeuronsInLayer; ++index)
#endif
                current.allNeurons[layer][index].ClearConnections();
        current.allNeurons[1][0].type = basic;
        bot->RecheckBrain();
        BrainSnapshot original(bot->GetGenome());
        const auto relative = bot->GetGenomeRef();
        auto& r = app.nn_renderer;
        r.history.Clear();
        r.history.SetOwner(bot);
        Frame(app, surface); // A shared genome must be copied before any editor operation.
        auto nodeClick = [&](int layer, int index, int button = 0) {
            const auto p = r.view.NeuronPosition(layer, index);
            Click(app, surface, p.x, p.y, button);
            Frame(app, surface);
        };
        auto start = [&] {
            nodeClick(1, 0, 1);
            assert(r.view.selectedLayer == 1 && r.view.selectedIndex == 0);
            ClickBrainMenu(app, surface, 0);
            assert(r.view.IsConnecting());
        };
        auto lineMenu = [&] {
            Frame(app, surface);
            const auto point = vlsui::NeuralGraphView::CurvePoint(r.view.NeuronPosition(1, 0), r.view.NeuronPosition(3, 1), .42f);
            Click(app, surface, point.x, point.y, 1);
            Frame(app, surface);
            assert(r.editor.sourceLayer == 1 && r.editor.sourceIndex == 0 && r.editor.targetLayer == 3 && r.editor.targetIndex == 1);
        };

        nodeClick(1, 0, 1);
        assert(IMG_SavePNG(surface, "brain-neuron-menu.png") == 0);
        ClickBrainMenu(app, surface, 0);
        assert(r.view.IsConnecting() && r.view.CanLinkTo(3, 1) && !r.view.CanLinkTo(1, 0) && !r.view.CanLinkTo(0, 0));
        nodeClick(0, 0); // Invalid destinations never change selection or the genome.
        assert(r.view.IsConnecting() && r.view.selectedLayer == 1 && original.SameNeurons(bot->GetGenome()));
        BrainEscape(app, surface);
        assert(!r.view.IsConnecting() && r.history.Empty());
        start();
        nodeClick(2, 0, 1); // Right-click cancels without opening another menu.
        assert(!r.view.IsConnecting() && r.history.Empty());

        r.view.zoomPercent = 125;
        r.view.pan = ImVec2(5, -3);
        Frame(app, surface);
        start();
        const auto target = r.view.NeuronPosition(3, 1);
        Frame(app, surface, target.x, target.y);
        assert(IMG_SavePNG(surface, "brain-add-connection.png") == 0);
        nodeClick(3, 1);
        assert(r.editor.weightOpen && !r.view.IsConnecting() && original.SameNeurons(bot->GetGenome()));
        const auto popupId = BrainPopup()->ID;
        ImGui::SetWindowSize(vlsui::BrainWindowTitle, ImVec2(650, 540));
        Frame(app, surface);
        Frame(app, surface);
        assert(r.editor.weightOpen && BrainPopup()->ID == popupId);
        assert(IMG_SavePNG(surface, "compact-brain-connection-weight.png") == 0);
        ImGui::SetWindowSize(vlsui::BrainWindowTitle, ImVec2(800, 540));
        Frame(app, surface);
        ClickWeightFooter(app, surface, false);
        assert(r.history.Empty() && original.SameNeurons(bot->GetGenome()));

        start();
        nodeClick(3, 1);
        assert(IMG_SavePNG(surface, "brain-connection-weight.png") == 0);
        const auto popup = BrainPopup();
        // Click the actual -1 preset, then explicitly commit the new edge.
        const float presetY = popup->DC.CursorMaxPos.y - 28 - 2*ImGui::GetStyle().ItemSpacing.y - ImGui::GetTextLineHeight() - 13;
        Click(app, surface, popup->WorkRect.Min.x+64+ImGui::GetStyle().ItemSpacing.x+32, presetY);
        assert(r.editor.draftWeight == -1);
        ClickWeightFooter(app, surface, true);
        const auto& source = bot->GetActiveBrain().allNeurons[1][0];
        assert(source.numConnections == 1 && source.allConnections[0].dest_layer == 3 && source.allConnections[0].dest_neuron == 1);
#ifdef TEST_CB3
        constexpr float weightScale = WeightMultiplier;
#else
        constexpr float weightScale = 1;
#endif
        assert(std::abs(source.allConnections[0].weight*weightScale + 1) < .001f);
        assert(r.history.Size(0, 1, 0) == 1);
        assert(original.SameNeurons(*relative));

        lineMenu();
        assert(IMG_SavePNG(surface, "brain-connection-menu.png") == 0);
        ClickBrainMenu(app, surface, 1); // Invert sign.
        assert(std::abs(source.allConnections[0].weight*weightScale - 1) < .001f);
        lineMenu();
        ClickBrainMenu(app, surface, 3, 1); // Undo only the source neuron.
        assert(std::abs(source.allConnections[0].weight*weightScale + 1) < .001f);
        lineMenu();
        ClickBrainMenu(app, surface, 4, 1);
        assert(std::abs(source.allConnections[0].weight*weightScale - 1) < .001f);
        lineMenu();
        ClickBrainMenu(app, surface, 0);
        assert(r.editor.weightOpen);
        r.editor.draftWeight = .73f; // Verify CB3's native weight quantization on commit.
        ClickWeightFooter(app, surface, true);
#ifdef TEST_CB3
        assert(source.allConnections[0].weight == 37);
#else
        assert(std::abs(source.allConnections[0].weight - .73f) < .001f);
#endif
        start();
        assert(!r.view.CanLinkTo(3, 1));
        nodeClick(3, 1); // Duplicate edge is not a selectable target.
        assert(r.view.IsConnecting() && source.numConnections == 1);
        BrainEscape(app, surface);
        lineMenu();
        ClickBrainMenu(app, surface, 2);
        assert(source.numConnections == 0);
        nodeClick(1, 0, 1);
        ClickBrainMenu(app, surface, 4, 2); // Node menu undo restores the exact edge.
        assert(source.numConnections == 1 && source.allConnections[0].dest_layer == 3);

        // Capacity and output-neuron restrictions are enforced in the real menu.
        r.view.Fit();
        Frame(app, surface);
        current = bot->GetActiveBrain();
        current.allNeurons[1][0].ClearConnections();
        for (int index = 0; index < (int)MaxConnectionsPerNeuronType[basic]; ++index)
            current.allNeurons[1][0].AddConnection(NumNeuronLayers-1, index, 1);
        nodeClick(1, 0, 1);
        ClickBrainMenu(app, surface, 0);
        assert(!r.view.IsConnecting());
        BrainEscape(app, surface);
        nodeClick(NumNeuronLayers-1, 0, 1);
        ClickBrainMenu(app, surface, 0);
        assert(!r.view.IsConnecting());
        BrainEscape(app, surface);
        current.allNeurons[1][0].ClearConnections();

        // Input neurons can create outgoing connections too.
        nodeClick(0, 0, 1);
        ClickBrainMenu(app, surface, 0);
        assert(r.view.IsConnecting() && r.view.linkSourceLayer == 0);
        nodeClick(2, 1);
        ClickWeightFooter(app, surface, true);
        assert(BrainSnapshot(bot->GetGenome()).active[0][0].numConnections == 1);
        assert(r.history.Size(0, 0, 0) == 1);

        // A brain switch or closing the window must cancel an unfinished operation.
        start();
        const auto window = ImGui::FindWindowByName(vlsui::BrainWindowTitle);
        const float toolbarX = window->Pos.x+window->WindowPadding.x;
        const float toolbarY = window->Pos.y+window->TitleBarHeight()+window->WindowPadding.y+14;
        Click(app, surface, toolbarX+146, toolbarY);
        assert(app.brainToShow == 1 && !r.view.IsConnecting());
        auto initial = bot->GetInitialBrain();
        initial.allNeurons[1][0].type = basic;
        initial.allNeurons[1][0].ClearConnections();
        BrainSnapshot beforeInitialEdit(bot->GetGenome());
        Frame(app, surface);
        start();
        nodeClick(3, 1);
        ClickWeightFooter(app, surface, true);
        assert(r.history.Size(1, 1, 0) == 1);
        assert(BrainSnapshot(bot->GetGenome()).initial[1][0].numConnections == 1 && source.numConnections == 0);
        nodeClick(1, 0, 1);
        ClickBrainMenu(app, surface, 4, 2);
        assert(beforeInitialEdit.SameNeurons(bot->GetGenome()));
        Click(app, surface, toolbarX+46, toolbarY);
        start();
        nodeClick(3, 1);
        assert(r.editor.weightOpen);
        app.showBrain = false;
        Frame(app, surface);
        assert(!r.editor.weightOpen && !r.view.IsConnecting());
        assert(ImGui::GetCurrentContext()->OpenPopupStack.empty());
        app.showBrain = true;
        Frame(app, surface);
        assert(ImGui::GetCurrentContext()->OpenPopupStack.empty());
        nodeClick(1, 0);
        r.view.Fit();
        Frame(app, surface);
        assert(original.SameNeurons(*relative));
    }

    static void CheckBrainWindow(Main& app, SDL_Surface* surface)
    {
        app.showBrain = true;
        Frame(app, surface);
        Frame(app, surface);
        auto brainWindow = ImGui::FindWindowByName(vlsui::BrainWindowTitle);
        assert(brainWindow && brainWindow->Active);
        assert(!brainWindow->ScrollbarY);
        assert(!(brainWindow->Flags & (ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar)));
        assert(!ImGui::FindWindowByName("Сводка бота"));
        const auto bot = (Bot*)app.selectedObject;
        assert(app.nn_renderer.selectedBrain == bot->GetActiveBrain().allNeurons);
        auto point = app.nn_renderer.view.NeuronPosition(1, 0);
        Click(app, surface, point.x, point.y);
        assert(app.nn_renderer.selectedNeuron == &bot->GetActiveBrain().allNeurons[1][0]);
        const auto botsBeforeCanvasClick = CountBots(app);
        app.mouseFunc = mouse_remove;
        mouseState.mouseX = (int)point.x;
        mouseState.mouseY = (int)point.y;
        assert(io->WantCaptureMouse);
        app.MouseClick();
        assert(CountBots(app) == botsBeforeCanvasClick);
        app.mouseFunc = mouse_select;

        CheckBrainEdits(app, surface);
        CheckBrainGraphEditing(app, surface);

        // The small version switch lives in this window and clears stale selection.
        const float switchX = brainWindow->Pos.x + brainWindow->WindowPadding.x + 146.0f;
        const float switchY = brainWindow->Pos.y + brainWindow->TitleBarHeight() + brainWindow->WindowPadding.y + 14.0f;
        Click(app, surface, switchX, switchY);
        assert(app.brainToShow == 1);
        assert(app.nn_renderer.selectedBrain == bot->GetInitialBrain().allNeurons);
        assert(!app.nn_renderer.selectedNeuron);
        point = app.nn_renderer.view.NeuronPosition(1, 1);
        Click(app, surface, point.x, point.y);
        assert(app.nn_renderer.selectedNeuron == &bot->GetInitialBrain().allNeurons[1][1]);

        // Inject input into ImGui only: no operating-system mouse events.
        const ImVec2 previous = brainWindow->Pos;
        const ImVec2 nodeBeforeMove = app.nn_renderer.view.NeuronPosition(1, 1);
        const float titleX = previous.x + 220.0f, titleY = previous.y + 10.0f;
        Frame(app, surface, titleX, titleY);
        Frame(app, surface, titleX, titleY, true);
        Frame(app, surface, titleX + 24.0f, titleY + 18.0f, true);
        Frame(app, surface, titleX + 24.0f, titleY + 18.0f, false);
        assert(brainWindow->Pos.x != previous.x || brainWindow->Pos.y != previous.y);
        const ImVec2 nodeAfterMove = app.nn_renderer.view.NeuronPosition(1, 1);
        assert(std::abs((nodeAfterMove.x - nodeBeforeMove.x) - (brainWindow->Pos.x - previous.x)) < 1.0f);
        assert(std::abs((nodeAfterMove.y - nodeBeforeMove.y) - (brainWindow->Pos.y - previous.y)) < 1.0f);
        assert(IMG_SavePNG(surface, "brain-window.png") == 0);

        const float closeX = brainWindow->Pos.x + brainWindow->Size.x - ImGui::GetStyle().FramePadding.x - ImGui::GetFontSize() * .5f;
        const float closeY = brainWindow->Pos.y + brainWindow->TitleBarHeight() * .5f;
        Click(app, surface, closeX, closeY);
        assert(!app.showBrain);
        Frame(app, surface);
        assert(!brainWindow->Active);
        assert(app.nn_renderer.history.Empty());
#ifdef TEST_CB3
        assert(bot->GetGenome().EditableStorageBytes() == 0);
#endif
        app.showBrain = true;
        Frame(app, surface);
        assert(app.nn_renderer.history.Empty());
        app.showBrain = false;
        Frame(app, surface);
        app.brainToShow = 0;
    }

    static void CheckSelection(Main& app, SDL_Surface* surface)
    {
        for (int x = 0; x < 100; ++x)
            for (int y = 0; y < 80; ++y)
                if (auto obj = app.field->GetObjectLocalCoords(x, y))
                {
#ifdef TEST_CB3
                    if (obj->type() != bot) continue;
#else
                    if (obj->type != bot) continue;
#endif
                    const double scale = Field::GetViewScale();
                    mouseState.mouseX = FieldX + (int)std::ceil(x * FieldCellSize * scale + 1e-6) - Field::viewX;
                    mouseState.mouseY = FieldY + (int)std::ceil(y * FieldCellSize * scale + 1e-6) - Field::viewY;
                    const Point cell = app.field->ScreenCoordsToLocal(mouseState.mouseX, mouseState.mouseY);
                    assert(cell.x == x && cell.y == y);
                    app.mouseFunc = mouse_select;
                    Frame(app, surface, (float)mouseState.mouseX, (float)mouseState.mouseY);
                    assert(!io->WantCaptureMouse);
                    app.MouseClick();
                    assert(app.selectedObject == obj);
                    assert(app.revealSelection);
                    return;
                }
        assert(false && "No bot found in the visible test area");
    }

    static void CheckSavedBotPlacement(Main& app, SDL_Surface* surface)
    {
        const auto botA = std::filesystem::path(DirectoryName) / L"UI-Хищник-А.bot";
        const auto botB = std::filesystem::path(DirectoryName) / L"UI-Бот-Б.bot";
        assert(app.selectedObject);
        const BrainSnapshot original(((Bot*)app.selectedObject)->GetGenome());
        // The folder is normally created by the file list; a fresh artifact directory may not have it yet.
        std::filesystem::create_directories(DirectoryName);
        assert(app.saver.SaveObject(app.selectedObject, botA));
        Bot other(0, 0, 300);
        assert(app.saver.SaveObject(&other, botB));
        app.QuickSaveWorld();
        app.SelectFile(-1);
        app.savedBotPicker.ClearSource();
        app.mouseFunc = mouse_place_rock;
        auto popup = [] { return ImGui::FindWindowByName("Выберите бота##SavedBotPicker"); };
        auto footer = [&](bool accept) {
            auto* w = popup();
            assert(w && w->Active);
            // The last row has fixed-size Place and Cancel buttons.
            Click(app, surface, w->Pos.x + w->WindowPadding.x + (accept ? 75 : 213),
                w->DC.CursorPosPrevLine.y + 17);
        };
        auto chooseRow = [&](const std::filesystem::path& path) {
            auto* w = popup();
            auto* list = w->DC.ChildWindows[0];
            int row = 0;
            for (const auto& file : app.allFilenames)
            {
#ifdef TEST_CB3
                const auto mode = SimulationMode::CyberBiology3;
#else
                const auto mode = SimulationMode::Classic;
#endif
                if (file.fileType != "бот" || file.mode != mode) continue;
                if (file.pathFull == path)
                {
                    Click(app, surface, list->Pos.x + 80,
                        list->Pos.y + list->WindowPadding.y + row * ImGui::GetTextLineHeightWithSpacing() + 8);
                    assert(app.savedBotPicker.candidatePath == path);
                    return;
                }
                ++row;
            }
            assert(false && "Fixture missing from picker");
        };
        const auto layout = vlsui::CalculateLayout(windowWidth, windowHeight);
        Click(app, surface, (float)layout.tools.x + 55, (float)layout.tools.y + 140);
        assert(popup() && popup()->Active);
        assert(app.mouseFunc == mouse_place_rock); // Unconfirmed selection preserves the tool.
        Frame(app, surface);
        assert(IMG_SavePNG(surface, "saved-bot-picker.png") == 0);
        footer(false);
        assert(app.mouseFunc == mouse_place_rock && app.savedBotPicker.sourcePath.empty());

        Click(app, surface, (float)layout.tools.x + 55, (float)layout.tools.y + 140);
        chooseRow(botA);
        footer(true);
        assert(app.mouseFunc == mouse_from_file && app.savedBotPicker.sourcePath == botA);
        Frame(app, surface);
        assert(IMG_SavePNG(surface, "saved-bot-tool.png") == 0);
        app.SelectFileByPath(botB);
        app.LoadFilenames();
        assert(app.selectedFile && app.selectedFile->pathFull == botB);
        assert(app.savedBotPicker.sourcePath == botA);
        app.mouseFunc = mouse_select;
        Frame(app, surface);
        Click(app, surface, (float)layout.tools.x + 55, (float)layout.tools.y + 140);
        assert(app.mouseFunc == mouse_from_file && !popup()->Active);

        // Change and cancel preserves the previously chosen source.
        app.savedBotPicker.Open();
        Frame(app, surface); Frame(app, surface);
        chooseRow(botB);
        const auto heldBot = botB.parent_path() / "UI-held-bot.tmp";
        std::filesystem::rename(botB, heldBot);
        footer(true); // The selected file disappeared before confirmation.
        assert(popup()->Active && !app.savedBotPicker.error.empty());
        assert(app.savedBotPicker.sourcePath == botA);
        std::filesystem::rename(heldBot, botB);
        footer(false);
        assert(app.savedBotPicker.sourcePath == botA);

        // Real field click uses A even while B is selected in the save library.
        bool placed = false;
        for (int x = 1; x < 90 && !placed; ++x)
            for (int y = 1; y < 60 && !placed; ++y)
            {
                if (app.field->GetObjectLocalCoords(x, y)) continue;
                const double scale = Field::GetViewScale();
                mouseState.mouseX = FieldX + (int)std::ceil(x * FieldCellSize * scale + 1e-6) - Field::viewX;
                mouseState.mouseY = FieldY + (int)std::ceil(y * FieldCellSize * scale + 1e-6) - Field::viewY;
                Frame(app, surface, (float)mouseState.mouseX, (float)mouseState.mouseY);
                if (io->WantCaptureMouse) continue;
                const auto count = CountBots(app);
                app.MouseClick();
                assert(CountBots(app) == count + 1);
                auto* added = (Bot*)app.field->GetObjectLocalCoords(x, y);
                assert(added && original.SameNeurons(added->GetGenome()));
                app.MouseClick(); // Occupied cells stay unchanged.
                assert(CountBots(app) == count + 1);
                placed = true;
            }
        assert(placed);
        app.mouseFunc = mouse_select;

        // Library switches filter actual rendered rows and clear hidden selection.
        app.showSaveLoad = true;
        app.SelectFileByPath(botB);
        Frame(app, surface); Frame(app, surface);
        auto* library = ImGui::FindWindowByName("Сохранения и загрузка");
#ifdef TEST_CB3
        const char* tableId = "##SaveFilesCB3";
#else
        const char* tableId = "##SaveFiles";
#endif
        auto table = [&] { return ImGui::TableFindByID(library->GetID(tableId)); };
        assert(app.showBotSaves && table()->ColumnsCount == 4);
        int bots = 0, worlds = 0;
        for (const auto& file : app.allFilenames)
        {
            bots += file.fileType == "бот";
            worlds += file.isWorld;
        }
        assert(table()->CurrentRow == bots); // Header is row zero.
        const float switchY = table()->OuterRect.Min.y - ImGui::GetFrameHeight() - ImGui::GetStyle().ItemSpacing.y * 2 - 15;
        Click(app, surface, library->Pos.x + library->WindowPadding.x + 55, switchY);
        assert(!app.showBotSaves && !app.selectedFile);
        assert(table()->CurrentRow == worlds);
        assert(app.savedBotPicker.sourcePath == botA);
        Frame(app, surface);
        assert(IMG_SavePNG(surface, "saved-worlds-library.png") == 0);
        Click(app, surface, library->Pos.x + library->WindowPadding.x + 175, switchY);
        assert(app.showBotSaves && table()->CurrentRow == bots);
        for (const auto& file : app.allFilenames) assert(!file.isSelected);
        Frame(app, surface);
        assert(IMG_SavePNG(surface, "saved-bots-library.png") == 0);
        app.showSaveLoad = false;

        // An empty picker has no confirmation target and cancel changes nothing.
        app.SelectFile(-1);
        app.allFilenames.clear();
        app.savedBotPicker.Open();
        Frame(app, surface); Frame(app, surface);
        assert(IMG_SavePNG(surface, "saved-bot-picker-empty.png") == 0);
        footer(true);
        assert(popup()->Active && app.mouseFunc == mouse_select);
        footer(false);
        app.LoadFilenames();

        // Renaming the source follows the file; deleting it invalidates the source.
        app.SelectFileByPath(botA);
        strcpy_s(app.renameFileName, "UI-renamed-source.bot");
        app.RenameSelectedFile();
        const auto renamed = botA.parent_path() / "UI-renamed-source.bot";
        assert(app.savedBotPicker.sourcePath == renamed);
        assert(app.savedBotPicker.sourceName == "UI-renamed-source.bot");
        std::filesystem::remove(renamed);
        std::filesystem::remove(botB);
        app.LoadFilenames();
        assert(app.savedBotPicker.sourcePath.empty());
        app.SelectFile(-1);
    }

    static void CheckFrameBackground(Main& app, SDL_Surface* surface)
    {
        const auto layout = vlsui::CalculateLayout(surface->w, surface->h);
        const int gapX = layout.world.x + layout.world.w + 5;
        const int gapY = surface->h / 2;
        const auto black = SDL_MapRGBA(surface->format, 0, 0, 0, 255);
        const auto pixel = [&](int x, int y) {
            Uint32 value;
            std::memcpy(&value, (Uint8*)surface->pixels + y * surface->pitch + x * 4, sizeof(value));
            return value;
        };

        // Dirty the actual render target; Frame must use production clearing.
        SDL_SetRenderDrawColor(renderer, 220, 220, 220, 255);
        SDL_RenderClear(renderer);
        Frame(app, surface);
        assert(pixel(5, 5) == black);
        assert(pixel(gapX, gapY) == black);
        assert(pixel(layout.world.x + 20, layout.world.y + layout.world.h + 5) == black);

        app.showSaveLoad = true;
        Frame(app, surface); Frame(app, surface);
        assert(pixel(gapX, gapY) != black); // The real window crosses this gap.
        app.showSaveLoad = false;
        Frame(app, surface);
        assert(pixel(gapX, gapY) == black);
        assert(IMG_SavePNG(surface, "closed-window-background.png") == 0);

        const auto previousRenderType = app.renderType;
        const bool previousHint = app.showFirstPopulationHint;
        app.renderType = noRender;
        app.showFirstPopulationHint = false;
        SDL_SetRenderDrawColor(renderer, 220, 220, 220, 255);
        SDL_RenderClear(renderer);
        Frame(app, surface);
        assert(pixel(layout.world.x + 20, layout.world.y + 20) == black);
        assert(pixel(gapX, gapY) == black);
        app.renderType = previousRenderType;
        app.showFirstPopulationHint = previousHint;
        Frame(app, surface);
    }

    static void CheckRetroEffects(Main& app, SDL_Surface* surface)
    {
        vlsui::BrainActivity clock;
        clock.Observe(10, true, true, 0);
        assert(!clock.observedStep && !clock.lampOn);
        clock.Observe(11, true, true, .1);
        assert(clock.observedStep && clock.packetStep == 1);
        clock.Observe(12, true, true, .2);
        assert(clock.packetStep == 2);
        const auto stopped = clock.packetStep;
        clock.Observe(12, false, true, .3);
        clock.Observe(12, false, true, 3);
        assert(clock.packetStep == stopped && !clock.lampOn);
        clock.Observe(13, false, true, 3.1);
        assert(clock.packetStep == (stopped + 1) % 12 && !clock.lampOn);
        clock.Observe(13, true, true, 4);
        assert(clock.packetStep == (stopped + 1) % 12 && !clock.lampOn); // no ticks, no activity
        clock.Observe(1, true, true, 5);
        assert(!clock.observedStep && clock.packetStep == 0); // reset/load
        clock.Observe(2, true, false, 5.1);
        assert(!clock.initialized && !clock.lampOn); // inherited brain is static
        // The UI clock must not consume the simulation random stream.
        srand(712); const auto expected = rand(); srand(712);
        for (unsigned i = 0; i < 1000; ++i) clock.Observe(i, true, true, i * .016);
        assert(rand() == expected);

        const auto original = vlsui::GetTheme();
        vlsui::ApplyTheme(vlsui::MakeRetroTheme());
        vlsui::NeuralGraphView view;
        view.selectedLayer = view.selectedIndex = 0;
        const std::vector<vlsui::GraphNeuron> nodes{{0, 0, 1, "", "", 1}, {1, 0, 0, "", "", .5f}, {1, 1, 2, "", "", 1}};
        const std::vector<vlsui::GraphConnection> edges{{0, 0, 1, 0, 1}, {0, 0, 1, 1, -1}};
        const std::vector<int> counts{1, 2};
        ImVec2 scopeCenter;
        auto render = [&](unsigned tick, bool running, bool live, ImVec2 mouse = ImVec2(-100, -100), bool right = false) {
            SDLBeginScene();
            io->DisplaySize = ImVec2((float)surface->w, (float)surface->h);
            io->DeltaTime = .1f;
            io->MousePos = mouse;
            io->MouseDown[1] = right;
            ImGui_ImplSDLRenderer_NewFrame();
            ImGui::NewFrame();
            ImGui::SetNextWindowPos(ImVec2(20, 20));
            ImGui::SetNextWindowSize(ImVec2((float)surface->w - 40, (float)surface->h - 40));
            ImGui::Begin("Ретрофутуризм — эффекты", nullptr, ImGuiWindowFlags_NoSavedSettings);
            if (vlsui::GetTheme().style.spectr)
            {
                view.scope.Draw(50);
                scopeCenter = ImGui::GetItemRectMin();
                scopeCenter.x += 50;
                scopeCenter.y += 25;
            }
            view.SetSimulationState(tick, running, live);
            view.Draw(nodes, edges, counts, ImGui::GetContentRegionAvail());
            ImGui::End();
            ImGui::Render();
            ImGui_ImplSDLRenderer_RenderDrawData(ImGui::GetDrawData());
            SDL_RenderPresent(renderer);
        };
        bool sawOn = false, sawOff = false;
        for (int i = 0; i < 8; ++i)
        {
            render(100 + i, true, true);
            sawOn |= view.activity.lampOn; sawOff |= !view.activity.lampOn;
            char path[64]; snprintf(path, sizeof(path), "retro-effects-%d.png", i);
            assert(IMG_SavePNG(surface, path) == 0);
        }
        assert(sawOn && sawOff && view.activity.packetStep > 0);
        const auto phase = view.activity.packetStep;
        for (int i = 0; i < 8; ++i) render(107, false, true);
        assert(view.activity.packetStep == phase && !view.activity.lampOn);
        render(108, false, true);
        assert(view.activity.packetStep == (phase + 1) % 12);
        view.effectsEnabled = false;
        render(109, true, true);
        assert(!view.activity.initialized);
        view.effectsEnabled = true;
        render(110, true, false);
        assert(!view.activity.initialized);
        vlsui::ApplyTheme(vlsui::MakeDefaultTheme());
        render(111, true, true);
        assert(!view.activity.initialized);
        vlsui::ApplyTheme(vlsui::MakeTerminalTheme());
        render(112, true, true);
        const auto start = view.NeuronPosition(0, 0), end = view.NeuronPosition(1, 1);
        const auto trace = view.Trace(start, end);
        assert(trace.count == 4 && trace.points[1].y == start.y && trace.points[2].y == end.y);
        assert(trace.At(.5f).x == trace.points[1].x);
        render(113, true, true, trace.points[2]);
        render(114, true, true, trace.points[2], true);
        assert(view.contextRequested && view.contextLayer == 0 && view.contextIndex == 0);
        assert(view.contextTargetLayer == 1 && view.contextTargetIndex == 1);
        render(115, true, true);
        vlsui::ApplyTheme(vlsui::MakeFlightTheme());
        render(116, true, true);
        const auto angled = view.Trace(view.NeuronPosition(0,0), view.NeuronPosition(1,1));
        assert(angled.count == 6 && angled.points[1].y < angled.points[2].y);
        assert(angled.points[1].x < angled.points[2].x);
        const ImVec2 bevel((angled.points[1].x + angled.points[2].x)*.5f,
            (angled.points[1].y + angled.points[2].y)*.5f);
        render(117, true, true, bevel);
        render(118, true, true, bevel, true);
        assert(view.contextRequested && view.contextLayer == 0 && view.contextTargetIndex == 1);
        assert(view.scope.count == 3 && view.scope.samples[2] == nodes[0].value);
        render(118, false, true);
        assert(view.scope.count == 3);
        render(119, false, false);
        assert(view.scope.count == 0);
        vlsui::ApplyTheme(vlsui::MakeGenesisTheme());
        render(120, true, true);
        const auto direct = view.Trace(view.NeuronPosition(0,0), view.NeuronPosition(1,1));
        assert(direct.count == 2);
        render(121, true, true, direct.At(.5f));
        render(122, true, true, direct.At(.5f), true);
        assert(view.contextRequested && view.contextLayer == 0 && view.contextTargetIndex == 1);
        vlsui::ApplyTheme(vlsui::MakeSpectrTheme());
        for (int i = 0; i < 40; ++i) view.scope.Observe(0, 0, 123+i, (i-20)*.05f);
        render(162, false, true);
        assert(view.scope.histogram);
        for (bool expectedMode : {false, true})
        {
            io->MouseDown[0] = true;
            render(162, false, true, scopeCenter);
            io->MouseDown[0] = false;
            render(162, false, true, scopeCenter);
            assert(view.scope.histogram == expectedMode && view.scope.count == 40);
        }
        vlsui::SignalScope scope;
        for (int i = 0; i <= 40; ++i) scope.Observe(0, 0, i, (float)i);
        assert(scope.count == 40 && scope.samples.front() == 1 && scope.samples.back() == 40);
        scope.Observe(1, 0, 40, -.5f);
        assert(scope.count == 1 && scope.samples.front() == -.5f);
        scope.Observe(1, 0, 0, .5f);
        assert(scope.count == 1 && scope.samples.front() == .5f);
        vlsui::ApplyTheme(original);
        Frame(app, surface);
    }

    static void SelectInspectorTab(Main& app, SDL_Surface* surface, const char* name)
    {
        Frame(app, surface); Frame(app, surface);
        const auto inspector = ImGui::FindWindowByName("##WorkspaceInspector");
        const auto bar = ImGui::GetCurrentContext()->TabBars.GetByKey(inspector->GetID("##InspectorTabs"));
        assert(bar);
        for (const auto& tab : bar->Tabs)
            if (!strcmp(bar->GetTabName(&tab), name))
            {
                Click(app, surface, bar->BarRect.Min.x + tab.Offset - bar->ScrollingAnim + tab.Width * .5f,
                    bar->BarRect.GetCenter().y);
                Frame(app, surface);
                return;
            }
        assert(false && "Inspector tab not found");
    }

    static void CheckLanguages(Main& app, SDL_Surface* surface)
    {
        const auto directory = std::filesystem::absolute("../languages");
        const auto preference = std::filesystem::absolute("language.ini");
        std::ofstream(preference) << "unknown\n";
        vlsui::InitializeLanguages(directory, preference);
        auto& state = vlsui::Languages();
        assert(state.current == 0);
        size_t english = 0;
        for (size_t i = 0; i < state.choices.size(); ++i)
            if (state.choices[i].code == "en") english = i;
        assert(english && state.choices[english].messages.size() > 600);
        assert(!vlsui::detail::CompatibleTranslation("Шаг %u", "Step %s"));
        assert(!vlsui::detail::CompatibleTranslation("Шаг", "Step %n"));
        const auto field = app.field;
        const auto tick = app.ticknum;
        Frame(app, surface);
        const auto header = ImGui::FindWindowByName("##WorkspaceHeader");
        Click(app, surface, header->WorkRect.Max.x - 18, header->WorkRect.GetCenter().y);
        Frame(app, surface);
        auto choose = [&](size_t row) {
            auto& stack = ImGui::GetCurrentContext()->OpenPopupStack;
            assert(!stack.empty());
            const auto popup = stack.back().Window;
            assert(popup && popup->Active);
            Click(app, surface, popup->WorkRect.GetCenter().x,
                popup->WorkRect.Min.y + row * ImGui::GetTextLineHeightWithSpacing() + ImGui::GetTextLineHeight() * .5f);
            Frame(app, surface);
        };
        choose(english);
        assert(state.current == english && !state.saveFailed);
        vlsui::InitializeLanguages(directory, preference);
        assert(!strcmp(vlsui::Tr("Сохранения"), "Saves"));
        assert(!strcmp(vlsui::Tr("Нет перевода"), "Нет перевода"));
        SelectInspectorTab(app, surface, "More");
        assert(IMG_SavePNG(surface, "english.png") == 0);
        ImGuiWindow* content = nullptr;
        for (auto* window : ImGui::GetCurrentContext()->Windows)
            if (window->Active && strstr(window->Name, "WindowsInspectorContent")) content = window;
        assert(content);
        ImGui::ActivateItem(content->GetID("##Language"));
        Frame(app, surface); Frame(app, surface);
        choose(0);
        assert(state.current == 0 && !state.saveFailed);
        assert(app.field == field && app.ticknum == tick);
    }

    static void ChooseTheme(Main& app, SDL_Surface* surface, vlsui::ThemeId id)
    {
        SelectInspectorTab(app, surface, "Ещё");
        ImGuiWindow* content = nullptr;
        for (auto* window : ImGui::GetCurrentContext()->Windows)
            if (window->Active && strstr(window->Name, "WindowsInspectorContent")) content = window;
        assert(content);
        // Keyboard activation opens the real dropdown; choose its real row by mouse.
        ImGui::ActivateItem(content->GetID("##Theme"));
        Frame(app, surface); Frame(app, surface);
        const auto popup = ImGui::FindWindowByName("##Combo_00");
        assert(popup && popup->Active);
        const auto& themes = vlsui::BuiltinThemes;
        const auto row = std::find(std::begin(themes), std::end(themes), id) - std::begin(themes);
        assert(row < std::size(themes));
        Click(app, surface, popup->WorkRect.GetCenter().x,
            popup->WorkRect.Min.y + row * ImGui::GetTextLineHeightWithSpacing() + ImGui::GetTextLineHeight() * .5f);
        Frame(app, surface);
        assert(vlsui::GetTheme().id == id);
    }

    static void CheckBuiltinThemes(Main& app, SDL_Surface* surface, const char* prefix)
    {
        app.feedback.ClearNotices();
        const auto tick = app.ticknum;
        const auto count = CountBots(app);
        const auto selected = app.selectedObject;
        const auto field = app.field;
        const auto padding = ImGui::GetStyle().FramePadding;
        ChooseTheme(app, surface, vlsui::ThemeId::Light);
        const auto& style = ImGui::GetStyle();
        assert(style.Colors[ImGuiCol_WindowBg].x > .9f && style.Colors[ImGuiCol_Text].x < .2f);
        assert(style.FramePadding.x == padding.x && style.FramePadding.y == padding.y);
        assert(app.field == field && app.selectedObject == selected && app.ticknum == tick && CountBots(app) == count);
        char path[128];
        snprintf(path, sizeof(path), "%s-light-menu.png", prefix);
        assert(IMG_SavePNG(surface, path) == 0);
        // Both the chart and neural canvas must use the light presentation colors.
        if (selected)
        {
            app.showBrain = app.showChart = true;
            Frame(app, surface); Frame(app, surface);
            snprintf(path, sizeof(path), "%s-light-brain-chart.png", prefix);
            assert(IMG_SavePNG(surface, path) == 0);
            app.showBrain = app.showChart = false;
            Frame(app, surface);
        }
        const auto interfaceFont = io->FontDefault;
        ChooseTheme(app, surface, vlsui::ThemeId::Retro);
        assert(ImGui::GetStyle().WindowRounding == 0 && ImGui::GetStyle().FrameBorderSize == 1);
        assert(vlsui::GetTheme().style.squareNeurons && vlsui::GetTheme().style.straightConnections);
        if (io->Fonts->Fonts.Size > 2) assert(io->FontDefault && io->FontDefault != interfaceFont);
        const auto midpoint = vlsui::NeuralGraphView::CurvePoint(ImVec2(0, 0), ImVec2(100, 100), .25f);
        assert(midpoint.x == 25 && midpoint.y == 25); // hit testing follows the straight line
        snprintf(path, sizeof(path), "%s-retro-menu.png", prefix);
        assert(IMG_SavePNG(surface, path) == 0);
        if (selected)
        {
            app.showBrain = true;
            Frame(app, surface); Frame(app, surface);
            const auto node = app.nn_renderer.view.NeuronPosition(1, 0);
            Click(app, surface, node.x, node.y);
            assert(app.nn_renderer.view.selectedLayer == 1 && app.nn_renderer.view.selectedIndex == 0);
            Click(app, surface, node.x, node.y, 1);
            assert(BrainPopup());
            BrainEscape(app, surface);
            snprintf(path, sizeof(path), "%s-retro-brain.png", prefix);
            assert(IMG_SavePNG(surface, path) == 0);
            app.showBrain = false;
            Frame(app, surface);
        }
        for (auto theme : {vlsui::ThemeId::Terminal, vlsui::ThemeId::Flight, vlsui::ThemeId::Genesis, vlsui::ThemeId::Spectr})
        {
            const bool flight = theme == vlsui::ThemeId::Flight;
            const bool lab = theme == vlsui::ThemeId::Genesis;
            const bool spectr = theme == vlsui::ThemeId::Spectr;
            const char* name = spectr ? "spectr89" : lab ? "genesis88" : flight ? "bort86" : "terminal";
            ChooseTheme(app, surface, theme);
            assert(vlsui::GetTheme().style.flightConsole == flight);
            assert(vlsui::GetTheme().style.geneticsLab == lab);
            assert(vlsui::GetTheme().style.spectr == spectr);
            assert(vlsui::GetTheme().style.circuitGraph && vlsui::GetTheme().style.terminalPanels);
            assert(style.WindowRounding == 0 && style.TabRounding == 0 && style.FrameRounding == 0);
            assert(io->FontDefault && io->FontDefault->FindGlyphNoFallback(L'Я'));
            assert(io->FontDefault->FindGlyphNoFallback(L'Я')->AdvanceX == 7);
            assert(ImPlot::GetStyle().Colors[ImPlotCol_PlotBg].x == vlsui::Panel().x);
            assert(app.field == field && app.selectedObject == selected && app.ticknum == tick && CountBots(app) == count);
            snprintf(path, sizeof(path), "%s-%s-menu.png", prefix, name);
            assert(IMG_SavePNG(surface, path) == 0);
            if (selected)
            {
                SelectInspectorTab(app, surface, "Организм");
                app.showBrain = true;
                Frame(app, surface); Frame(app, surface);
                const auto node = app.nn_renderer.view.NeuronPosition(0, 0);
                Click(app, surface, node.x, node.y);
                assert(app.nn_renderer.view.selectedLayer == 0 && app.nn_renderer.view.selectedIndex == 0);
                Frame(app, surface);
                snprintf(path, sizeof(path), "%s-%s-brain.png", prefix, name);
                assert(IMG_SavePNG(surface, path) == 0);
                if (flight || lab || spectr)
                {
                    assert(app.nn_renderer.view.scope.count == 1);
                    const auto window = ImGui::FindWindowByName("###BotBrainWindow");
                    assert(window && window->Active);
                    auto key = [&](int index) {
                        Click(app, surface, window->WorkRect.Min.x + (index + .5f) * window->WorkRect.GetWidth() / 5,
                            window->WorkRect.Max.y - 20);
                        Frame(app, surface);
                    };
                    const bool filter = app.nn_renderer.view.selectedConnectionsOnly;
                    key(2);
                    assert(app.nn_renderer.view.selectedConnectionsOnly != filter);
                    key(2);
                    key(1);
                    assert(app.brainToShow == 1 && !app.nn_renderer.view.scope.count);
                    key(0);
                    assert(app.brainToShow == 0);
                    const bool running = app.simulate;
                    key(4);
                    assert(app.simulate != running);
                    key(4);
                    assert(app.simulate == running);
                }
                app.showBrain = false;
                app.showChart = true;
                Frame(app, surface); Frame(app, surface);
                snprintf(path, sizeof(path), "%s-%s-chart.png", prefix, name);
                assert(IMG_SavePNG(surface, path) == 0);
                app.showChart = false;
                Frame(app, surface);
            }
        }
        ChooseTheme(app, surface, vlsui::ThemeId::Dark);
        assert(ImGui::GetStyle().Colors[ImGuiCol_WindowBg].x == vlsui::MakeDefaultTheme().imguiColors[ImGuiCol_WindowBg].x);
        assert(ImGui::GetStyle().WindowRounding == 10 && ImGui::GetStyle().FrameBorderSize == 0);
        assert(io->FontDefault == interfaceFont);
        assert(app.field == field && app.selectedObject == selected && app.ticknum == tick && CountBots(app) == count);
        SelectInspectorTab(app, surface, "Организм");
    }

    static void CheckThemes(Main& app, SDL_Surface* surface)
    {
        const auto original = vlsui::GetTheme();
        const auto padding = ImGui::GetStyle().WindowPadding;
        const auto tick = app.ticknum;
        {
            auto custom = vlsui::MakeDefaultTheme();
            custom.imguiColors[ImGuiCol_WindowBg] = ImVec4(.18f, .12f, .25f, 1);
            custom.implotColors[ImPlotCol_PlotBg] = ImVec4(.20f, .15f, .30f, 1);
            custom.palette.desktop = ImVec4(.2f, .3f, .4f, 1);
            custom.palette.accent = ImVec4(.5f, .3f, .7f, 1);
            custom.palette.brainCanvas = ImVec4(.1f, .05f, .15f, 1);
            vlsui::ApplyTheme(custom);
            custom.palette.accent = ImVec4(0, 0, 0, 1); // application owns its copy
        }
        assert(vlsui::Accent().x == .5f);
        assert(ImGui::GetStyle().WindowPadding.x == padding.x);
        assert(ImGui::GetStyle().WindowPadding.y == padding.y);
        assert(ImPlot::GetStyle().Colors[ImPlotCol_PlotBg].z == .30f);
        Frame(app, surface); Frame(app, surface);
        assert(app.ticknum == tick && !app.simulate);
        Uint8 r, g, b, alpha;
        SDL_GetRGBA(*(Uint32*)surface->pixels, surface->format, &r, &g, &b, &alpha);
        assert(r == 51 && g == 76 && b == 102 && alpha == 255);
        const auto header = ImGui::FindWindowByName("##WorkspaceHeader");
        assert(header && header->Pos.x == vlsui::CalculateLayout(surface->w, surface->h).header.x);
        assert(IMG_SavePNG(surface, "theme-probe.png") == 0);

        // A newly created UI context must retain the application selection.
        auto* gui = ImGui::GetCurrentContext();
        auto* plot = ImPlot::GetCurrentContext();
        ImGui::SetCurrentContext(ImGui::CreateContext());
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().LogFilename = nullptr;
        ImPlot::SetCurrentContext(ImPlot::CreateContext());
        vlsui::InitializeTheme();
        assert(ImGui::GetStyle().Colors[ImGuiCol_WindowBg].z == .25f);
        assert(ImPlot::GetStyle().Colors[ImPlotCol_PlotBg].z == .30f);
        assert(vlsui::Palette().brainCanvas.z == .15f);
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
        ImGui::SetCurrentContext(gui);
        ImPlot::SetCurrentContext(plot);
        vlsui::ApplyTheme(original);
        Frame(app, surface);
    }

    static void Run(Main& app, SDL_Surface* surface)
    {
        CheckHistory();
        CheckLanguages(app, surface);
        CheckThemes(app, surface);
        CheckRetroEffects(app, surface);
        CheckBuiltinThemes(app, surface, "wide");
        srand(12345);
        assert(!app.simulate);
        Frame(app, surface);
        Frame(app, surface);
        assert(ImGui::FindWindowByName("##FirstPopulation")->Active);
        assert(IMG_SavePNG(surface, "empty-world.png") == 0);
        CheckFrameBackground(app, surface);

        // Exercise the actual header button, rather than calling the seed handler.
        Click(app, surface, 95, 42);
        assert(CountBots(app) > 0);
        assert(app.chart.history.samples.back().value[vlsui::Bots] == CountBots(app));
        assert(app.field->GetTelemetryTotals().births == 0);
        assert(!app.showFirstPopulationHint);
        assert(!app.simulate);
        assert(!ImGui::FindWindowByName("##FirstPopulation")->Active);

        Click(app, surface, 240, 42);
        assert(app.simulate);
        Click(app, surface, 240, 42);
        assert(!app.simulate);
        SDL_Delay(30);
        const auto previousTick = app.ticknum;
        Click(app, surface, 340, 42);
        assert(app.ticknum == previousTick + 1);
        CheckDisplayModes(app, surface);

        // Test SDL hit testing at the new origin, also after zooming and resizing.
        CheckSelection(app, surface);
        Field::zoom = 2.0;
        app.field->ClampViewOffset();
        CheckSelection(app, surface);
        Field::zoom = 1.0;
        Frame(app, surface);
        assert(IMG_SavePNG(surface, "selected-organism.png") == 0);
        CheckFeeding(app, surface);
        CheckBrainWindow(app, surface);

        // Brush tools remain reachable independently of the inspector tab.
        const auto layout = vlsui::CalculateLayout(windowWidth, windowHeight);
        Click(app, surface, (float)layout.tools.x + 55, (float)layout.tools.y + 82);
        assert(app.mouseFunc == mouse_place_rock);
        app.mouseFunc = mouse_select;

        CheckSavedBotPlacement(app, surface);

        CheckActionFeedback(app, surface);

        // Round-trip a real world through the existing, mode-specific save slot.
        const auto originalCount = CountBots(app);
        app.QuickSaveWorld();
        assert(std::filesystem::exists(QuicksaveFilename));
        app.ClearWorld();
        assert(CountBots(app) == 0);
        app.QuickLoadWorld();
        ConfirmAction(app, surface, true);
        assert(CountBots(app) == originalCount);
        assert(!app.showFirstPopulationHint);
#ifdef TEST_CB3
        for (int x = 0; x < FieldCellsWidth; ++x)
            for (int y = 0; y < FieldCellsHeight; ++y)
                if (auto* object = app.field->GetObjectLocalCoords(x, y); object && object->type() == bot)
                    assert(((Bot*)object)->GetGenome().EditableStorageBytes() == 0);
        CheckCb3Brain(app);
        CheckCb3MutationSharing(app);
#endif
        CheckGenomeSharing(app);
        CheckTelemetry(app, surface);
        CheckCharts(app, surface, "wide");
        CheckSelection(app, surface);
        CheckBuiltinThemes(app, surface, "populated");

        app.showSaveLoad = true;
        app.showAdaptation = true;
        app.showChart = true;
#ifdef TEST_CB3
        app.showAutomaticAdaptation = true;
#else
        app.showInfo = true;
#endif
        Frame(app, surface);
        app.showSaveLoad = app.showAdaptation = app.showChart = false;
#ifdef TEST_CB3
        app.showAutomaticAdaptation = false;
#else
        app.showInfo = false;
#endif
        SDL_Surface* previousSurface = nullptr;
        for (auto size : {ImVec2(640, 480), ImVec2(1024, 768), ImVec2(1920, 1080)})
        {
            SDL_Surface* resized = SDL_CreateRGBSurfaceWithFormat(0, (int)size.x, (int)size.y, 32, SDL_PIXELFORMAT_RGBA32);
            assert(resized);
            ImGui_ImplSDLRenderer_Shutdown();
            SDL_DestroyRenderer(renderer);
            if (previousSurface) SDL_FreeSurface(previousSurface);
            renderer = SDL_CreateSoftwareRenderer(resized);
            assert(renderer);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            CreateTextures();
            ImGui_ImplSDLRenderer_Init(renderer);
            Frame(app, resized);
            Frame(app, resized);
            CheckDisplayModes(app, resized);
            CheckSelection(app, resized);
            if (size.x == 1920)
            {
                Frame(app, resized);
                assert(IMG_SavePNG(resized, "wide-workspace.png") == 0);
            }
            if (size.x == 640)
            {
                CheckBuiltinThemes(app, resized, "compact");
                app.savedBotPicker.Open();
                Frame(app, resized); Frame(app, resized);
                const auto picker = ImGui::FindWindowByName("Выберите бота##SavedBotPicker");
                assert(picker && picker->Active && !picker->ScrollbarX && !picker->ScrollbarY);
                assert(picker->Pos.x >= 0 && picker->Pos.y >= 0);
                assert(picker->Pos.x + picker->Size.x <= size.x);
                assert(picker->Pos.y + picker->Size.y <= size.y);
                assert(IMG_SavePNG(resized, "compact-saved-bot-picker.png") == 0);
                BrainEscape(app, resized);
                CheckCharts(app, resized, "compact");
                Frame(app, resized);
                assert(IMG_SavePNG(resized, "compact-workspace.png") == 0);
                app.showBrain = true;
                Frame(app, resized);
                Frame(app, resized);
                const auto brainWindow = ImGui::FindWindowByName(vlsui::BrainWindowTitle);
                assert(brainWindow->Pos.x >= 0 && brainWindow->Pos.y >= 0);
                assert(brainWindow->Pos.x + brainWindow->Size.x <= size.x);
                assert(brainWindow->Pos.y + brainWindow->Size.y <= size.y);
                assert(IMG_SavePNG(resized, "compact-brain-window.png") == 0);
                app.showBrain = false;
                Frame(app, resized);
            }
            if (size.x == 1920)
            {
                // Exercise the console's step key after all fixed-tick comparisons.
                vlsui::ApplyTheme(vlsui::MakeFlightTheme());
                app.showBrain = true;
                app.brainToShow = 0;
                Frame(app, resized); Frame(app, resized);
                const auto window = ImGui::FindWindowByName(vlsui::BrainWindowTitle);
                assert(window && window->Active && !app.simulate);
                const auto node = app.nn_renderer.view.NeuronPosition(0, 0);
                Click(app, resized, node.x, node.y);
                const auto before = app.ticknum;
                const int limit = app.limit_ticks_per_second;
                app.limit_ticks_per_second = 0;
                Click(app, resized, window->WorkRect.Min.x + .7f * window->WorkRect.GetWidth(), window->WorkRect.Max.y - 20);
                Frame(app, resized);
                assert(app.ticknum == before + 1 && !app.simulate);
                if (app.showBrain && app.selectedObject)
                    assert(app.nn_renderer.view.scope.count == 2);
                app.limit_ticks_per_second = limit;
                app.showBrain = false;
                vlsui::ApplyTheme(vlsui::MakeDefaultTheme());
            }
            previousSurface = resized;
        }
        ImGui_ImplSDLRenderer_Shutdown();
        SDL_DestroyRenderer(renderer);
        SDL_FreeSurface(previousSurface);
        renderer = SDL_CreateSoftwareRenderer(surface);
        assert(renderer);
        ImGui_ImplSDLRenderer_Init(renderer);
        std::puts("PASS: workspace, saved-bot picker/placement and separate world/bot libraries, brain viewer, all four chart modes/periods/tooltips, chart selectors, age panel, exact telemetry, lifecycle/manual edits, bounded history with extrema");
    }
};

#ifdef TEST_CB3
}
#endif

static void CheckThemePreferenceStorage(const std::filesystem::path& path)
{
    std::filesystem::create_directories(path.parent_path());
    std::filesystem::remove(path); // isolated test-owned file only
    assert(vlsui::ReadThemePreference(path) == vlsui::ThemeId::Dark);
    for (auto id : vlsui::BuiltinThemes)
    {
        assert(vlsui::WriteThemePreference(path, id));
        vlsui::ApplyTheme(vlsui::MakeDefaultTheme());
        vlsui::InitializeThemePreferences(path);
        assert(vlsui::GetTheme().id == id);
    }
    for (const char* invalid : {"", "theme=unknown\n", "theme=999\n", "theme=retro-with-invalid-trailing-data-and-a-very-long-line\n"})
    {
        { std::ofstream output(path); output << invalid; }
        vlsui::InitializeThemePreferences(path);
        assert(vlsui::GetTheme().id == vlsui::ThemeId::Dark);
    }
    // A directory in place of the file reliably simulates a write failure.
    const auto blocked = path.parent_path() / "blocked.ini";
    std::filesystem::create_directories(blocked);
    vlsui::InitializeThemePreferences(blocked);
    vlsui::RequestTheme(vlsui::ThemeId::Light);
    SDLBeginScene();
    assert(vlsui::GetTheme().id == vlsui::ThemeId::Light);
    assert(vlsui::ThemePreferenceSaveFailed());
    vlsui::InitializeThemePreferences(path);
    vlsui::RequestTheme(vlsui::ThemeId::Dark);
    SDLBeginScene();
    assert(vlsui::ReadThemePreference(path) == vlsui::ThemeId::Dark);
    assert(!vlsui::ThemePreferenceSaveFailed());

    // The absolute preference path is independent of the launch/working folder.
    const auto previousDirectory = std::filesystem::current_path();
    std::filesystem::current_path(path.parent_path());
    assert(vlsui::WriteThemePreference(path, vlsui::ThemeId::Retro));
    vlsui::InitializeThemePreferences(path);
    assert(vlsui::GetTheme().id == vlsui::ThemeId::Retro);
    std::filesystem::current_path(previousDirectory);
    assert(vlsui::WriteThemePreference(path, vlsui::ThemeId::Dark));
    vlsui::InitializeThemePreferences(path);
}

int main(int argc, char** argv)
{
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    assert(argc == 2 || (argc == 3 && !strcmp(argv[2], "--theme-restart")));
    const bool themeRestart = argc == 3;
    std::filesystem::create_directories(argv[1]);
    std::filesystem::current_path(argv[1]);
    SDL_Init(SDL_INIT_TIMER);
    auto surface = SDL_CreateRGBSurfaceWithFormat(0, 1280, 800, 32, SDL_PIXELFORMAT_RGBA32);
    assert(surface);
    renderer = SDL_CreateSoftwareRenderer(surface);
    assert(renderer);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    ImGui::CreateContext();
    io = &ImGui::GetIO();
    io->IniFilename = nullptr;
    io->LogFilename = nullptr;
    vlsui::AddInterfaceFont(*io);
    assert(io->Fonts->Fonts.Size > 0);
    ImPlot::CreateContext();
    const auto themePreferencePath = std::filesystem::absolute(L"theme-preferences/Настройки/ui.ini");
    if (!themeRestart) CheckThemePreferenceStorage(themePreferencePath);
    vlsui::InitializeThemePreferences(themePreferencePath);
    vlsui::InitializeTheme();
    if (themeRestart)
    {
        assert(vlsui::GetTheme().id == vlsui::ThemeId::Retro);
        assert(ImGui::GetStyle().WindowRounding == 0);
        assert(vlsui::GetTheme().style.font == vlsui::ThemeFont::Technical);
        if (io->Fonts->Fonts.Size > 2)
            assert(io->FontDefault == io->Fonts->Fonts[1]);
        std::puts("PASS: selected theme restored in a fresh process");
    }
    ImGui_ImplSDLRenderer_Init(renderer);
#ifdef TEST_CB3
    cb3::ImageFactory::CreateImages();
    {
        cb3::Main app;
        if (!themeRestart) cb3::InterfaceSmokeTest::Run(app, surface);
    }
#else
    Apple::CreateImage();
    Bot::CreateImage();
    Organics::CreateImage();
    if (!themeRestart) InterfaceSmokeTest::Run(simulation, surface);
    simulation.Shutdown();
#endif
    if (!themeRestart)
    {
        // Exercise the same queued UI save, then verify it in the runner's next process.
        vlsui::RequestTheme(vlsui::ThemeId::Retro);
        SDLBeginScene();
        assert(!vlsui::ThemePreferenceSaveFailed());
    }
    ImGui_ImplSDLRenderer_Shutdown();
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(surface);
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    return 0;
}
