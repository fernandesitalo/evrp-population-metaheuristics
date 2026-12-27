#include "FleetRule.h"

#include <stdexcept>
#include <utility>
#include <vector>

namespace {
FleetRuleMode gMode = FleetRuleMode::Official;
}

void FleetRule::setMode(FleetRuleMode mode) {
    gMode = mode;
}

void FleetRule::setMode(const std::string &name) {
    if (name == "official") {
        gMode = FleetRuleMode::Official;
        return;
    }
    if (name == "cap") {
        gMode = FleetRuleMode::Cap;
        return;
    }
    throw std::invalid_argument("unknown fleet rule: " + name);
}

FleetRuleMode FleetRule::mode() {
    return gMode;
}

std::string FleetRule::modeName() {
    return gMode == FleetRuleMode::Cap ? "cap" : "official";
}

bool FleetRule::isCap() {
    return gMode == FleetRuleMode::Cap;
}

bool FleetRule::isOfficial() {
    return gMode == FleetRuleMode::Official;
}

bool FleetRule::acceptsRouteCount(int usedRoutes, const Instance &instance) {
    int required = instance.getFleetSize();
    if (required <= 0 || usedRoutes <= 0) {
        return false;
    }
    if (isCap()) {
        return usedRoutes <= required;
    }
    return usedRoutes >= required;
}

bool FleetRule::exceedsCap(int usedRoutes, const Instance &instance) {
    return isCap() && usedRoutes > instance.getFleetSize();
}

void FleetRule::ensureMinimumRoutes(std::vector<std::vector<int>> &routes, const Instance &instance) {
    if (!isOfficial()) {
        return;
    }
    const int required = instance.getFleetSize();
    int guard = 0;
    while (static_cast<int>(routes.size()) < required && guard++ < required + 8) {
        int best = -1;
        for (int i = 0; i < static_cast<int>(routes.size()); ++i) {
            if (routes[i].size() < 2) {
                continue;
            }
            if (best < 0 || routes[i].size() > routes[best].size() ||
                (routes[i].size() == routes[best].size() && i < best)) {
                best = i;
            }
        }
        if (best < 0) {
            break;
        }
        const int cut = static_cast<int>(routes[best].size()) / 2;
        std::vector<int> right(routes[best].begin() + cut, routes[best].end());
        routes[best].erase(routes[best].begin() + cut, routes[best].end());
        routes.push_back(std::move(right));
    }
}
