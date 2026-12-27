#ifndef MASTERDEGREE_FLEETRULE_H
#define MASTERDEGREE_FLEETRULE_H

#include "Instance.h"

#include <string>
#include <vector>

// IEEE WCCI 2020 defines VEHICLES as the minimum number of routes.
// The historical solver treated the same field as an upper cap.
// Default: official minimum. --fleet-rule cap restores the old ceiling.
enum class FleetRuleMode {
    Official,
    Cap
};

class FleetRule {
public:
    static void setMode(FleetRuleMode mode);
    static void setMode(const std::string &name);
    static FleetRuleMode mode();
    static std::string modeName();
    static bool isCap();
    static bool isOfficial();

    static bool acceptsRouteCount(int usedRoutes, const Instance &instance);
    static bool exceedsCap(int usedRoutes, const Instance &instance);

    // Official mode: split the longest route until there are at least VEHICLES
    // non-empty routes, or until every route has a single customer.
    static void ensureMinimumRoutes(std::vector<std::vector<int>> &routes, const Instance &instance);
};

#endif
