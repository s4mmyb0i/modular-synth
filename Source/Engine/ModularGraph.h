#pragma once

#include "Engine/Module.h"
#include "Engine/Connection.h"
#include <memory>
#include <vector>

class ModularGraph
{
public:
    int addModule(std::unique_ptr<Module> module);
    std::unique_ptr<Module> removeModule(int moduleId);

    bool connect(Connection connection);
    bool disconnect(Connection connection);
    bool isConnectionValid(const Connection& connection) const;

    Module* findModule(int moduleId);
    const Module* findModule(int moduleId) const;

    const std::vector<int>& moduleIds() const
    {
        return moduleIds_;
    }
    const std::vector<Connection>& connections() const
    {
        return connections_;
    }

    void prepare(double sampleRate, int maxBlockSize);
    void reset();

private:
    struct Node
    {
        int id = -1;
        std::unique_ptr<Module> module;
    };

    Node* findNode(int moduleId);
    const Node* findNode(int moduleId) const;
    bool hasConnection(const Connection& connection) const;
    void removeConnectionsForModule(int moduleId);

    int nextModuleId_ = 1;
    std::vector<Node> nodes_;
    std::vector<int> moduleIds_;
    std::vector<Connection> connections_;
};
