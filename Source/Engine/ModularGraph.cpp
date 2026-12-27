#include "Engine/ModularGraph.h"
#include "Engine/Port.h"
#include <algorithm>
#include <cstddef>

ModularGraph::Node* ModularGraph::findNode(int moduleId)
{
    for (Node& node : nodes_)
        if (node.id == moduleId)
            return &node;
    return nullptr;
}

const ModularGraph::Node* ModularGraph::findNode(int moduleId) const
{
    for (const Node& node : nodes_)
        if (node.id == moduleId)
            return &node;
    return nullptr;
}

Module* ModularGraph::findModule(int moduleId)
{
    Node* node = findNode(moduleId);
    return node != nullptr ? node->module.get() : nullptr;
}

const Module* ModularGraph::findModule(int moduleId) const
{
    const Node* node = findNode(moduleId);
    return node != nullptr ? node->module.get() : nullptr;
}

int ModularGraph::addModule(std::unique_ptr<Module> module)
{
    if (module == nullptr)
        return -1;

    const int id = nextModuleId_++;
    Node node;
    node.id = id;
    node.module = std::move(module);

    nodes_.push_back(std::move(node));
    moduleIds_.push_back(id);
    return id;
}

std::unique_ptr<Module> ModularGraph::removeModule(int moduleId)
{
    for (auto it = nodes_.begin(); it != nodes_.end(); ++it)
    {
        if (it->id != moduleId)
            continue;

        removeConnectionsForModule(moduleId);
        auto module = std::move(it->module);
        nodes_.erase(it);
        moduleIds_.erase(std::remove(moduleIds_.begin(), moduleIds_.end(), moduleId),
                         moduleIds_.end());
        return module;
    }

    return nullptr;
}

void ModularGraph::removeConnectionsForModule(int moduleId)
{
    connections_.erase(
        std::remove_if(connections_.begin(),
                       connections_.end(),
                       [moduleId](const Connection& c)
                       { return c.sourceModuleId == moduleId || c.destModuleId == moduleId; }),
        connections_.end());
}

bool ModularGraph::hasConnection(const Connection& connection) const
{
    for (const Connection& existing : connections_)
    {
        if (existing.sourceModuleId == connection.sourceModuleId &&
            existing.sourcePortIndex == connection.sourcePortIndex &&
            existing.destModuleId == connection.destModuleId &&
            existing.destPortIndex == connection.destPortIndex)
            return true;
    }
    return false;
}

bool ModularGraph::isConnectionValid(const Connection& connection) const
{
    const Module* source = findModule(connection.sourceModuleId);
    const Module* dest = findModule(connection.destModuleId);

    if (source == nullptr || dest == nullptr)
        return false;

    if (connection.sourcePortIndex < 0 || connection.sourcePortIndex >= source->numOutputs())
        return false;
    if (connection.destPortIndex < 0 || connection.destPortIndex >= dest->numInputs())
        return false;

    const Port& sourcePort = source->outputs()[connection.sourcePortIndex];
    const Port& destPort = dest->inputs()[connection.destPortIndex];

    if (sourcePort.direction != PortDirection::output)
        return false;
    if (destPort.direction != PortDirection::input)
        return false;

    if (sourcePort.kind != destPort.kind)
        return false;

    if (sourcePort.numChannels != destPort.numChannels)
        return false;

    for (const Connection& existing : connections_)
        if (existing.destModuleId == connection.destModuleId &&
            existing.destPortIndex == connection.destPortIndex)
            return false;

    return true;
}

bool ModularGraph::connect(Connection connection)
{
    if (!isConnectionValid(connection))
        return false;

    connections_.push_back(connection);
    return true;
}
bool ModularGraph::disconnect(Connection connection)
{
    for (auto it = connections_.begin(); it != connections_.end(); ++it)
    {
        if (it->sourceModuleId == connection.sourceModuleId &&
            it->sourcePortIndex == connection.sourcePortIndex &&
            it->destModuleId == connection.destModuleId &&
            it->destPortIndex == connection.destPortIndex)
        {
            connections_.erase(it);
            return true;
        }
    }
    return false;
}
void ModularGraph::prepare(double sampleRate, int maxBlockSize)
{
    for (Node& node : nodes_)
        node.module->prepare(sampleRate, maxBlockSize);
}
void ModularGraph::reset()
{
    for (Node& node : nodes_)
        node.module->reset();
}
