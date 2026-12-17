#pragma once
#include "Language.h"

#include "UITheme.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include <utility>

namespace vlsui
{
struct GraphNeuron
{
	int layer, index, type;
	const char* caption;
	const char* typeName;
	float value;
};

struct GraphConnection
{
	int layer, index, destinationLayer, destinationIndex;
	float weight;
};

// Route long connections in the gap between rows so they bypass intervening
// neurons. Picking, dashes and moving packets use these same line segments.
struct CircuitTrace
{
    ImVec2 points[10]; // two endpoints and up to four bevelled corners
    int count = 0;

    CircuitTrace(ImVec2 a, ImVec2 b) : points{a, b}, count(2) {}

    CircuitTrace(ImVec2 a, ImVec2 b, float columnStep, float rowStep, bool bevel = false)
    {
        points[count++] = a;
        const float dx = b.x - a.x;
        const float lane = std::clamp((b.y - a.y) * .10f, -columnStep * .18f, columnStep * .18f);
        if (dx > 1.5f * columnStep)
        {
            const float entry = a.x + columnStep * .5f + lane;
            const float exit = b.x - columnStep * .5f + lane;
            const float row = a.y + (b.y < a.y ? -.5f : .5f) * rowStep;
            points[count++] = ImVec2(entry, a.y);
            points[count++] = ImVec2(entry, row);
            points[count++] = ImVec2(exit, row);
            points[count++] = ImVec2(exit, b.y);
        }
        else if (a.y != b.y)
        {
            const float turn = a.x + dx * .5f + lane;
            points[count++] = ImVec2(turn, a.y);
            points[count++] = ImVec2(turn, b.y);
        }
        points[count++] = b;
        if (bevel && count > 2)
        {
            // Expand backwards, preserving the original endpoints for each turn.
            points[2*count-3] = b;
            for (int i = count-2; i > 0; --i)
            {
                const auto corner = points[i];
                const float before = Length(i), after = Length(i+1);
                const float cut = (std::min)({12.f, before*.4f, after*.4f});
                auto toward = [&](ImVec2 p, float distance) {
                    const float t = distance > 0 ? cut / distance : 0;
                    return ImVec2(std::lerp(corner.x,p.x,t),std::lerp(corner.y,p.y,t));
                };
                points[2*i] = toward(points[i+1], after);
                points[2*i-1] = toward(points[i-1], before);
            }
            count = 2*count-2;
        }
    }

    float Length(int i) const
    {
        const float dx = std::abs(points[i].x - points[i-1].x), dy = std::abs(points[i].y - points[i-1].y);
        return dx && dy ? std::hypot(dx, dy) : dx + dy;
    }

    ImVec2 At(float progress) const
    {
        float distance = 0;
        for (int i = 1; i < count; ++i) distance += Length(i);
        distance *= progress;
        for (int i = 1; i < count; ++i)
        {
            const float length = Length(i);
            if (length > 0 && distance <= length)
                return ImVec2(std::lerp(points[i-1].x, points[i].x, distance / length),
                              std::lerp(points[i-1].y, points[i].y, distance / length));
            distance -= length;
        }
        return points[count-1];
    }

    void Draw(ImDrawList* draw, ImU32 color, float thickness, bool dashed) const
    {
        for (int i = 1; i < count; ++i)
        {
            const auto a = points[i-1], b = points[i];
            const float length = Length(i);
            if (!dashed || length < 7)
            {
                draw->AddLine(a, b, color, thickness);
                continue;
            }
            const float dx = (b.x-a.x)/length, dy = (b.y-a.y)/length;
            for (float start = 0; start < length; start += 9)
            {
                const float end = (std::min)(start + 5, length);
                draw->AddLine(ImVec2(a.x+dx*start, a.y+dy*start), ImVec2(a.x+dx*end, a.y+dy*end), color, thickness);
            }
        }
    }
};

// UI-only activity clock. Never reads or advances the simulation RNG.
// Motion is quantized to 10 positions/second, independent of simulation TPS.
struct BrainActivity
{
    bool initialized = false, observedStep = false, lampOn = false;
    unsigned lastTick = 0;
    double lastFrame = 0, lastStep = 0, motionTime = 0;
    int packetStep = 0;

