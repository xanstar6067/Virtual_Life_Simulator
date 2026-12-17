#include "Language.h"
#include "NeuralNetRenderer.h"

void NeuralNetRenderer::ResetSelection()
{
	view.ClearSelection();
	view.activity = {};
	editor.Reset();
	selectedNeuron = nullptr;
	selectedBrain = nullptr;
	selectedNeuronCaption = selectedNeuronTypeName = "";
	selectedNeuronValue = selectedNeuronMemory = 0.0f;
}

void NeuralNetRenderer::Render(const Bot::BrainView* brain, const ImVec2& size)
{
	if (selectedBrain != brain->allNeurons)
		ResetSelection();
	selectedBrain = brain->allNeurons;
	const char* inputs[] = {vlsui::Tr("энергия"), vlsui::Tr("зрение"), vlsui::Tr("возраст"), vlsui::Tr("направление"), vlsui::Tr("высота")};
	const char* outputs[] = {vlsui::Tr("поворот"), vlsui::Tr("движение"), vlsui::Tr("фотосинтез"), vlsui::Tr("размножение"), vlsui::Tr("атака")};
	auto& counts = layerCounts;
	counts.clear();
	std::vector<vlsui::GraphNeuron> neurons;
	std::vector<vlsui::GraphConnection> connections;
	for (int layer = 0; layer < (int)NumNeuronLayers; ++layer)
	{
		const int count = NeuronsInLayer;
		counts.push_back(count);
		for (int index = 0; index < count; ++index)
		{
			const auto& neuron = brain->allNeurons[layer][index];
			const char* caption = layer == 0 ? inputs[index] : layer == (int)NumNeuronLayers - 1 ? outputs[index] : "";
			const char* typeName = vlsui::Tr(Neuron::GetTextFromType(neuron.type));
			neurons.push_back({layer, index, (int)neuron.type, caption, typeName, brain->allValues[layer][index]});
			for (unsigned c = 0; c < neuron.numConnections; ++c)
			{
				const auto& edge = neuron.allConnections[c];
				connections.push_back({layer, index, edge.dest_layer, edge.dest_neuron, edge.weight * 1.0f});
			}
		}
	}
	auto& rules = editorRules;
	rules = {1.0f, ConnectionWeightMin * 1.0f, ConnectionWeightMax * 1.0f, {}};
	for (int type = 0; type < 6; ++type) rules.maxConnections[type] = (int)MaxConnectionsPerNeuronType[type];
	editor.Prepare(view, *brain, counts, rules);
	view.Draw(neurons, connections, counts, size);
	selectedNeuron = nullptr;
	selectedNeuronCaption = selectedNeuronTypeName = "";
	for (const auto& node : neurons)
		if (node.layer == view.selectedLayer && node.index == view.selectedIndex)
		{
			selectedNeuron = &brain->allNeurons[node.layer][node.index];
			selectedNeuronCaption = node.caption;
			selectedNeuronTypeName = node.typeName;
			selectedNeuronValue = node.value;
			selectedNeuronMemory = (float)brain->allMemory[node.layer][node.index];
			break;
		}
}
