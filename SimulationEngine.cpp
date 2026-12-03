#include "SimulationEngine.h"
#include "FewestLinks.h"

#include <algorithm>
#include <utility>

SimulationEngine::SimulationEngine() {
    stepCount = 0;
    nextMessageId = 1;
    activeMessageIndex = -1;
    selectedPolicy = std::make_unique<FewestLinks>();
}

int SimulationEngine::addMessage(char source, Priority priority) {
    if (source == 'D' || !network.isNodeActive(source) ||
        (priority != Priority::Normal && priority != Priority::Emergency)) {
        return -1;
    }
    int id = nextMessageId++;
    // FIFO per priority order added and searched by selectNextMessage()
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
                    stepCount, -1, {});
}

void SimulationEngine::setNodeActive(char id, bool active) {
    if (!network.hasNode(id) || network.isNodeActive(id) == active) {
        return;
    }
    network.setNodeActive(id, active);
    logger.addEvent(active ? "StationRestored" : "StationFailed",
                    stepCount, -1, {id});

    // a travelling message sitting at a failed station can't continue
    if (!active && activeMessageIndex != -1) {
        Message& m = messages[activeMessageIndex];
        if (m.getCurrentStation() == id) {
            m.setStatus(MessageStatus::Undeliverable);
            logger.addEvent("MessageUndeliverable", stepCount, m.getId(), {id});
            activeMessageIndex = -1;
        }
    }
}

void SimulationEngine::setLinkActive(char a, char b, bool active) {
    if (!network.hasLink(a, b) || network.isLinkActive(a, b) == active) {
        return;
    }
    network.setLinkActive(a, b, active);
    logger.addEvent(active ? "LinkRestored" : "LinkFailed",
                    stepCount, -1, {a, b});
}

int SimulationEngine::selectNextMessage() {
    // emergency first, then normal. oldest first within each
    // O(n) complexity fine for short list
    for (std::size_t i = 0; i < messages.size(); ++i) {
        if (messages[i].getStatus() == MessageStatus::Queued &&
            messages[i].getPriority() == Priority::Emergency) {
            return static_cast<int>(i);
        }
    }
    for (std::size_t i = 0; i < messages.size(); ++i) {
        if (messages[i].getStatus() == MessageStatus::Queued &&
            messages[i].getPriority() == Priority::Normal) {
            return static_cast<int>(i);
        }
    }
    return -1; // empty queue
}

bool SimulationEngine::prepareRouteFromSource(Message& message) {
    // returns empty vector if no usable route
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
    // only one message travels at a time
    if (activeMessageIndex == -1) {
        int next = selectNextMessage();
        if (next == -1) {
            return; // nothing queued so no step used
        }
        // counted as a step even if message is undeliverable
        ++stepCount;
        Message& m = messages[next];
        if (!prepareRouteFromSource(m)) {
            return;  // undeliverable at the source so no step counted
        }
        activeMessageIndex = next;
    } else {
        ++stepCount;
    }

    Message& m = messages[activeMessageIndex];
    char current = m.getCurrentStation();

    // check the rest of the route and reroutes from the current station if broken
    const std::vector<char>& route = m.getRoute();
    auto pos = std::find(route.begin(), route.end(), current);
    std::vector<char> remaining(pos, route.end());
    if (!network.isRouteValid(remaining)) {
        std::vector<char> alt = selectedPolicy->chooseRoute(network, current);
        if (alt.empty()) {
            m.setStatus(MessageStatus::Undeliverable);
            logger.addEvent("MessageUndeliverable", stepCount, m.getId(), {current});
            activeMessageIndex = -1;
            return;
        }
        m.setRoute(alt);
        logger.addEvent("MessageRerouted", stepCount, m.getId(), alt);
    }

    // move exactly one step
    char from = m.getCurrentStation();
    m.advanceOneHop();
    char to = m.getCurrentStation();
    logger.addEvent("MessageMoved", stepCount, m.getId(), {from, to});

    if (m.getStatus() == MessageStatus::Delivered) {
        logger.addEvent("MessageDelivered", stepCount, m.getId(), {to});
        activeMessageIndex = -1;
    }
}

void SimulationEngine::run() {
    while (hasPendingWork()) {
        step();
    }
}

void SimulationEngine::reset() {
    *this = SimulationEngine();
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
    if (activeMessageIndex != -1) {
        return true;
    }
    for (const Message& m : messages) {
        if (m.getStatus() == MessageStatus::Queued) {
            return true;
        }
    }
    return false;
}