    void Observe(unsigned tick, bool running, bool liveBrain, double now)
    {
        if (!liveBrain) { *this = {}; return; }
        if (!initialized || tick < lastTick)
        {
            *this = {};
            initialized = true;
            lastTick = tick;
            lastFrame = now;
            return;
        }
        const double elapsed = std::clamp(now - lastFrame, 0.0, .1);
        lastFrame = now;
        if (tick != lastTick)
        {
            observedStep = true;
            lastStep = now;
            if (!running) motionTime += .1; // one visible position per paused step
        }
        lastTick = tick;
        const bool active = running && observedStep && now - lastStep < .20;
        if (active) motionTime += elapsed;
        packetStep = (int)std::floor(motionTime * 10 + .00001) % 12;
        // A repeating uneven access-light pattern; only the small lamp flickers.
        lampOn = active && ((0xD4u >> ((unsigned)(now * 16) % 8)) & 1u);
    }
};

// One sample per observed tick. Never interpolate skipped simulation steps.
struct SignalScope
{
    std::array<float, 40> samples{};
    int layer = -1, index = -1, count = 0;
    unsigned tick = 0;

    void Observe(int l, int n, unsigned now, float value)
    {
        if (l != layer || n != index || now < tick) count = 0;
        if (count && now == tick) return;
        layer = l; index = n; tick = now;
        if (count == (int)samples.size())
            std::move(samples.begin()+1, samples.end(), samples.begin());
        else ++count;
        samples[count-1] = value;
    }

    bool histogram = true;

    void Draw(float h)
    {
        const auto start = ImGui::GetCursorScreenPos();
        const float w = (std::max)(8.f, ImGui::GetContentRegionAvail().x);
        auto* draw = ImGui::GetWindowDrawList();
        if (GetTheme().style.phosphor)
        {
            // One raster column per observation, right aligned like the terminal readout.
            const float dx = w / samples.size(), dy = h / 8;
            for (int i = 0; i < count; ++i)
            {
                const float x = start.x+w-(count-i)*dx;
                const int levels = int(std::round(8 * (std::min)(1.f,std::abs(samples[i]))));
                const float bottom = start.y+h;
                draw->AddRectFilled(ImVec2(x,bottom-(std::max)(1.f,levels*dy)),
                    ImVec2(x+(std::max)(1.f,dx-1),bottom),ImGui::GetColorU32(Accent()));
            }
            ImGui::Dummy(ImVec2(w,h));
            ItemTooltip(Tr("Модуль сигнала за 40 наблюдений. Полная высота соответствует единице."));
            return;
        }
        const auto grid = ImGui::GetColorU32(ImGuiCol_TableBorderLight);
        for (int i = 1; i < 8; ++i)
            draw->AddLine(ImVec2(start.x+w*i/8,start.y),ImVec2(start.x+w*i/8,start.y+h),grid);
        for (int i = 1; i < 4; ++i)
            draw->AddLine(ImVec2(start.x,start.y+h*i/4),ImVec2(start.x+w,start.y+h*i/4),grid);
        draw->AddRect(start,ImVec2(start.x+w,start.y+h),ImGui::GetColorU32(ImGuiCol_Border));
        if (GetTheme().style.spectr)
        {
            if (ImGui::InvisibleButton("##SignalMode", ImVec2(w,h))) histogram = !histogram;
            ItemTooltip(histogram ? Tr("Модуль сигнала за 40 наблюдений. Щелчок — осциллограф.")
                : Tr("Сигнал со знаком. Ноль по центру. Щелчок — столбцы."));
            if (histogram)
            {
                const float dx = (w-4)/samples.size(), dy = (h-4)/10;
                for (int i = 0; i < count; ++i)
                {
                    const float x = start.x+w-2-(count-i)*dx;
                    const int levels = (int)std::round(10 * (std::min)(1.f,std::abs(samples[i])));
                    for (int j = 0; j < levels; ++j)
                    {
                        const float y = start.y+h-2-(j+1)*dy;
                        draw->AddRectFilled(ImVec2(x,y),ImVec2(x+(std::max)(1.f,dx-1),y+dy-1),
                            SpectrLevelColor(j*.1f));
                    }
                }
                return;
            }
        }
        float peak = 1;
        for (int i = 0; i < count; ++i) peak = (std::max)(peak,std::abs(samples[i]));
        ImVec2 previous;
        for (int i = 0; i < count; ++i)
        {
            const ImVec2 p(start.x+w-4-(count-i-1)*(w-8)/(samples.size()-1), start.y+h*.5f-(h*.5f-4)*samples[i]/peak);
            if (i)
            {
                const ImVec2 turn(p.x,previous.y);
                draw->AddLine(previous,turn,ImGui::GetColorU32(Accent()),1.5f);
                draw->AddLine(turn,p,ImGui::GetColorU32(Accent()),1.5f);
            }
            if (i == count-1)
                draw->AddRectFilled(ImVec2(p.x-2,p.y-2),ImVec2(p.x+3,p.y+3),ImGui::GetColorU32(Warning()));
            previous = p;
        }
        if (GetTheme().style.spectr) return;
        ImGui::Dummy(ImVec2(w,h));
        ItemTooltip(Tr("Последние 40 наблюдаемых значений. Ноль по центру. Масштаб подстраивается под амплитуду."));
    }
};

// Pure ImGui canvas: geometry, clipping and input follow the owning window.
// No SDL overlay and no fixed screen coordinates are used by the brain viewer.
struct NeuralGraphView
{
    BrainActivity activity;
    SignalScope scope;
    bool effectsEnabled = true, simulationRunning = false, liveBrain = true;
    bool fieldCursorVisible = true;
    char command[32]{};
    bool commandError = false;
    unsigned simulationTick = 0;
    void SetSimulationState(unsigned tick, bool running, bool current)
    {
        simulationTick = tick;
        simulationRunning = running;
        liveBrain = current;
    }
    bool HasRetroEffects() const { return GetTheme().style.retroBrainEffects && effectsEnabled; }

