#include "Penalty.h"

#include "Constants.h"
#include "FleetRule.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
PenaltyMode gMode = PenaltyMode::Normalized;
}

void Penalty::setMode(PenaltyMode mode) {
    gMode = mode;
}

void Penalty::setMode(const std::string &name) {
    if (name == "normalized") {
        gMode = PenaltyMode::Normalized;
        return;
    }
    if (name == "legacy") {
        gMode = PenaltyMode::Legacy;
        return;
    }
    throw std::invalid_argument("unknown penalty mode: " + name);
}

PenaltyMode Penalty::mode() {
    return gMode;
}

std::string Penalty::modeName() {
    return gMode == PenaltyMode::Legacy ? "legacy" : "normalized";
}

bool Penalty::isLegacy() {
    return gMode == PenaltyMode::Legacy;
}

double Penalty::referenceDistance(const Instance &instance) {
    double total = 0.0;
    int depot = instance.getDepotNode();
    for (int customer: instance.getCustomersVector()) {
        total += 2.0 * instance.nodeDist(depot, customer);
    }
    return total > EPS ? total : 1.0;
}

double Penalty::weight(const Instance &instance) {
    return kLambda * referenceDistance(instance);
}

bool Penalty::hasActiveTimeHorizon(const Instance &instance) {
    double horizon = instance.getAvailableTime();
    return std::isfinite(horizon) && horizon > 0.0 && horizon < kInactiveTimeHorizon;
}

double Penalty::capacityViolation(double load, const Instance &instance) {
    double capacity = instance.getLoadCapacity();
    if (!(capacity > EPS)) {
        return 0.0;
    }
    return std::max(0.0, load - capacity) / capacity;
}

double Penalty::batteryViolation(double deficitEnergy, const Instance &instance) {
    double battery = instance.getBatteryCapacity();
    if (!(battery > EPS)) {
        return 0.0;
    }
    return std::max(0.0, deficitEnergy) / battery;
}

double Penalty::fleetViolation(int usedRoutes, const Instance &instance) {
    int fleet = instance.getFleetSize();
    if (fleet <= 0) {
        return 0.0;
    }
    if (FleetRule::isCap()) {
        return std::max(0, usedRoutes - fleet) / static_cast<double>(fleet);
    }
    return std::max(0, fleet - usedRoutes) / static_cast<double>(fleet);
}

double Penalty::capacityPenalty(double load, const Instance &instance) {
    if (isLegacy()) {
        double excess = std::max(0.0, load - instance.getLoadCapacity());
        return excess * kLegacyWeight;
    }
    return weight(instance) * capacityViolation(load, instance);
}

double Penalty::batteryPenalty(double deficitEnergy, const Instance &instance) {
    if (isLegacy()) {
        return std::max(0.0, deficitEnergy) * kLegacyWeight;
    }
    return weight(instance) * batteryViolation(deficitEnergy, instance);
}

double Penalty::fleetPenalty(int usedRoutes, const Instance &instance) {
    if (isLegacy()) {
        return 0.0;
    }
    return weight(instance) * fleetViolation(usedRoutes, instance);
}

double Penalty::timePenalty(double timeOverage, const Instance &instance) {
    if (!isLegacy()) {
        return 0.0;
    }
    return std::max(0.0, timeOverage) * kLegacyWeight;
}

double Penalty::totalPenalty(double load, double batteryDeficit, int usedRoutes,
                             double timeOverage, const Instance &instance) {
    return capacityPenalty(load, instance)
           + batteryPenalty(batteryDeficit, instance)
           + fleetPenalty(usedRoutes, instance)
           + timePenalty(timeOverage, instance);
}

RouteResourceUsage Penalty::simulateRoute(const std::vector<int> &nodes, const Instance &instance) {
    RouteResourceUsage usage;
    if (nodes.empty()) {
        return usage;
    }

    std::vector<int> path = nodes;
    int depot = instance.getDepotNode();
    if (path.front() != depot) {
        path.insert(path.begin(), depot);
    }
    if (path.back() != depot) {
        path.push_back(depot);
    }

    double battery = instance.getBatteryCapacity();
    double timeLeft = instance.getAvailableTime();
    double consumption = instance.getBatteryConsumptionRate();
    double velocity = instance.getVelocity();

    for (size_t i = 1; i < path.size(); ++i) {
        int from = path[i - 1];
        int to = path[i];
        double dist = instance.nodeDist(from, to);
        usage.distance += dist;
        usage.load += instance.getDemandDouble(to);

        double needed = dist * consumption;
        double available = std::max(battery, 0.0);
        if (needed > available + EPS) {
            usage.batteryDeficit += needed - available;
        }
        battery -= needed;

        if (std::isfinite(velocity) && velocity > EPS) {
            timeLeft -= dist / velocity;
        }
        timeLeft -= instance.getServicesTimes(to);

        if (to == depot || instance.isChargingStation(to)) {
            if (instance.isChargingStation(to) && std::isfinite(instance.getBatteryChargeRate())) {
                double missing = std::max(0.0, instance.getBatteryCapacity() - std::max(battery, 0.0));
                timeLeft -= missing * instance.getBatteryChargeRate();
            }
            battery = instance.getBatteryCapacity();
        }
    }

    if (timeLeft < 0.0) {
        usage.timeOverage = -timeLeft;
    }
    return usage;
}
