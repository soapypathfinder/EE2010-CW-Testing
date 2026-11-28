#include "SimulationEngine.h"
#include "FewestLinks.h"

#include <algorithm>
#include <utility>

namespace {
const int MAX_RUN_STEPS = 10000;  // safety guard for run()
}

SimulationEngine::SimulationEngine() {
    stepCount = 0;
    nextMessageId = 1;
    selectedPolicy = std::make_unique<FewestLinks>();
}

int SimulationEngine::addMessage(char source, Priority priority) {
    // D is the destination, so only A, B, C, E, F may originate messages.
    if (source == 'D' || !network.hasNode(source) || !network.isNodeActive(source)) {
        return -1;
    }
    int id = nextMessageId++;
    messages.push_back(Message(id, source, priority));
    logger.addEvent(priority == Priority::Emergency ? "MessageSubmitted(Emergency)"
                                                    : "MessageSubmitted(Normal)",
                    stepCount, id, {source});
    return id;
}

void SimulationEngine::setPolicy(std::unique_ptr<RoutingPolicy> policy) {
    if (!policy) {
        return;
    }
    selectedPolicy = std::move(policy);
    logger.addEvent("PolicyChanged(" + selectedPolicy->getName() + ")",
                    stepCount, std::nullopt, {});
}

void SimulationEngine::setNodeActive(char id, bool active) {
    if (!network.hasNode(id) || network.isNodeActive(id) == active) {
        return;
    }
    network.setNodeActive(id, active);
    logger.addEvent(active ? "StationRestored" : "StationFailed",
                    stepCount, std::nullopt, {id});

    // A message currently travelling that is sitting at a failed station
    // can no longer continue.
    if (!active && activeMessageIndex.has_value()) {
        Message& m = messages[*activeMessageIndex];
        if (m.getCurrentStation() == id) {
            m.setStatus(MessageStatus::Undeliverable);
            logger.addEvent("MessageUndeliverable", stepCount, m.getId(), {id});
            activeMessageIndex.reset();
        }
    }
}

void SimulationEngine::setLinkActive(char a, char b, bool active) {
    if (!network.hasLink(a, b) || network.isLinkActive(a, b) == active) {
        return;
    }
    network.setLinkActive(a, b, active);
    logger.addEvent(active ? "LinkRestored" : "LinkFailed",
                    stepCount, std::nullopt, {a, b});
}

std::optional<std::size_t> SimulationEngine::selectNextMessage() {
    // Messages are stored in arrival order, so the first match in each
    // priority class is the oldest (FIFO). Emergency goes first.
    for (std::size_t i = 0; i < messages.size(); ++i) {
        if (messages[i].getStatus() == MessageStatus::Queued &&
            messages[i].getPriority() == Priority::Emergency) {
            return i;
        }
    }
    for (std::size_t i = 0; i < messages.size(); ++i) {
        if (messages[i].getStatus() == MessageStatus::Queued &&
            messages[i].getPriority() == Priority::Normal) {
            return i;
        }
    }
    return std::nullopt;
}

bool SimulationEngine::prepareRouteFromSource(Message& message) {
    std::vector<char> route = selectedPolicy->chooseRoute(network, message.getSource());
    if (route.empty()) {
        message.setStatus(MessageStatus::Undeliverable);
        logger.addEvent("MessageUndeliverable", stepCount, message.getId(),
                        {message.getSource()});
        return false;
    }
    message.setRoute(route);
    message.setStatus(MessageStatus::InTransit);
    logger.addEvent("RouteSelected(" + selectedPolicy->getName() + ")",
                    stepCount, message.getId(), route);
    return true;
}

void SimulationEngine::step() {
    // Only one message travels at a time; a travelling message is never
    // interrupted by a newly arrived one.
    if (!activeMessageIndex.has_value()) {
        std::optional<std::size_t> next = selectNextMessage();
        if (!next.has_value()) {
            return;  // nothing to do, no step consumed
        }
        ++stepCount;
        Message& m = messages[*next];
        if (!prepareRouteFromSource(m)) {
            return;  // undeliverable at the source
        }
        activeMessageIndex = *next;
    } else {
        ++stepCount;
    }

    Message& m = messages[*activeMessageIndex];
    char current = m.getCurrentStation();

    // The station holding the message has failed.
    if (!network.isNodeActive(current)) {
        m.setStatus(MessageStatus::Undeliverable);
        logger.addEvent("MessageUndeliverable", stepCount, m.getId(), {current});
        activeMessageIndex.reset();
        return;
    }

    // Check the rest of the route; reroute from the current station if broken.
    const std::vector<char>& route = m.getRoute();
    auto pos = std::find(route.begin(), route.end(), current);
    std::vector<char> remaining(pos, route.end());
    if (!network.isRouteValid(remaining)) {
        std::vector<char> alt = selectedPolicy->chooseRoute(network, current);
        if (alt.empty()) {
            m.setStatus(MessageStatus::Undeliverable);
            logger.addEvent("MessageUndeliverable", stepCount, m.getId(), {current});
            activeMessageIndex.reset();
            return;
        }
        m.setRoute(alt);
        logger.addEvent("MessageRerouted", stepCount, m.getId(), alt);
    }

    // Move exactly one link.
    char from = m.getCurrentStation();
    m.advanceOneHop();
    char to = m.getCurrentStation();
    logger.addEvent("MessageMoved", stepCount, m.getId(), {from, to});

    if (m.getStatus() == MessageStatus::Delivered) {
        logger.addEvent("MessageDelivered", stepCount, m.getId(), {to});
        activeMessageIndex.reset();
    }
}

void SimulationEngine::run() {
    int guard = 0;
    while (hasPendingWork() && guard < MAX_RUN_STEPS) {
        step();
        ++guard;
    }
}

void SimulationEngine::reset() {
    network = Network();
    messages.clear();
    activeMessageIndex.reset();
    selectedPolicy = std::make_unique<FewestLinks>();
    logger.clear();
    stepCount = 0;
    nextMessageId = 1;
}

const Network& SimulationEngine::getNetwork() const {
    return network;
}

const std::vector<Message>& SimulationEngine::getMessages() const {
    return messages;
}

const EventLogger& SimulationEngine::getLogger() const {
    return logger;
}

const RoutingPolicy& SimulationEngine::getPolicy() const {
    return *selectedPolicy;
}

int SimulationEngine::getStepCount() const {
    return stepCount;
}

bool SimulationEngine::hasPendingWork() const {
    if (activeMessageIndex.has_value()) {
        return true;
    }
    for (const Message& m : messages) {
        if (m.getStatus() == MessageStatus::Queued) {
            return true;
        }
    }
    return false;
}
