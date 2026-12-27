#include "AddChargingStationsDijkstra.h"

#include "../../commons/Constants.h"
#include "../../commons/EvaluationBudget.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <tuple>
#include <vector>

using namespace std;

namespace {

constexpr int kBatteryBins = 40;

double energyNeed(const Instance &instance, int from, int to) {
    return instance.nodeDist(from, to) * instance.getBatteryConsumptionRate();
}

int energyToBin(double energy, double capacity) {
    if (capacity <= EPS) {
        return 0;
    }
    double ratio = max(0.0, min(1.0, energy / capacity));
    return static_cast<int>(llround(ratio * (kBatteryBins - 1)));
}

double binToEnergy(int bin, double capacity) {
    return capacity * static_cast<double>(bin) / static_cast<double>(kBatteryBins - 1);
}

bool simulateBattery(const vector<int> &pathWithDepot, const Instance &instance) {
    double battery = instance.getBatteryCapacity();
    for (size_t i = 1; i < pathWithDepot.size(); ++i) {
        double need = energyNeed(instance, pathWithDepot[i - 1], pathWithDepot[i]);
        if (need > battery + EPS) {
            return false;
        }
        battery -= need;
        int to = pathWithDepot[i];
        if (to == instance.getDepotNode() || instance.isChargingStation(to)) {
            battery = instance.getBatteryCapacity();
        }
    }
    return true;
}

double pathDistance(const vector<int> &pathWithDepot, const Instance &instance) {
    double fitness = 0.0;
    for (size_t i = 1; i < pathWithDepot.size(); ++i) {
        fitness += instance.nodeDist(pathWithDepot[i - 1], pathWithDepot[i]);
    }
    return fitness;
}

vector<int> customerOnly(const vector<int> &nodes, const Instance &instance) {
    vector<int> customers;
    for (int node: nodes) {
        if (instance.isCustomer(node)) {
            customers.push_back(node);
        }
    }
    return customers;
}

int bestStation(int from, int to, double remaining, const Instance &instance) {
    int bestCs = -1;
    double bestCost = numeric_limits<double>::infinity();
    for (int cs: instance.getChargeStationsNodes()) {
        if (energyNeed(instance, from, cs) > remaining + EPS) {
            continue;
        }
        if (energyNeed(instance, cs, to) > instance.getBatteryCapacity() + EPS) {
            continue;
        }
        double cost = instance.nodeDist(from, cs) + instance.nodeDist(cs, to);
        if (cost < bestCost) {
            bestCost = cost;
            bestCs = cs;
        }
    }
    return bestCs;
}

vector<int> greedyDecodePath(const vector<int> &customers, const Instance &instance) {
    vector<int> path{instance.getDepotNode()};
    double battery = instance.getBatteryCapacity();
    int previous = instance.getDepotNode();

    auto travelTo = [&](int node) -> bool {
        double need = energyNeed(instance, previous, node);
        if (need > battery + EPS) {
            int cs = bestStation(previous, node, battery, instance);
            if (cs < 0) {
                return false;
            }
            path.push_back(cs);
            battery = instance.getBatteryCapacity();
            previous = cs;
            need = energyNeed(instance, previous, node);
            if (need > battery + EPS) {
                return false;
            }
        }
        path.push_back(node);
        battery -= energyNeed(instance, previous, node);
        previous = node;
        return true;
    };

    for (int customer: customers) {
        if (!travelTo(customer)) {
            return {};
        }
    }
    if (!travelTo(instance.getDepotNode())) {
        return {};
    }
    return path;
}

vector<int> dijkstraLayeredPath(const vector<int> &customers, const Instance &instance) {
    vector<int> sequence{instance.getDepotNode()};
    sequence.insert(sequence.end(), customers.begin(), customers.end());
    sequence.push_back(instance.getDepotNode());

    struct LayerNode {
        int id;
        int original;
        bool chargingStation;
    };

    vector<LayerNode> mandatory(sequence.size());
    vector<vector<LayerNode>> gapStations(sequence.size() > 0 ? sequence.size() - 1 : 0);
    int nextId = 0;
    for (size_t i = 0; i < sequence.size(); ++i) {
        mandatory[i] = {nextId++, sequence[i], false};
        if (i + 1 < sequence.size()) {
            for (int cs: instance.getChargeStationsNodes()) {
                gapStations[i].push_back({nextId++, cs, true});
            }
        }
    }

    const int nodeCount = nextId;
    vector<int> originalOf(nodeCount, -1);
    for (const auto &node: mandatory) {
        originalOf[node.id] = node.original;
    }
    for (const auto &gap: gapStations) {
        for (const auto &node: gap) {
            originalOf[node.id] = node.original;
        }
    }

    vector<vector<int>> outgoing(nodeCount);
    for (size_t i = 0; i + 1 < mandatory.size(); ++i) {
        outgoing[mandatory[i].id].push_back(mandatory[i + 1].id);
        for (const auto &csNode: gapStations[i]) {
            outgoing[mandatory[i].id].push_back(csNode.id);
            outgoing[csNode.id].push_back(mandatory[i + 1].id);
        }
    }

    vector<vector<double>> best(nodeCount, vector<double>(kBatteryBins, numeric_limits<double>::infinity()));
    vector<vector<int>> parentNode(nodeCount, vector<int>(kBatteryBins, -1));
    vector<vector<int>> parentBin(nodeCount, vector<int>(kBatteryBins, -1));

    int startId = mandatory.front().id;
    int startBin = kBatteryBins - 1;
    best[startId][startBin] = 0.0;

    using State = tuple<double, int, int>;
    priority_queue<State, vector<State>, greater<>> states;
    states.emplace(0.0, startId, startBin);

    const double capacity = instance.getBatteryCapacity();
    while (!states.empty()) {
        auto [cost, nodeId, bin] = states.top();
        states.pop();
        if (cost > best[nodeId][bin] + EPS) {
            continue;
        }
        double remaining = binToEnergy(bin, capacity);
        for (int nextId: outgoing[nodeId]) {
            int fromOriginal = originalOf[nodeId];
            int toOriginal = originalOf[nextId];
            double need = energyNeed(instance, fromOriginal, toOriginal);
            if (need > remaining + EPS) {
                continue;
            }
            double leftover = remaining - need;
            if (toOriginal == instance.getDepotNode() || instance.isChargingStation(toOriginal)) {
                leftover = capacity;
            }
            int nextBin = energyToBin(leftover, capacity);
            double nextCost = cost + instance.nodeDist(fromOriginal, toOriginal);
            if (nextCost + EPS < best[nextId][nextBin]) {
                best[nextId][nextBin] = nextCost;
                parentNode[nextId][nextBin] = nodeId;
                parentBin[nextId][nextBin] = bin;
                states.emplace(nextCost, nextId, nextBin);
            }
        }
    }

    int targetId = mandatory.back().id;
    double bestCost = numeric_limits<double>::infinity();
    int bestTargetBin = -1;
    for (int bin = 0; bin < kBatteryBins; ++bin) {
        if (best[targetId][bin] < bestCost) {
            bestCost = best[targetId][bin];
            bestTargetBin = bin;
        }
    }
    if (bestTargetBin < 0) {
        return {};
    }

    vector<int> path;
    int nodeId = targetId;
    int bin = bestTargetBin;
    int guard = 0;
    while (nodeId >= 0 && guard++ < nodeCount * kBatteryBins) {
        path.push_back(originalOf[nodeId]);
        int prev = parentNode[nodeId][bin];
        int prevBin = parentBin[nodeId][bin];
        nodeId = prev;
        bin = prevBin;
    }
    reverse(path.begin(), path.end());
    if (path.size() < 2 || path.front() != instance.getDepotNode() || path.back() != instance.getDepotNode()) {
        return {};
    }
    return path;
}

}  // namespace

