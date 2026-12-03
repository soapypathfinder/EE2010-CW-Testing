#ifndef SIMULATIONENGINE_H
#define SIMULATIONENGINE_H

#include "Network.h"
#include "Message.h"
#include "RoutingPolicy.h"
#include "EventLogger.h"
#include <cstddef>
#include <memory>
#include <vector>

// handles message delivery service and acts as core class for selection, rerouting and failure
class SimulationEngine {
private:
    Network network;
    std::vector<Message> messages; // every message submitted in order
    int activeMessageIndex;   // -1 means no message is travelling
    std::unique_ptr<RoutingPolicy> selectedPolicy; // FewestLinks default policy
    EventLogger logger;
    int stepCount;
    int nextMessageId; // ID starts at 1 then increases

    int selectNextMessage();  // returns -1 if no queued message
    bool prepareRouteFromSource(Message& message);

public:
    SimulationEngine();
    /* returns new message ID or -1 if source is entered as D,
     source is inactive or priority entry is invalid */
    int addMessage(char source, Priority priority);
    void setPolicy(std::unique_ptr<RoutingPolicy> policy);
    void setNodeActive(char id, bool active);
    void setLinkActive(char a, char b, bool active);
    void step();
    // calls step until all messages sent or marked undeliverable
    void run();
    // empties queue, log and selected policy back to default
    void reset();
    // getters for display and testing
    const Network& getNetwork() const;
    const std::vector<Message>& getMessages() const;
    const EventLogger& getLogger() const;
    const RoutingPolicy& getPolicy() const;
    int getStepCount() const;
    bool hasPendingWork() const;
};

#endif