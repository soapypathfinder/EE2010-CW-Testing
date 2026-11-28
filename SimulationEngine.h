#ifndef SIMULATIONENGINE_H
#define SIMULATIONENGINE_H

#include "Network.h"
#include "Message.h"
#include "RoutingPolicy.h"
#include "EventLogger.h"
#include <cstddef>
#include <memory>
#include <vector>

class SimulationEngine {
private:
    Network network;
    std::vector<Message> messages;
    int activeMessageIndex;   // -1 means no message is travelling
    std::unique_ptr<RoutingPolicy> selectedPolicy;
    EventLogger logger;
    int stepCount;
    int nextMessageId;

    int selectNextMessage();  // returns -1 if no queued message
    bool prepareRouteFromSource(Message& message);

public:
    SimulationEngine();
    int addMessage(char source, Priority priority);
    void setPolicy(std::unique_ptr<RoutingPolicy> policy);
    void setNodeActive(char id, bool active);
    void setLinkActive(char a, char b, bool active);
    void step();
    void run();
    void reset();
    const Network& getNetwork() const;
    const std::vector<Message>& getMessages() const;
    const EventLogger& getLogger() const;
    // Additive read-only accessors.
    const RoutingPolicy& getPolicy() const;
    int getStepCount() const;
    bool hasPendingWork() const;
};

#endif