AddChargingStationsDijkstra::AddChargingStationsDijkstra() = default;

bool AddChargingStationsDijkstra::decodeRoute(const vector<int> &customerRoute,
                                              const Instance &instance,
                                              vector<int> &decodedRoute,
                                              double &fitness) {
    decodedRoute.clear();
    fitness = INF_DOUBLE_VALUE;
    if (!EvaluationBudget::tryConsume()) {
        return false;
    }
    vector<int> customers = customerOnly(customerRoute, instance);
    if (customers.empty()) {
        fitness = 0.0;
        return true;
    }

    vector<int> greedyPath = greedyDecodePath(customers, instance);
    vector<int> dijkstraPath = dijkstraLayeredPath(customers, instance);

    vector<int> chosen;
    if (!dijkstraPath.empty() && simulateBattery(dijkstraPath, instance)) {
        chosen = dijkstraPath;
    }
    if (!greedyPath.empty() && simulateBattery(greedyPath, instance)) {
        if (chosen.empty() || pathDistance(greedyPath, instance) + EPS < pathDistance(chosen, instance)) {
            chosen = greedyPath;
        }
    }
    if (chosen.empty()) {
        return false;
    }

    for (size_t i = 1; i + 1 < chosen.size(); ++i) {
        decodedRoute.push_back(chosen[i]);
    }
    fitness = pathDistance(chosen, instance);
    return simulateBattery(chosen, instance);
}

void AddChargingStationsDijkstra::execute(Chromosome &chromosome, const Instance &instance) {
    chromosome.removeChargingStations(instance);
    for (auto &route: *chromosome.getRoutesRef()) {
        vector<int> decoded;
        double fitness = 0.0;
        bool ok = decodeRoute(route.getNodes(), instance, decoded, fitness);
        if (!ok) {
            route.setFitness(INF_DOUBLE_VALUE);
            route.setValidFitness(true);
            continue;
        }
        *route.getNodesRef() = decoded;
        route.setFitness(fitness);
        route.setValidFitness(true);
    }
}
