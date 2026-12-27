#include "Feasibility.h"
#include "FleetRule.h"
#include "../strategies-pieces/add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"
#include "Utils.h"
#include <cmath>
#include <map>
#include <set>

static vector<int> customerNodes(const Route &route, const Instance &instance) {
    vector<int> customers;
    for (int node: route.getNodes()) {
        if (instance.isCustomer(node)) {
            customers.push_back(node);
        }
    }
    return customers;
}

static double routeDemand(const Route &route, const Instance &instance) {
    double demand = 0.0;
    for (int node: route.getNodes()) {
        if (instance.isCustomer(node)) {
            demand += instance.getDemandDouble(node);
        }
    }
    return demand;
}

static bool routeHasChargingStation(const Route &route, const Instance &instance) {
    for (int node: route.getNodes()) {
        if (instance.isChargingStation(node)) {
            return true;
        }
    }
    return false;
}

static double simulateBatteryViolation(const vector<int> &nodes, const Instance &instance) {
    if (nodes.empty()) {
        return 0.0;
    }

    vector<int> path = nodes;
    if (path.front() != instance.getDepotNode()) {
        path.insert(path.begin(), instance.getDepotNode());
    }
    if (path.back() != instance.getDepotNode()) {
        path.push_back(instance.getDepotNode());
    }

    double battery = instance.getBatteryCapacity();
    double violation = 0.0;
    for (size_t i = 1; i < path.size(); ++i) {
        int from = path[i - 1];
        int to = path[i];
        battery -= instance.nodeDist(from, to) * instance.getBatteryConsumptionRate();
        if (battery < 0) {
            violation += fabs(battery);
        }
        if (to == instance.getDepotNode() || instance.isChargingStation(to)) {
            battery = instance.getBatteryCapacity();
        }
    }
    return violation;
}

FeasibilityReport Feasibility::evaluate(const Chromosome &chromosome, const Instance &instance) {
    FeasibilityReport report;
    map<int, int> customerCount;
    for (int customer: instance.getCustomers()) {
        customerCount[customer] = 0;
    }

    report.usedVehicles = 0;
    report.capacityViolation = 0.0;
    for (const auto &route: chromosome.getRoutes()) {
        auto customers = customerNodes(route, instance);
        if (!customers.empty()) {
            report.usedVehicles++;
        }
        for (int customer: customers) {
            customerCount[customer]++;
        }
        double demand = routeDemand(route, instance);
        if (demand - instance.getLoadCapacity() > EPS) {
            report.capacityViolation += demand - instance.getLoadCapacity();
        }
    }

    report.missingCustomers = 0;
    report.duplicateCustomers = 0;
    for (const auto &entry: customerCount) {
        if (entry.second == 0) {
            report.missingCustomers++;
        } else if (entry.second > 1) {
            report.duplicateCustomers += entry.second - 1;
        }
    }

    report.customerCoverage = report.missingCustomers == 0 && report.duplicateCustomers == 0;
    report.cargoCapacity = report.capacityViolation <= EPS;
    report.fleetSize = FleetRule::acceptsRouteCount(report.usedVehicles, instance);
    report.batteryAutonomy = respectsBatteryAutonomy(chromosome, instance);
    report.batteryViolation = 0.0;
    if (!report.batteryAutonomy) {
        Chromosome decoded = chromosome;
        AddChargingStationsGreedyAndEvaluate addChargingStations;
        addChargingStations.execute(decoded, instance);
        if (std::isinf(decoded.getOnlyFitness())) {
            report.batteryViolation = 1.0;
        }
    }
    return report;
}

bool Feasibility::coversAllCustomers(const Chromosome &chromosome, const Instance &instance) {
    return evaluate(chromosome, instance).customerCoverage;
}

bool Feasibility::respectsCargoCapacity(const Chromosome &chromosome, const Instance &instance) {
    return evaluate(chromosome, instance).cargoCapacity;
}

bool Feasibility::respectsFleetSize(const Chromosome &chromosome, const Instance &instance) {
    return evaluate(chromosome, instance).fleetSize;
}

bool Feasibility::respectsBatteryAutonomy(Chromosome chromosome, const Instance &instance) {
    bool storedRouteHasStations = false;
    for (const auto &route: chromosome.getRoutes()) {
        if (routeHasChargingStation(route, instance)) {
            storedRouteHasStations = true;
            break;
        }
    }

    if (storedRouteHasStations) {
        for (const auto &route: chromosome.getRoutes()) {
            if (simulateBatteryViolation(route.getNodes(), instance) > EPS) {
                return false;
            }
        }
        return true;
    }

    AddChargingStationsGreedyAndEvaluate addChargingStations;
    addChargingStations.execute(chromosome, instance);
    return !std::isinf(chromosome.getOnlyFitness());
}
