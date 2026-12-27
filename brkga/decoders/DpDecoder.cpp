//
// Created by Italo Goncalves on 16/02/23.
//

#include "DpDecoder.h"
#include "../../commons/Constants.h"
#include "../../commons/EvaluationBudget.h"
#include "../../commons/Penalty.h"
#include <map>
#include <utility>
#include <vector>
#include <algorithm>
#include <cassert>
#include <utility>

DpDecoder::DpDecoder(Instance instance) : instance(instance) {
    this->dp_n = instance.getNumberOfNodes();
    this->dp_cost = new double[dp_n + 1];
    this->dp_hasViolation = new int[dp_n + 1];
    this->dp_parent = new int[dp_n + 1];
}

double DpDecoder::decode(const vector<double> &chromosome) const {
    auto giantTour = buildGiantTour(chromosome);
    if (!EvaluationBudget::tryConsume()) {
        return INFINITY;
    }
    return calcFitnessQuadratic(true, giantTour);
}

vector<vector<int>> DpDecoder::decodeRoutes(const vector<double> &chromosome) const {
    auto giantTour = buildGiantTour(chromosome);
    EvaluationBudget::tryConsume();
    calcFitnessQuadratic(true, giantTour);
    vector<vector<int>> routes;
    int cursor = static_cast<int>(giantTour.size());
    vector<pair<int, int>> segments;
    while (cursor > 0) {
        int parent = dp_parent[cursor];
        if (parent < 0) {
            break;
        }
        segments.emplace_back(parent, cursor);
        cursor = parent;
    }
    reverse(segments.begin(), segments.end());
    for (const auto &segment: segments) {
        vector<int> route;
        for (int i = segment.first; i < segment.second; ++i) {
            route.push_back(giantTour[i]);
        }
        if (!route.empty()) {
            routes.push_back(route);
        }
    }
    return routes;
}

int DpDecoder::getBrkgaChromosomeSize() const {
    return (int) instance.getCustomerSize() + 2 * instance.getChargeStationsSize();
}

vector<int> DpDecoder::buildGiantTour(const vector<double> &genes) const {
    vector<pair<double, int>> seq;
    int idx_chromosome = 0;
    for (auto client: instance.getCustomers()) {
        seq.emplace_back(genes[idx_chromosome], client);
        idx_chromosome++;
    }
    for (auto cs: instance.getChargeStationsNodes()) {
        seq.emplace_back(genes[idx_chromosome], cs);
        idx_chromosome++;
    }
    std::sort(seq.begin(), seq.end());
    // remover esse map!!!
    // usar um vetor
    map<int, double> chargingStationsMap;
    for (auto cs: instance.getChargeStationsNodes()) {
        chargingStationsMap[cs] = genes[idx_chromosome];
        idx_chromosome++;
    }
    //assert(idx_chromosome == routes.size());
    vector<int> giantTour;
    for (auto pair_di: seq) {
        int node = pair_di.second;
        bool active = true;
        if (instance.isChargingStation(node)) {
            active = chargingStationsMap[node] >= 0.5;
        }
        if (active) { // clientes e charging Stations
            giantTour.push_back(node);
        }
    }

    return giantTour;
}

void DpDecoder::pdReset() const {
    for (int i = 0; i <= dp_n; i++) {
        dp_parent[i] = -1;
        dp_cost[i] = INFINITY;
        dp_hasViolation[i] = true;
    }
}

// ou vai para o próximo ou vai para o DEPOT
double DpDecoder::calcFitnessQuadratic(bool allowViolations, const vector<int> &giantTour) const {
    pdReset();
    dp_cost[0] = 0;
    dp_hasViolation[0] = 0;

    for (int i = 0; i < giantTour.size(); i++) {

        double load = instance.getLoadCapacity();
        double battery = instance.getBatteryCapacity();
        double time = instance.getAvailableTime();
        double distance = 0;
        double batterViolationCount = 0;
        bool foundViolation = false;

        for (int j = i + 1; j <= giantTour.size(); j++) {

            int from = (i + 1 == j) ? instance.getDepotNode() : giantTour[j - 2];
            int to = giantTour[j - 1];

            double edgeW = instance.nodeDist(from, to);

            battery -= edgeW * instance.getBatteryConsumptionRate();
            time -= edgeW / instance.getVelocity();
            time -= instance.getServicesTimes(to);
            load -= instance.getDemandDouble(to);
            distance += edgeW;
            foundViolation |= (load < 0) || (battery < 0) || (time < 0);

            if (instance.isChargingStation(to)) {
                if (battery < 0) batterViolationCount += abs(battery);
                time -= (instance.getBatteryCapacity() - max(battery, 0.0)) * instance.getBatteryChargeRate();
                battery = instance.getBatteryCapacity();
            }

            foundViolation |= (batterViolationCount > 0) || (time < 0);
            if (!allowViolations && foundViolation) break;

            double distToDepot = instance.nodeDist(to, 0);
            double endRouteBattery = battery - distToDepot * instance.getBatteryConsumptionRate();
            double endRouteTime = time - distToDepot / instance.getVelocity();
            bool endRouteViolation = foundViolation || endRouteBattery < 0 || endRouteTime < 0;

            if (endRouteViolation && !allowViolations) continue;

            double routeCost = distance + distToDepot;
            if (Penalty::isLegacy()) {
                routeCost += BATTERY_VIOLATIONS_VALUE * abs(batterViolationCount);
                if (load < 0) routeCost += CAPACITY_VIOLATIONS_VALUE * abs(load);
                if (time < 0) routeCost += TIME_VIOLATIONS_VALUE * abs(time);
                if (endRouteBattery < 0) routeCost += BATTERY_VIOLATIONS_VALUE * abs(endRouteBattery);
            } else {
                vector<int> candidate;
                candidate.push_back(instance.getDepotNode());
                for (int k = i + 1; k <= j; ++k) {
                    candidate.push_back(giantTour[k - 1]);
                }
                candidate.push_back(instance.getDepotNode());
                RouteResourceUsage usage = Penalty::simulateRoute(candidate, instance);
                routeCost = usage.distance
                            + Penalty::capacityPenalty(usage.load, instance)
                            + Penalty::batteryPenalty(usage.batteryDeficit, instance);
            }

            if (dp_cost[i] + routeCost < dp_cost[j]) {
                dp_cost[j] = dp_cost[i] + routeCost;
                dp_parent[j] = i;
                dp_hasViolation[j] = dp_hasViolation[i] || endRouteViolation;
            }
        }
    }

    if (dp_cost[giantTour.size() - 1] == INFINITY) {
        assert(dp_cost[giantTour.size() - 1] != INFINITY);
    }

    double fitness = dp_cost[giantTour.size()];
    bool hasViolations = dp_hasViolation[giantTour.size()];
    (void) hasViolations;

    if (!Penalty::isLegacy() && !giantTour.empty()) {
        int cursor = static_cast<int>(giantTour.size());
        int usedRoutes = 0;
        while (cursor > 0) {
            int parent = dp_parent[cursor];
            if (parent < 0) {
                break;
            }
            usedRoutes++;
            cursor = parent;
        }
        fitness += Penalty::fleetPenalty(usedRoutes, instance);
    }

    return fitness;
}