	int selectedLayer = -1, selectedIndex = -1;
	float zoomPercent = 100.0f;
	bool selectedConnectionsOnly = false;
	ImVec2 pan = ImVec2(0, 0);
	ImVec2 canvasMin, canvasMax;
	// Input events carry coordinates, never pointers into a bot's genome.
	bool contextRequested = false;
	int contextLayer = -1, contextIndex = -1, contextTargetLayer = -1, contextTargetIndex = -1;
	int linkSourceLayer = -1, linkSourceIndex = -1;
	int chosenTargetLayer = -1, chosenTargetIndex = -1;
	std::vector<std::pair<int, int>> linkTargets;

	bool IsConnecting() const { return linkSourceLayer >= 0; }
	bool CanLinkTo(int layer, int index) const
	{
		return std::find(linkTargets.begin(), linkTargets.end(), std::pair<int, int>(layer, index)) != linkTargets.end();
	}
	void CancelLink()
	{
		linkSourceLayer = linkSourceIndex = -1;
		linkTargets.clear();
	}

	void ClearSelection()
	{
        scope = {};
        command[0] = 0;
        commandError = false;
		selectedLayer = selectedIndex = -1;
		CancelLink();
		contextRequested = false;
		chosenTargetLayer = chosenTargetIndex = -1;
	}
	void Fit()
	{
		zoomPercent = 100.0f;
		pan = ImVec2(0, 0);
	}

	ImVec2 NeuronPosition(int layer, int index) const
	{
		return ImVec2(center.x + pan.x + (layer - (counts.size() - 1) * .5f) * columnStep,
					  center.y + pan.y + (index - (counts[layer] - 1) * 0.5f) * 44.0f * scale);
	}

	CircuitTrace Trace(ImVec2 a, ImVec2 b) const
	{
		if (GetTheme().style.straightConnections) return CircuitTrace(a, b);
		return CircuitTrace(a, b, columnStep, 44 * scale, GetTheme().style.flightConsole || GetTheme().style.spectr);
	}

