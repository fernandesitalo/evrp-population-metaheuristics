//
// Created by Italo Goncalves on 03/11/22.
//

#include "SimpleDecoder.h"
#include <algorithm>
#include <utility>
#include <cassert>
#include "../../commons/Constants.h"
#include "../../commons/EvaluationBudget.h"
#include "../../commons/FleetRule.h"
#include "../../commons/Penalty.h"

SimpleDecoder::SimpleDecoder(Instance instance) : instance(std::move(instance)) {}

vector<int> SimpleDecoder::getCustomersAndChargingStationsSequence(const vector<double> &chromosome) const {
    vector<pair<double, int>> seq;
    auto it = chromosome.begin();
    for (auto client: instance.getCustomers()) {
        seq.emplace_back(*it, client);
        it++;
    }
    for (auto cs: instance.getChargeStationsNodes()) {
        seq.emplace_back(*it, cs);
        it++;
    }
    const int separators = FleetRule::isCap()
            ? instance.getFleetSize() - 1
            : max(instance.getFleetSize(), instance.getCustomerSize()) - 1;
    for (int i = 0; i < separators; ++i) {
        seq.emplace_back(*it, SEPARATE_ROUTES);
        it++;
    }

    assert(it == chromosome.end());

    std::sort(seq.begin(), seq.end());

    vector<int> customersAndChargingStationsSequence;
    for (auto node: seq) {
        customersAndChargingStationsSequence.push_back(node.second);
    }

    return customersAndChargingStationsSequence;
}

int SimpleDecoder::getBrkgaChromosomeSize() const{
    const int separators = FleetRule::isCap()
            ? instance.getFleetSize() - 1
            : max(instance.getFleetSize(), instance.getCustomerSize()) - 1;
    return instance.getCustomerSize() + separators + instance.getChargeStationsSize();
}


double SimpleDecoder::evaluate(vector<int> customerAndChargingStationsSequence) const {
    if (!EvaluationBudget::tryConsume()) {
        return INF_DOUBLE_VALUE;
    }

    vector<vector<int> > routes;
    int idxNodes = 0;

    // separate routes with being and end in the depot node
    while (customerAndChargingStationsSequence.size() > idxNodes) {
        vector<int> route = vector<int>{instance.getDepotNode()};

        while (customerAndChargingStationsSequence.size() > idxNodes && customerAndChargingStationsSequence[idxNodes] != SEPARATE_ROUTES) {
            route.push_back(customerAndChargingStationsSequence[idxNodes]);
            idxNodes++;
        }
        route.push_back(instance.getDepotNode());
        routes.push_back(route);
        idxNodes++;
    }

    double fitness = 0.;
    int usedRoutes = 0;
    for (const auto& route: routes) {
        fitness += evaluateSingleRoute(route);
        bool hasCustomer = false;
        for (int node: route) {
            if (instance.isCustomer(node)) {
                hasCustomer = true;
                break;
            }
        }
        if (hasCustomer) {
            usedRoutes++;
        }
    }

    if (!Penalty::isLegacy()) {
        fitness += Penalty::fleetPenalty(usedRoutes, instance);
    }

    return fitness;
}

double SimpleDecoder::evaluateSingleRouteLegacy(const vector<int>& route) const {

    if (route.size() == 2 && route.front() == instance.getDepotNode() && route.back() == instance.getDepotNode())
        return 0.;

    double fitness = 0.0;
    double loadCapacity_ = instance.getLoadCapacity();
    double battery_ = instance.getBatteryCapacity();
    double time_ = instance.getAvailableTime();

    int lastClientInThisRoute_idx = 0;
    for (int i = 0; i < route.size(); i++) {
        if (instance.isCustomer(route[i])) {
            lastClientInThisRoute_idx = i;
        }
    }

    for (int i = 1; i < route.size(); i++) {
        int from = route[i - 1];
        int to = route[i];

        // verificar se consigo ir para o deposito depois de ja ter passado por todos clientes.
        if (i > lastClientInThisRoute_idx) {
            double distToDepot = instance.nodeDist(from, instance.getDepotNode());
            double neededBattery = distToDepot * instance.getBatteryConsumptionRate();
            if (battery_ >= neededBattery) {
                time_ -= (distToDepot / instance.getVelocity()) + instance.getServicesTimes(instance.getDepotNode());
                battery_ -= neededBattery;
                fitness += distToDepot;
                // Is the last client in this route, so if I have battery to back to the depot, I will do it...
                break;
            }
        }

        double dist = instance.nodeDist(from, to);

        double neededLoadCapacity = instance.getDemandDouble(to);
        double neededBattery = dist * instance.getBatteryConsumptionRate();
        double neededTime = (dist / instance.getVelocity()) + instance.getServicesTimes(to);

        loadCapacity_ -= neededLoadCapacity;
        battery_ -= neededBattery;
        time_ -= neededTime;

        // Apply battery penalty
        if (battery_ < 0) {
            fitness += abs(battery_) * BATTERY_VIOLATIONS_VALUE;
        }
        // If is a charge Station
        if (instance.isChargingStation(to)) {
            time_ -= (instance.getBatteryCapacity() - battery_) * instance.getBatteryChargeRate();
            battery_ = instance.getBatteryCapacity();
        }
        fitness += dist;
    }

    // Apply Time penalty
    if (time_ < 0) {
        fitness += fabs(time_) * TIME_VIOLATIONS_VALUE;
    }

    // Apply loadCapacity penalty
    if (loadCapacity_ < 0) {
        fitness += fabs(loadCapacity_) * CAPACITY_VIOLATIONS_VALUE;
    }

    return fitness;
}

double SimpleDecoder::evaluateSingleRouteNormalized(const vector<int>& route) const {
    if (route.size() == 2 && route.front() == instance.getDepotNode() && route.back() == instance.getDepotNode())
        return 0.;

    RouteResourceUsage usage = Penalty::simulateRoute(route, instance);
    return usage.distance
           + Penalty::capacityPenalty(usage.load, instance)
           + Penalty::batteryPenalty(usage.batteryDeficit, instance);
}

double SimpleDecoder::evaluateSingleRoute(const vector<int>& route) const {
    if (Penalty::isLegacy()) {
        return evaluateSingleRouteLegacy(route);
    }
    return evaluateSingleRouteNormalized(route);
}

double SimpleDecoder::decode(const vector<double> &chromosome) const {
    auto customersAndChargingStationsSequence = getCustomersAndChargingStationsSequence(chromosome);
    return evaluate(customersAndChargingStationsSequence);
}

vector<vector<int>> SimpleDecoder::decodeRoutes(const vector<double> &chromosome) const {
    auto sequence = getCustomersAndChargingStationsSequence(chromosome);
    vector<vector<int>> routes;
    size_t idx = 0;
    while (idx < sequence.size()) {
        vector<int> route;
        while (idx < sequence.size() && sequence[idx] != SEPARATE_ROUTES) {
            route.push_back(sequence[idx]);
            idx++;
        }
        if (!route.empty()) {
            routes.push_back(route);
        }
        idx++;
    }
    return routes;
}
