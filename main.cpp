#if 1
#include "SimulationEngine.h"
#include "FewestLinks.h"
#include "PreferredRoute.h"

#include <cctype>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {

void menu() {
    std::cout << "\n===== RescueMesh =====\n"
                 " 1. View network\n"
                 " 2. Send message\n"
                 " 3. Change routing policy\n"
                 " 4. Advance one step\n"
                 " 5. Run simulation to completion\n"
                 " 6. Fail station\n"
                 " 7. Restore station\n"
                 " 8. Fail connection\n"
                 " 9. Restore connection\n"
                 "10. View message statuses\n"
                 "11. View event log\n"
                 "12. Reset simulation\n"
                 " 0. Exit\n";
}

std::string statusName(MessageStatus s) {
    if (s == MessageStatus::Queued) return "Queued";
    if (s == MessageStatus::InTransit) return "InTransit";
    if (s == MessageStatus::Delivered) return "Delivered";
    return "Undeliverable";
}

std::string priorityName(Priority p) {
    return p == Priority::Emergency ? "Emergency" : "Normal";
}

std::string routeText(const std::vector<char>& route) {
    if (route.empty()) return "(none)";
    std::string s;
    for (std::size_t i = 0; i < route.size(); ++i) {
        if (i) s += "-";
        s += route[i];
    }
    return s;
}

bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    return static_cast<bool>(std::getline(std::cin, out));
}

char uppercase(char value) {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(value)));
}

bool readStation(const std::string& line, char& station) {
    std::istringstream input(line);
    char extra;
    if (!(input >> station) || input >> extra) {
        return false;
    }
    station = uppercase(station);
    return true;
}

void showNetwork(const SimulationEngine& sim) {
    const Network& net = sim.getNetwork();
    std::cout << "\nPolicy: " << sim.getPolicy().getName()
              << "   Step: " << sim.getStepCount() << "\nStations:\n";
    for (const NetworkNode& n : net.getNodes()) {
        std::cout << "  " << n.getstationID() << " : "
                  << (n.isActive() ? "working" : "FAILED") << "\n";
    }
    std::cout << "Connections:\n";
    for (const CommunicationLink& l : net.getLinks()) {
        std::cout << "  " << l.getEndpointA() << "-" << l.getEndpointB() << " : "
                  << (l.isActive() ? "working" : "FAILED") << "\n";
    }
    std::cout << "Stored routes:\n";
    for (char from : std::string("ABCEF")) {
        for (const std::vector<char>& r : net.getRoutes(from)) {
            std::cout << "  " << routeText(r) << "\n";
        }
    }
}

void showMessages(const SimulationEngine& sim) {
    const std::vector<Message>& msgs = sim.getMessages();
    if (msgs.empty()) {
        std::cout << "No messages.\n";
        return;
    }
    for (const Message& m : msgs) {
        std::cout << "  #" << m.getId() << "  " << priorityName(m.getPriority())
                  << "|  from " << m.getSource() << " to " << m.getDestination()
                  << "|  at " << m.getCurrentStation()
                  << "|  status " << statusName(m.getStatus())
                  << "|  route " << routeText(m.getRoute()) << "\n";
    }
}

void showLog(const SimulationEngine& sim) {
    const std::vector<Event>& ev = sim.getLogger().getEvents();
    if (ev.empty()) {
        std::cout << "Event log is empty.\n";
        return;
    }
    for (const Event& e : ev) {
        std::cout << "  [step " << e.step << "] " << e.type;
        if (e.messageId != -1) std::cout << "  msg#" << e.messageId;
        if (!e.stationIds.empty()) std::cout << "  " << routeText(e.stationIds);
        std::cout << "\n";
    }
}

void sendMessage(SimulationEngine& sim) {
    std::string line;
    if (!readLine("Source station (A,B,C,E,F): ", line)) return;
    char src;
    if (!readStation(line, src)) {
        std::cout << "Invalid station.\n";
        return;
    }
    if (!sim.getNetwork().hasNode(src)) { std::cout << "Unknown station '" << src << "'.\n"; return; }
    if (src == 'D') { std::cout << "D is the destination; choose another source.\n"; return; }
    if (!sim.getNetwork().isNodeActive(src)) { std::cout << "Station " << src << " is failed.\n"; return; }
    if (!readLine("Priority (N = Normal, E = Emergency): ", line)) return;
    char priority;
    if (!readStation(line, priority) || (priority != 'E' && priority != 'N')) {
        std::cout << "Invalid priority.\n";
        return;
    }
    int id = sim.addMessage(src, priority == 'E' ? Priority::Emergency : Priority::Normal);
    std::cout << "Message #" << id << " queued.\n";
}