	static ImVec2 CurvePoint(const ImVec2& a, const ImVec2& b, float t)
	{
		if (GetTheme().style.straightConnections)
			return ImVec2(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
		const float bend = (b.x - a.x) * .40f;
		const float u = 1 - t;
		return ImVec2(u*u*u*a.x + 3*u*u*t*(a.x+bend) + 3*u*t*t*(b.x-bend) + t*t*t*b.x,
			u*u*u*a.y + 3*u*u*t*a.y + 3*u*t*t*b.y + t*t*t*b.y);
	}
	void DrawConnection(ImDrawList* draw, const ImVec2& a, const ImVec2& b, ImU32 color, float thickness,
		bool arrow, bool negative = false) const
	{
		if (GetTheme().style.circuitGraph)
		{
			Trace(a, b).Draw(draw, color, thickness, negative);
			return;
		}
		const float bend = (b.x - a.x) * .40f;
		if (GetTheme().style.straightConnections)
			draw->AddLine(a, b, color, thickness);
		else
			draw->AddBezierCubic(a, ImVec2(a.x+bend, a.y), ImVec2(b.x-bend, b.y), b, color, thickness);
		if (arrow)
		{
			const ImVec2 tip = CurvePoint(a, b, .65f), tail = CurvePoint(a, b, .60f);
			const float length = (std::max)(.01f, std::hypot(tip.x-tail.x, tip.y-tail.y));
			const float dx = (tip.x-tail.x)/length, dy = (tip.y-tail.y)/length;
			draw->AddTriangleFilled(tip, ImVec2(tip.x-8*dx+3*dy, tip.y-8*dy-3*dx),
				ImVec2(tip.x-8*dx-3*dy, tip.y-8*dy+3*dx), color);
		}
	}

	static ImVec4 Positive()
	{
		return Palette().positiveConnection;
	}
	static ImVec4 Negative()
	{
		return Palette().negativeConnection;
	}

	void Draw(const std::vector<GraphNeuron>& neurons, const std::vector<GraphConnection>& connections,
			  const std::vector<int>& layerCounts, const ImVec2& size)
	{
        const double now = ImGui::GetTime();
        if (HasRetroEffects()) activity.Observe(simulationTick, simulationRunning, liveBrain, now);
        else activity = {};
		contextRequested = false;
		chosenTargetLayer = chosenTargetIndex = -1;
		counts = layerCounts;
		ImGui::PushStyleColor(ImGuiCol_ChildBg, Palette().brainCanvas);
		ImGui::BeginChild("##NeuralGraphCanvas", size, true,
						  ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
		canvasMin = ImGui::GetCursorScreenPos();
		ImVec2 available = ImGui::GetContentRegionAvail();
		available.x = (std::max)(1.0f, available.x);
		available.y = (std::max)(1.0f, available.y);
		canvasMax = ImVec2(canvasMin.x + available.x, canvasMin.y + available.y);
		// Reserve a small strip for the mouse hint above the network.
		center = ImVec2((canvasMin.x + canvasMax.x) * 0.5f, (canvasMin.y + canvasMax.y + 24.0f) * 0.5f + 8.0f);
		ImGui::InvisibleButton("##GraphInput", available,
							   ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
		const bool hovered = ImGui::IsItemHovered();
		const ImVec2 mouse = ImGui::GetIO().MousePos;
		if (hovered && ImGui::GetIO().MouseWheel != 0)
		{
			const float oldZoom = zoomPercent;
			zoomPercent = std::clamp(zoomPercent * std::pow(1.12f, ImGui::GetIO().MouseWheel), 50.0f, 250.0f);
			const float ratio = zoomPercent / oldZoom;
			pan = ImVec2(mouse.x - center.x - (mouse.x - center.x - pan.x) * ratio,
						 mouse.y - center.y - (mouse.y - center.y - pan.y) * ratio);
		}
		if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
		{
			pan.x += ImGui::GetIO().MouseDelta.x;
			pan.y += ImGui::GetIO().MouseDelta.y;
		}
		int maxRows = 1;
		for (int count : counts)
			maxRows = (std::max)(maxRows, count);
		const float fitX = (available.x - 24.0f) / ((counts.size() - 1) * 90.0f + 64.0f);
		const bool circuit = GetTheme().style.circuitGraph;
        const bool spectr = GetTheme().style.spectr;
        const bool phosphor = GetTheme().style.phosphor;
        const bool lab = GetTheme().style.geneticsLab;
        const bool console = GetTheme().style.HasSignalConsole();
        if (!console || !liveBrain) scope = {};
		const float fitY = (available.y - 48.0f) / ((maxRows - 1) * 44.0f + (circuit ? 40.0f : 80.0f));
		scale = (std::max)(0.10f, (std::min)(1.0f, (std::min)(fitX, fitY))) * zoomPercent / 100.0f;
		// In short windows keep the routing space between columns even when rows are tight.
		columnStep = 90 * (circuit ? std::clamp(fitX, .1f, 1.0f) * zoomPercent / 100 : scale);
		const float radius = GetTheme().style.neuronRadius * scale;
        // A text cell is wider than it is tall. Use the same bounds for picking and drawing.
        const bool showAddress = phosphor && columnStep >= 36 && 44*scale >= ImGui::GetFontSize()+1;
        const float cellX = showAddress ? ImGui::CalcTextSize("[A1]").x*.5f+2 : (std::min)(columnStep*.35f, radius*2);
        const float cellY = showAddress ? ImGui::GetFontSize()*.5f : radius;
		const GraphNeuron* hoveredNeuron = nullptr;
		float nearest = (std::max)(11.0f, radius + 4.0f);
		const bool overPlot = hovered && mouse.y >= canvasMin.y + 24.0f;
		if (overPlot)
		{
			for (const auto& node : neurons)
			{
				const ImVec2 p = NeuronPosition(node.layer, node.index);
                if (phosphor && std::abs(p.x-mouse.x) <= cellX && std::abs(p.y-mouse.y) <= cellY)
                {
                    hoveredNeuron = &node;
                    break;
                }
                if (showAddress) continue;
				const float distance = GetTheme().style.squareNeurons
                    ? (std::max)(std::abs(p.x - mouse.x), std::abs(p.y - mouse.y))
                    : std::hypot(p.x - mouse.x, p.y - mouse.y);
				if (distance < nearest)
				{
					nearest = distance;
					hoveredNeuron = &node;
				}
			}
		}
		const GraphConnection* hoveredConnection = nullptr;
		float nearestEdge = 6.0f;
		if (overPlot && !hoveredNeuron && !IsConnecting())
			for (const auto& edge : connections)
			{
				if (!Visible(edge)) continue;
				const ImVec2 a = NeuronPosition(edge.layer, edge.index), b = NeuronPosition(edge.destinationLayer, edge.destinationIndex);
				ImVec2 previous = a;
				const auto trace = Trace(a, b);
				const int segments = circuit ? trace.count - 1 : 32;
				for (int segment = 1; segment <= segments; ++segment)
				{
					const ImVec2 point = circuit ? trace.points[segment] : CurvePoint(a, b, segment / 32.0f);
					const float dx = point.x - previous.x, dy = point.y - previous.y;
					const float t = std::clamp(((mouse.x-previous.x)*dx + (mouse.y-previous.y)*dy) /
						(std::max)(.01f, dx*dx+dy*dy), 0.0f, 1.0f);
					const float distance = std::hypot(mouse.x-previous.x-t*dx, mouse.y-previous.y-t*dy);
					if (distance < nearestEdge) { nearestEdge = distance; hoveredConnection = &edge; }
					previous = point;
				}
			}
		if (IsConnecting() && ImGui::IsKeyPressed(ImGuiKey_Escape)) CancelLink();
		if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
		{
			if (IsConnecting()) CancelLink();
			else
			{
				contextRequested = true;
				contextLayer = contextIndex = contextTargetLayer = contextTargetIndex = -1;
				if (hoveredNeuron)
				{
					selectedLayer = contextLayer = hoveredNeuron->layer;
					selectedIndex = contextIndex = hoveredNeuron->index;
				}
				else if (hoveredConnection)
				{
					selectedLayer = contextLayer = hoveredConnection->layer;
					selectedIndex = contextIndex = hoveredConnection->index;
					contextTargetLayer = hoveredConnection->destinationLayer;
					contextTargetIndex = hoveredConnection->destinationIndex;
				}
			}
		}
		if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
		{
			if (IsConnecting())
			{
				if (hoveredNeuron && CanLinkTo(hoveredNeuron->layer, hoveredNeuron->index))
				{
					chosenTargetLayer = hoveredNeuron->layer;
					chosenTargetIndex = hoveredNeuron->index;
				}
			}
			else
			{
				ClearSelection();
				if (hoveredNeuron) { selectedLayer = hoveredNeuron->layer; selectedIndex = hoveredNeuron->index; }
			}
		}
		ImDrawList* draw = ImGui::GetWindowDrawList();
		draw->PushClipRect(ImVec2(canvasMin.x, canvasMin.y+24.0f), canvasMax, true);
		if (console && !phosphor)
		{
			const auto grid = ImGui::GetColorU32(Palette().brainGrid);
			for (float x = canvasMin.x + 4; x < canvasMax.x; x += 24)
				draw->AddLine(ImVec2(x,canvasMin.y+24), ImVec2(x,canvasMax.y), grid);
			for (float y = canvasMin.y + 28; y < canvasMax.y; y += 24)
				draw->AddLine(ImVec2(canvasMin.x,y), ImVec2(canvasMax.x,y), grid);
		}
		else if (circuit && !phosphor)
		{
			const auto grid = ImGui::GetColorU32(Palette().brainGrid);
			for (float x = canvasMin.x + 4; x < canvasMax.x; x += 16)
				for (float y = canvasMin.y + 28; y < canvasMax.y; y += 16)
					draw->AddRectFilled(ImVec2(x,y), ImVec2(x+2,y+2), grid);
		}
		for (const auto& edge : connections)
		{
			if (!Visible(edge)) continue;
			const bool attached = (edge.layer == selectedLayer && edge.index == selectedIndex) ||
				(edge.destinationLayer == selectedLayer && edge.destinationIndex == selectedIndex);
			ImVec4 color = edge.weight > 0 ? Positive() : edge.weight < 0 ? Negative() : Muted();
            if (console && (attached || &edge == hoveredConnection)) color = Warning();
			const float dimmed = circuit ? .36f : .14f;
			color.w = &edge == hoveredConnection ? 1.0f : selectedLayer >= 0 ? (attached ? .95f : dimmed) : GetTheme().style.connectionOpacity;
			DrawConnection(draw, NeuronPosition(edge.layer, edge.index), NeuronPosition(edge.destinationLayer, edge.destinationIndex),
				ImGui::ColorConvertFloat4ToU32(color), &edge == hoveredConnection ? 3.0f : attached ? 1.8f : 1.0f,
				attached || &edge == hoveredConnection, edge.weight < 0);
            if (HasRetroEffects() && activity.observedStep && liveBrain && attached && edge.weight != 0)
            {
                const ImVec2 a = NeuronPosition(edge.layer, edge.index), b = NeuronPosition(edge.destinationLayer, edge.destinationIndex);
                const float progress = (activity.packetStep + 1) / 14.0f;
                const auto pulse = ImGui::ColorConvertFloat4ToU32(edge.weight > 0 ? Palette().brainPulsePositive : Palette().brainPulseNegative);
                if (circuit)
                {
                    const auto point = Trace(a, b).At(progress);
                    draw->AddRectFilled(ImVec2(point.x-3,point.y-3), ImVec2(point.x+3,point.y+3), pulse);
                }
                else draw->AddLine(CurvePoint(a, b, progress), CurvePoint(a, b, progress + .065f), pulse, 3.0f);
            }
		}
		if (IsConnecting())
		{
			const ImVec2 target = hoveredNeuron ? NeuronPosition(hoveredNeuron->layer, hoveredNeuron->index) : mouse;
			const bool valid = hoveredNeuron && CanLinkTo(hoveredNeuron->layer, hoveredNeuron->index);
			DrawConnection(draw, NeuronPosition(linkSourceLayer, linkSourceIndex), target,
				ImGui::ColorConvertFloat4ToU32(valid ? Accent() : Muted()), 2.0f, true);
			if (hovered) ImGui::SetMouseCursor(valid ? ImGuiMouseCursor_Hand : ImGuiMouseCursor_NotAllowed);
		}
		for (int layer = 0; layer < (int)counts.size(); ++layer)
		{
			char label[32];
            if (phosphor)
            {
                if (columnStep < 10) continue;
                snprintf(label,sizeof(label),columnStep >= 48 ? Tr("СЛОЙ %c") : "%c",'A'+layer);
            }
            else if (console)
            {
                if (columnStep >= 48 && layer == 0) snprintf(label,sizeof(label),Tr("ВХОДЫ"));
                else if (columnStep >= 48 && layer == (int)counts.size()-1) snprintf(label,sizeof(label),Tr("ВЫХОДЫ"));
                else if (columnStep >= 19) snprintf(label,sizeof(label),"%02d",layer+1);
                else continue;
            }
			else if (layer == 0)
				snprintf(label, sizeof(label), Tr("Входы"));
			else if (layer == (int)counts.size() - 1)
				snprintf(label, sizeof(label), Tr("Действия"));
			else if (columnStep < 31.5f)
				continue;
			else if (columnStep < 58.5f)
				snprintf(label, sizeof(label), "%d", layer + 1);
			else
				snprintf(label, sizeof(label), Tr("Слой %d"), layer + 1);
			const ImVec2 position = NeuronPosition(layer, 0);
			const float top = center.y + pan.y - (maxRows - 1) * 22.0f * scale - (circuit ? radius + (console ? 22 : 19) : 30);
            ImVec4 text = Muted();
            if (spectr)
            {
                const float half = columnStep*.5f-1;
                const auto fill = layer == 0 ? Accent() : layer == (int)counts.size()-1 ? Negative() : Muted();
                draw->AddRectFilled(ImVec2(position.x-half,top-1),ImVec2(position.x+half,top+15),ImGui::GetColorU32(fill));
                text = Panel();
            }
            else if (console && !phosphor)
            {
                const bool port = layer == 0 || layer == (int)counts.size()-1;
                const float half = columnStep*.5f-1;
                draw->AddRectFilled(ImVec2(position.x-half,top-1),ImVec2(position.x+half,top+15),
                    port ? ImGui::GetColorU32(Accent()) : ImGui::GetColorU32(ImGuiCol_TableBorderLight));
                text = port ? Panel() : Accent();
            }
			draw->AddText(ImVec2(position.x - ImGui::CalcTextSize(label).x * 0.5f, top),
						  ImGui::ColorConvertFloat4ToU32(text), label);
		}
		for (const auto& node : neurons)
		{
			const auto& colors = Palette().neuronTypes;
			const ImVec2 p = NeuronPosition(node.layer, node.index);
            const auto color = ImGui::ColorConvertFloat4ToU32(spectr && node.layer == 0 ? Accent()
                : spectr && node.layer == (int)counts.size()-1 ? Negative() : colors[std::clamp(node.type, 0, 5)]);
            const bool selected = node.layer == selectedLayer && node.index == selectedIndex;
            const bool target = IsConnecting() && CanLinkTo(node.layer, node.index);
            if (phosphor)
            {
                // Hover must not mask the selected cell's reverse-video phase.
                const bool inverse = selected ? (!HasRetroEffects() || fieldCursorVisible) : hoveredNeuron == &node;
                const auto paper = ImGui::GetColorU32(Palette().brainCanvas);
                const auto ink = ImGui::GetColorU32(selected || target ? Warning() : Accent());
                const ImVec2 a(p.x-cellX,p.y-cellY), b(p.x+cellX,p.y+cellY);
                draw->AddRectFilled(a,b,inverse ? ink : paper);
                if (showAddress)
                {
                    char address[16];
                    snprintf(address,sizeof(address),target ? "<%c%d>" : "[%c%d]",'A'+node.layer,node.index+1);
                    draw->AddText(ImVec2(a.x+2,a.y),inverse ? paper : ink,address);
                }
                else if (!inverse)
                {
                    const float r = target ? .75f : .45f;
                    draw->AddRectFilled(ImVec2(p.x-r*cellX,p.y-r*cellY),ImVec2(p.x+r*cellX,p.y+r*cellY),ink);
                }
            }
            else if (circuit)
            {
                const ImVec2 start(p.x-radius, p.y-radius), end(p.x+radius, p.y+radius);
                const auto ink = ImGui::GetColorU32(console && selected ? Warning() : Palette().sectionTitle);
                const auto paper = ImGui::GetColorU32(Palette().brainCanvas);
                const bool inverted = selected || hoveredNeuron == &node;
                const bool diamond = lab && node.layer > 0 && node.layer + 1 < (int)counts.size();
                if (diamond)
                {
                    const float r = radius * 1.16f;
                    const ImVec2 top(p.x,p.y-r), right(p.x+r,p.y), bottom(p.x,p.y+r), left(p.x-r,p.y);
                    draw->AddQuadFilled(top,right,bottom,left,inverted ? ink : paper);
                    draw->AddQuad(top,right,bottom,left,inverted ? ink : color,radius >= 10 ? 2.f : 1.f);
                    if (selected)
                        draw->AddQuad(ImVec2(p.x,p.y-r-3),ImVec2(p.x+r+3,p.y),
                            ImVec2(p.x,p.y+r+3),ImVec2(p.x-r-3,p.y),ink);
                }
                else
                {
                    if (spectr && radius >= 5)
                    {
                        if (selected)
                            draw->AddRect(ImVec2(start.x-3,start.y-3),ImVec2(end.x+3,end.y+3),ink,0,0,2);
                        else
                            draw->AddRectFilled(ImVec2(start.x+3,start.y+3),ImVec2(end.x+3,end.y+3),
                                ImGui::GetColorU32(Palette().desktop));
                    }
                    draw->AddRectFilled(start, end, inverted ? ink : paper);
                    draw->AddRect(start, end, inverted ? ink : color, 0, 0, radius >= 10 ? 2.0f : 1.0f);
                }
                if (console && !spectr && !inverted && radius >= 10 && (node.layer == 0 || node.layer == (int)counts.size()-1))
                    draw->AddRect(ImVec2(start.x+3,start.y+3),ImVec2(end.x-3,end.y-3),color);
                const bool meter = spectr && liveBrain && radius >= 5;
                if (meter)
                {
                    const float left = start.x+2, right = end.x-2, bottom = end.y-2;
                    const float level = (std::min)(1.f,std::abs(node.value));
                    draw->AddRectFilled(ImVec2(left,bottom-2),ImVec2(right,bottom),ImGui::GetColorU32(ImGuiCol_TableBorderLight));
                    if (level > 0)
                        draw->AddRectFilled(ImVec2(left,bottom-2),ImVec2(left+(right-left)*level,bottom),inverted ? paper : color);
                }
                if (radius >= (meter ? 9 : 8))
                {
                    const char* symbols[] = {"+", Tr("В"), Tr("Д"), "?", Tr("Р"), Tr("М")};
                    const char* symbol = symbols[std::clamp(node.type, 0, 5)];
                    const auto size = ImGui::CalcTextSize(symbol);
                    draw->AddText(ImVec2(p.x-size.x*.5f, p.y-size.y*.5f-(meter ? 2 : 0)), inverted ? paper : color, symbol);
                }
                if (target)
                    draw->AddRect(ImVec2(start.x-4,start.y-4), ImVec2(end.x+4,end.y+4), ink, 0, 0, 2);
            }
            else if (GetTheme().style.squareNeurons)
                draw->AddRectFilled(ImVec2(p.x-radius, p.y-radius), ImVec2(p.x+radius, p.y+radius), color);
            else
                draw->AddCircleFilled(p, radius, color);
			if (target && !circuit)
				draw->AddCircle(p, radius + 6.0f, ImGui::ColorConvertFloat4ToU32(Accent()), 0, 2.0f);
            if (selected)
            {
                if (console && liveBrain) scope.Observe(node.layer,node.index,simulationTick,node.value);
                if (!console && GetTheme().style.squareNeurons)
                    draw->AddRect(ImVec2(p.x-radius-3, p.y-radius-3), ImVec2(p.x+radius+3, p.y+radius+3),
                        ImGui::ColorConvertFloat4ToU32(circuit ? Palette().sectionTitle : Palette().predator), 0, 0, 1.5f);
                else if (!console) draw->AddCircle(p, radius + 4.0f, ImGui::GetColorU32(ImGuiCol_Text), 0, 1.5f);
                if (phosphor || spectr || (lab && node.layer > 0 && node.layer + 1 < (int)counts.size())) continue;
                if (console || HasRetroEffects())
                {
                    const int phase = (int)(now * 10) % 8;
                    ImVec4 color = console ? Warning() : Palette().sectionTitle;
                    color.w = !HasRetroEffects() || phase == 0 || phase == 2 ? 1.0f : console ? .65f : .22f;
                    const float r = radius + 5, length = std::clamp(radius * .65f, 3.0f, 7.0f);
                    for (int x : {-1, 1}) for (int y : {-1, 1})
                    {
                        const ImVec2 corner(p.x + x*r, p.y + y*r);
                        draw->AddLine(corner, ImVec2(corner.x - x*length, corner.y), ImGui::ColorConvertFloat4ToU32(color), 2);
                        draw->AddLine(corner, ImVec2(corner.x, corner.y - y*length), ImGui::ColorConvertFloat4ToU32(color), 2);
                    }
                }
            }
		}
		draw->PopClipRect();
        const bool indicator = HasRetroEffects() && liveBrain;
        char tickLabel[32];
        snprintf(tickLabel, sizeof(tickLabel), "%s", Tr("ТАКТ"));
        if (indicator && circuit && available.x > 355)
            snprintf(tickLabel, sizeof(tickLabel), Tr("ТАКТ %06u"), simulationTick);
        const float indicatorWidth = indicator ? ImGui::CalcTextSize(tickLabel).x + 24 : 0.0f;
        draw->PushClipRect(canvasMin, ImVec2((std::max)(canvasMin.x, canvasMax.x-indicatorWidth), canvasMax.y), true);
        draw->AddText(ImVec2(canvasMin.x+2, canvasMin.y+2), ImGui::ColorConvertFloat4ToU32(Muted()),
            IsConnecting() ? Tr("ЛКМ по подсвеченной цели · Esc / ПКМ — отмена") : Tr("ПКМ — меню нейрона или связи"));
        draw->PopClipRect();
        if (indicator)
        {
            draw->PushClipRect(canvasMin, canvasMax, true);
            const ImVec2 lamp(canvasMax.x - indicatorWidth + 6, canvasMin.y + 6);
            const ImVec4 color = activity.lampOn ? Palette().success : Muted();
            draw->AddRectFilled(lamp, ImVec2(lamp.x+5, lamp.y+5), ImGui::ColorConvertFloat4ToU32(color));
            draw->AddText(ImVec2(lamp.x+11, canvasMin.y+2), ImGui::ColorConvertFloat4ToU32(Muted()), tickLabel);
            draw->PopClipRect();
        }
		if (hoveredNeuron)
		{
			ImGui::BeginTooltip();
			ImGui::Text(Tr("Слой %d · нейрон %d"), hoveredNeuron->layer + 1, hoveredNeuron->index + 1);
			ImGui::TextUnformatted(hoveredNeuron->typeName);
			if (hoveredNeuron->caption && *hoveredNeuron->caption)
				ImGui::TextUnformatted(hoveredNeuron->caption);
			ImGui::Text(Tr("Значение: %.3f"), hoveredNeuron->value);
			if (IsConnecting())
				ImGui::TextUnformatted(CanLinkTo(hoveredNeuron->layer, hoveredNeuron->index) ? Tr("ЛКМ — выбрать цель") :
					Tr("Недоступная цель: нужен следующий слой и новая связь."));
			ImGui::EndTooltip();
		}
		else if (hoveredConnection)
		{
			ImGui::BeginTooltip();
			ImGui::Text(Tr("%d:%d → %d:%d · вес %+.3f"), hoveredConnection->layer+1, hoveredConnection->index+1,
				hoveredConnection->destinationLayer+1, hoveredConnection->destinationIndex+1, hoveredConnection->weight);
			ImGui::TextUnformatted(Tr("ПКМ — изменить вес или удалить связь"));
			ImGui::EndTooltip();
		}
		ImGui::EndChild();
		ImGui::PopStyleColor();
	}

  private:
	bool Visible(const GraphConnection& edge) const
	{
		if (edge.destinationLayer < 0 || edge.destinationLayer >= (int)counts.size() || edge.destinationIndex < 0 ||
			edge.destinationIndex >= counts[edge.destinationLayer]) return false;
		const bool attached = (edge.layer == selectedLayer && edge.index == selectedIndex) ||
			(edge.destinationLayer == selectedLayer && edge.destinationIndex == selectedIndex);
		return !selectedConnectionsOnly || selectedLayer < 0 || attached;
	}
	std::vector<int> counts;
	ImVec2 center;
	float scale = 1.0f, columnStep = 90.0f;
};
} // namespace vlsui
