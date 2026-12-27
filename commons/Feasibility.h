#ifndef MASTERDEGREE_FEASIBILITY_H
#define MASTERDEGREE_FEASIBILITY_H

#include "Chromosome.h"
#include "Instance.h"

struct FeasibilityReport {
    bool customerCoverage = false;
    bool cargoCapacity = false;
    bool batteryAutonomy = false;
    bool fleetSize = false;
    int missingCustomers = 0;
    int duplicateCustomers = 0;
    int usedVehicles = 0;
    double capacityViolation = 0.0;
    double batteryViolation = 0.0;

    bool isFeasible() const {
        return customerCoverage && cargoCapacity && batteryAutonomy && fleetSize;
    }
};

class Feasibility {
public:
    static FeasibilityReport evaluate(const Chromosome &chromosome, const Instance &instance);
    static bool coversAllCustomers(const Chromosome &chromosome, const Instance &instance);
    static bool respectsCargoCapacity(const Chromosome &chromosome, const Instance &instance);
    static bool respectsBatteryAutonomy(Chromosome chromosome, const Instance &instance);
    static bool respectsFleetSize(const Chromosome &chromosome, const Instance &instance);
};

#endif //MASTERDEGREE_FEASIBILITY_H