void changePolicy(SimulationEngine& sim) {
    std::string line;
    if (!readLine("Policy (1 = FewestLinks, 2 = PreferredRoute): ", line)) return;
    if (line == "1") {
        sim.setPolicy(std::make_unique<FewestLinks>());
        std::cout << "Policy set to FewestLinks.\n";
    } else if (line == "2") {
        sim.setPolicy(std::make_unique<PreferredRoute>());
        std::cout << "Policy set to PreferredRoute.\n";
    } else {
        std::cout << "Invalid policy choice.\n";
    }
}

void changeStation(SimulationEngine& sim, bool active) {
    std::string line;
    if (!readLine("Station: ", line)) return;
    char id;
    if (!readStation(line, id)) {
        std::cout << "Invalid station.\n";
        return;
    }
    if (!sim.getNetwork().hasNode(id)) { std::cout << "Unknown station '" << id << "'.\n"; return; }
    sim.setNodeActive(id, active);
    std::cout << "Station " << id << (active ? " restored.\n" : " failed.\n");
}

void changeLink(SimulationEngine& sim, bool active) {
    std::string line;
    if (!readLine("Connection (e.g. A-B or A B): ", line)) return;
    std::istringstream input(line);
    char a, b, extra;
    if (!(input >> a >> b) || ((b == '-' || b == ',') && !(input >> b)) || input >> extra) {
        std::cout << "Invalid connection format.\n";
        return;
    }
    a = uppercase(a);
    b = uppercase(b);
    if (!sim.getNetwork().hasLink(a, b)) {
        std::cout << "No such connection.\n";
        return;
    }
    sim.setLinkActive(a, b, active);
    std::cout << "Connection " << a << "-" << b << (active ? " restored.\n" : " failed.\n");
}

}  // end of namespace

int main() {
    SimulationEngine sim;
    std::string line;
    while (true) {
        menu();
        if (!readLine("Choice: ", line)) break;
        if (line == "1") showNetwork(sim);
        else if (line == "2") sendMessage(sim);
        else if (line == "3") changePolicy(sim);
        else if (line == "4") {
            if (!sim.hasPendingWork()) std::cout << "Nothing to do: no queued or travelling message.\n";
            else { sim.step(); showMessages(sim); }
        }
        else if (line == "5") {
            if (!sim.hasPendingWork()) std::cout << "Nothing to do: no queued or travelling message.\n";
            else { sim.run(); showMessages(sim); }
        }
        else if (line == "6") changeStation(sim, false);
        else if (line == "7") changeStation(sim, true);
        else if (line == "8") changeLink(sim, false);
        else if (line == "9") changeLink(sim, true);
        else if (line == "10") showMessages(sim);
        else if (line == "11") showLog(sim);
        else if (line == "12") { sim.reset(); std::cout << "Simulation reset.\n"; }
        else if (line == "0") break;
        else std::cout << "Invalid choice. Enter a number from the menu.\n";
    }
    std::cout << "Exiting...\n";
    return 0;
}
#else
#include <iostream>
#include <assert.h>
#include <stdexcept>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

#include "CommunicationLink.h"
#include "EventLogger.h"
#include "FewestLinks.h"
#include "Message.h"
#include "Network.h"
#include "NetworkNode.h"
#include "PreferredRoute.h"
#include "RoutingPolicy.h"
#include "SimulationEngine.h"

using namespace std;

namespace {
    vector<char> makeRoute(const string& stations) {
        return vector<char>(stations.begin(), stations.end());
    }

