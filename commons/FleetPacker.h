#ifndef MASTERDEGREE_FLEETPACKER_H
#define MASTERDEGREE_FLEETPACKER_H

#include "Instance.h"

#include <vector>

// Capacity-feasible packing of customers into at most VEHICLES routes.
// Used by fleet repair on tight contest instances such as X-n819-k171 and
// X-n916-k207, where first/best-fit decreasing leave leftover bins.
class FleetPacker {
public:
    static bool packCustomers(const std::vector<int> &customers,
                              const Instance &instance,
                              std::vector<std::vector<int>> &routes);
};

#endif