    bool hasOriginalNetwork(const Network& network) {
        if (network.getNodes().size() != 6 || network.getLinks().size() != 7) {
            return false;
        }

        for (char station : string("ABCDEF")) {
            if (!network.isNodeActive(station)) {
                return false;
            }
        }

        for (const string link : {"AB", "AE", "BC", "BE", "CD", "EF", "FD"}) {
            if (!network.isLinkActive(link[0], link[1]) ||
                !network.isLinkActive(link[1], link[0])) {
                return false;
                }
        }

        return network.getRoutes('A') == vector<vector<char>>{makeRoute("AEFD"), makeRoute("ABCD"), makeRoute("ABEFD")}
        && network.getRoutes('B') == vector<vector<char>>{makeRoute("BEFD"), makeRoute("BCD"), makeRoute("BAEFD")}
        && network.getRoutes('C') == vector<vector<char>>{makeRoute("CD"), makeRoute("CBEFD")}
        && network.getRoutes('E') == vector<vector<char>>{makeRoute("EFD"), makeRoute("EBCD")}
        && network.getRoutes('F') == vector<vector<char>>{makeRoute("FD"), makeRoute("FEBCD")}
        && network.getRoutes('D').empty() && network.getRoutes('Z').empty();
    }
}

int main() {
    NetworkNode node('A');
    cout << "U01a - Is station A initially active?";
    bool stationStartsActive = node.getstationID() == 'A' && node.isActive();
    cout << "-->" << stationStartsActive << endl;
    assert (stationStartsActive);

    cout << "U01b - Can station A be disabled and restored?";
    node.setActive(false);
    bool stationDisabled = !node.isActive();
    node.setActive(true);
    bool stationToggles = stationDisabled && node.isActive();
    cout << "-->" << stationToggles << endl;
    assert (stationToggles);

    CommunicationLink link('A', 'B');
    cout << "U02a - Does A-B connect both ways and reject A-C?";
    bool correctEndpoints = link.getEndpointA() == 'A' && link.getEndpointB() == 'B'
        && link.connects('A', 'B') && link.connects('B', 'A') && !link.connects('A', 'C');
    cout << "-->" << correctEndpoints << endl;
    assert (correctEndpoints);

    cout << "U02b - Does the link start active, disable and restore?";
    bool linkStartsActive = link.isActive();
    link.setActive(false);
    bool linkDisabled = !link.isActive();
    link.setActive(true);
    bool linkToggles = linkStartsActive && linkDisabled && link.isActive();
    cout << "-->" << linkToggles << endl;
    assert (linkToggles);

    Network network;
    cout << "U03a - Are the six stations, seven links and 12 routes correct?";
    bool originalTopology = hasOriginalNetwork(network);
    cout << "-->" << originalTopology << endl;
    assert (originalTopology);

    cout << "U03b - Does initialise restore the network without duplicates?";
    network.setNodeActive('E', false);
    network.setLinkActive('C', 'D', false);
    network.initialise();
    bool networkRestored = hasOriginalNetwork(network);
    cout << "-->" << networkRestored << endl;
    assert (networkRestored);

    cout << "U03c - Are duplicate A and unknown Z rejected?";
    bool duplicateStation = network.addNode('A');
    bool unknownStation = network.addNode('Z');
    bool stationsRejected = !duplicateStation && !unknownStation && hasOriginalNetwork(network);
    cout << "-->" << stationsRejected << endl;
    assert (stationsRejected);

    cout << "U03d - Are invalid links and routes rejected?";
    bool selfLink = network.addLink('A', 'A');
    bool unknownLink = network.addLink('A', 'Z');
    bool duplicateLink = network.addLink('B', 'A');
    bool linksAndRoutesChecked = !selfLink && !unknownLink && !duplicateLink
        && !network.isRouteValid(makeRoute("ABFD")) && !network.isRouteValid(makeRoute("AB"))
        && !network.isRouteValid(makeRoute("AZD")) && network.isRouteValid(makeRoute("ABCD"))
        && hasOriginalNetwork(network);
    cout << "-->" << linksAndRoutesChecked << endl;
    assert (linksAndRoutesChecked);

    Message message(1, 'A', Priority::Emergency);
    cout << "U04a - Are the initial message fields correct?";
    bool correctMessage = message.getId() == 1 && message.getSource() == 'A'
        && message.getDestination() == 'D' && message.getPriority() == Priority::Emergency
        && message.getCurrentStation() == 'A' && message.getStatus() == MessageStatus::Queued;
    cout << "-->" << correctMessage << endl;
    assert (correctMessage);

    cout << "U04b - Is A-B-C-D stored with the message still at A?";
    message.setRoute(makeRoute("ABCD"));
    bool routeStored = message.getRoute() == makeRoute("ABCD") && message.getCurrentStation() == 'A';
    cout << "-->" << routeStored << endl;
    assert (routeStored);

    cout << "U04c - Does the message visit B and C before delivery at D?";
    message.setStatus(MessageStatus::InTransit);
    message.advanceOneHop();
    bool firstHop = message.getCurrentStation() == 'B' && message.getStatus() == MessageStatus::InTransit;
    message.advanceOneHop();
    bool secondHop = message.getCurrentStation() == 'C' && message.getStatus() == MessageStatus::InTransit;
    message.advanceOneHop();
    bool messageDelivered = firstHop && secondHop && message.getCurrentStation() == 'D'
        && message.getStatus() == MessageStatus::Delivered;
    cout << "-->" << messageDelivered << endl;
    assert (messageDelivered);

    cout << "U04d - Is an unknown source rejected?" << endl;
    bool invalidSourceCaught = false;
    try {
        Message invalidMessage(1, 'Z', Priority::Normal);
    }
    catch (invalid_argument const& ex) {
        cerr << ex.what() << endl;
        invalidSourceCaught = true;
    }
    cout << "-->" << invalidSourceCaught << endl;
    assert (invalidSourceCaught);

    cout << "U04e - Is an invalid message ID rejected?" << endl;
    bool invalidIdCaught = false;
    try {
        Message invalidMessage(0, 'A', Priority::Normal);
    }
    catch (invalid_argument const& ex) {
        cerr << ex.what() << endl;
        invalidIdCaught = true;
    }
    cout << "-->" << invalidIdCaught << endl;
    assert (invalidIdCaught);

    cout << "U04f - Is D rejected as a source?" << endl;
    bool invalidDestinationCaught = false;
    try {
        Message invalidMessage(1, 'D', Priority::Normal);
    }
    catch (invalid_argument const& ex) {
        cerr << ex.what() << endl;
        invalidDestinationCaught = true;
    }
    cout << "-->" << invalidDestinationCaught << endl;
    assert (invalidDestinationCaught);

    cout << "U04g - Is an invalid priority rejected?" << endl;
    bool invalidPriorityCaught = false;
    try {
        Message invalidMessage(1, 'A', static_cast<Priority>(2));
    }
    catch (invalid_argument const& ex) {
        cerr << ex.what() << endl;
        invalidPriorityCaught = true;
    }
    cout << "-->" << invalidPriorityCaught << endl;
    assert (invalidPriorityCaught);


    cout << "U05a - Is RoutingPolicy abstract?";
    bool policyIsAbstract = is_abstract<RoutingPolicy>::value;
    cout << "-->" << policyIsAbstract << endl;
    assert (policyIsAbstract);

    PreferredRoute preferred;
    FewestLinks fewest;
    const RoutingPolicy* preferredPolicy = &preferred;
    const RoutingPolicy* fewestPolicy = &fewest;
    Network routingNetwork;
    cout << "U05b - Do base pointers give the correct names and routes?";
    bool correctDispatch = preferredPolicy->getName() == "PreferredRoute"
        && fewestPolicy->getName() == "FewestLinks"
        && preferredPolicy->chooseRoute(routingNetwork, 'A') == makeRoute("AEFD")
        && fewestPolicy->chooseRoute(routingNetwork, 'A') == makeRoute("ABCD");
    cout << "-->" << correctDispatch << endl;
    assert (correctDispatch);

    Network preferredNetwork;
    cout << "U06a - Does PreferredRoute choose A-E-F-D first?";
    bool firstPreferredRoute = preferred.chooseRoute(preferredNetwork, 'A') == makeRoute("AEFD");
    cout << "-->" << firstPreferredRoute << endl;
    assert (firstPreferredRoute);

    cout << "U06b - Does PreferredRoute choose A-B-C-D after E fails?";
    preferredNetwork.setNodeActive('E', false);
    bool preferredFallback = preferred.chooseRoute(preferredNetwork, 'A') == makeRoute("ABCD");
    cout << "-->" << preferredFallback << endl;
    assert (preferredFallback);

    cout << "U06c - Does PreferredRoute return no route when blocked?";
    preferredNetwork.setNodeActive('E', true);
    preferredNetwork.setLinkActive('C', 'D', false);
    preferredNetwork.setLinkActive('F', 'D', false);
    bool noPreferredRoute = preferred.chooseRoute(preferredNetwork, 'A').empty();
    cout << "-->" << noPreferredRoute << endl;
    assert (noPreferredRoute);

    Network fewestNetwork;
    cout << "U07a - Does A-B-C-D win the FewestLinks tie?";
    bool winsAlphabeticalTie = fewest.chooseRoute(fewestNetwork, 'A') == makeRoute("ABCD");
    cout << "-->" << winsAlphabeticalTie << endl;
    assert (winsAlphabeticalTie);

    cout << "U07b - Is B-C-D the shortest route from B?";
    bool shortestFromB = fewest.chooseRoute(fewestNetwork, 'B') == makeRoute("BCD");
    cout << "-->" << shortestFromB << endl;
    assert (shortestFromB);

    cout << "U07c - Does FewestLinks choose A-E-F-D after C fails?";
    fewestNetwork.setNodeActive('C', false);
    bool fewestFallback = fewest.chooseRoute(fewestNetwork, 'A') == makeRoute("AEFD");
    cout << "-->" << fewestFallback << endl;
    assert (fewestFallback);

    cout << "U07d - Does FewestLinks return no route when blocked?";
    fewestNetwork.setNodeActive('C', true);
    fewestNetwork.setLinkActive('C', 'D', false);
    fewestNetwork.setLinkActive('F', 'D', false);
    bool noFewestRoute = fewest.chooseRoute(fewestNetwork, 'A').empty();
    cout << "-->" << noFewestRoute << endl;
    assert (noFewestRoute);

    cout << "U08a - Are messages started and delivered in order 2, 4, 1, 3?";
    SimulationEngine priorityTest;
    priorityTest.addMessage('A', Priority::Normal);
    priorityTest.addMessage('E', Priority::Emergency);
    priorityTest.addMessage('B', Priority::Normal);
    priorityTest.addMessage('F', Priority::Emergency);
    priorityTest.run();

    vector<int> startOrder;
    vector<int> deliveryOrder;
    for (const Event& event : priorityTest.getLogger().getEvents()) {
        if (event.type == "RouteSelected(FewestLinks)") {
            startOrder.push_back(event.messageId);
        }
        if (event.type == "MessageDelivered") {
            deliveryOrder.push_back(event.messageId);
        }
    }
    bool correctPriorityOrder = startOrder == vector<int>{2, 4, 1, 3} && deliveryOrder == startOrder
        && priorityTest.getMessages().size() == 4 && !priorityTest.hasPendingWork();
    cout << "-->" << correctPriorityOrder << endl;
    assert (correctPriorityOrder);

    cout << "U08b - Does the Normal message move one hop per step uninterrupted?";
    SimulationEngine movementTest;
    movementTest.addMessage('A', Priority::Normal);
    movementTest.step();
    const vector<Message>& movingMessages = movementTest.getMessages();
    bool normalAtB = movingMessages.size() == 1 && movingMessages[0].getCurrentStation() == 'B'
        && movingMessages[0].getStatus() == MessageStatus::InTransit && movementTest.getStepCount() == 1;
    movementTest.addMessage('E', Priority::Emergency);
    movementTest.step();
    bool normalAtC = movingMessages.size() == 2 && movingMessages[0].getCurrentStation() == 'C'
        && movingMessages[0].getStatus() == MessageStatus::InTransit
        && movingMessages[1].getStatus() == MessageStatus::Queued && movementTest.getStepCount() == 2;
    movementTest.step();
    bool movesWithoutInterruption = normalAtB && normalAtC && movingMessages.size() == 2
        && movingMessages[0].getCurrentStation() == 'D'
        && movingMessages[0].getStatus() == MessageStatus::Delivered
        && movingMessages[1].getStatus() == MessageStatus::Queued && movementTest.getStepCount() == 3;
    cout << "-->" << movesWithoutInterruption << endl;
    assert (movesWithoutInterruption);

    cout << "U08c - Does the message reroute from B via E and reach D?";
    SimulationEngine rerouteTest;
    rerouteTest.addMessage('A', Priority::Normal);
    rerouteTest.step();
    const vector<Message>& reroutedMessages = rerouteTest.getMessages();
    bool startedAtB = reroutedMessages.size() == 1 && reroutedMessages[0].getCurrentStation() == 'B';
    rerouteTest.setNodeActive('C', false);
    rerouteTest.step();
    bool reroutedAtB = reroutedMessages.size() == 1 && reroutedMessages[0].getCurrentStation() == 'E'
        && reroutedMessages[0].getRoute() == makeRoute("BEFD");
    bool rerouteLogged = false;
    for (const Event& event : rerouteTest.getLogger().getEvents()) {
        if (event.type == "MessageRerouted" && event.step == 2 && event.messageId == 1
            && event.stationIds == makeRoute("BEFD")) {
            rerouteLogged = true;
        }
    }
    rerouteTest.run();
    bool rerouteWorked = startedAtB && reroutedAtB && rerouteLogged && reroutedMessages.size() == 1
        && reroutedMessages[0].getCurrentStation() == 'D'
        && reroutedMessages[0].getStatus() == MessageStatus::Delivered;
    cout << "-->" << rerouteWorked << endl;
    assert (rerouteWorked);

    cout << "U08d - Is the message Undeliverable when D is blocked?";
    SimulationEngine blockedTest;
    blockedTest.setPolicy(make_unique<PreferredRoute>());
    blockedTest.setNodeActive('B', false);
    blockedTest.setLinkActive('C', 'D', false);
    blockedTest.setLinkActive('F', 'D', false);
    blockedTest.addMessage('A', Priority::Normal);
    blockedTest.run();

    const vector<Message>& blockedMessages = blockedTest.getMessages();
    bool messageUndeliverable = blockedMessages.size() == 1 && blockedMessages[0].getCurrentStation() == 'A'
        && blockedMessages[0].getStatus() == MessageStatus::Undeliverable && !blockedTest.hasPendingWork();
    cout << "-->" << messageUndeliverable << endl;
    assert (messageUndeliverable);

    cout << "U08e - Does reset restore the network, policy, log and IDs?";
    blockedTest.reset();
    bool resetState = hasOriginalNetwork(blockedTest.getNetwork()) && blockedTest.getMessages().empty()
        && blockedTest.getLogger().getEvents().empty() && blockedTest.getStepCount() == 0
        && blockedTest.getPolicy().getName() == "FewestLinks" && !blockedTest.hasPendingWork();
    int firstIdAfterReset = blockedTest.addMessage('A', Priority::Normal);
    bool resetWorked = resetState && firstIdAfterReset == 1;
    cout << "-->" << resetWorked << endl;
    assert (resetWorked);

    EventLogger testLog;
    testLog.addEvent("MessageSubmitted(Normal)", 0, 1, {'A'});
    testLog.addEvent("MessageMoved", 1, 1, {'A', 'B'});
    const vector<Event>& logEvents = testLog.getEvents();

    cout << "U09a - Does the first log entry contain the submission fields?";
    bool submissionLogged = logEvents.size() == 2 && logEvents[0].type == "MessageSubmitted(Normal)"
        && logEvents[0].step == 0 && logEvents[0].messageId == 1 && logEvents[0].stationIds == makeRoute("A");
    cout << "-->" << submissionLogged << endl;
    assert (submissionLogged);

    cout << "U09b - Does the movement entry follow with the correct fields?";
    bool movementLogged = logEvents.size() == 2 && logEvents[1].type == "MessageMoved"
        && logEvents[1].step == 1 && logEvents[1].messageId == 1 && logEvents[1].stationIds == makeRoute("AB");
    cout << "-->" << movementLogged << endl;
    assert (movementLogged);

    cout << "U09c - Is the log empty after clear?";
    testLog.clear();
    bool logCleared = testLog.getEvents().empty();
    cout << "-->" << logCleared << endl;
    assert (logCleared);
}

#endif




