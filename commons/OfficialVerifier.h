#ifndef MASTERDEGREE_OFFICIALVERIFIER_H
#define MASTERDEGREE_OFFICIALVERIFIER_H

#include "Chromosome.h"
#include "Instance.h"

#include <string>
#include <vector>

struct OfficialVerificationReport {
    bool customerCoverage = false;
    bool cargoCapacity = false;
    bool batteryAutonomy = false;
    bool fleetSize = false;
    bool routesClosed = false;
    int usedVehicles = 0;
    int missingCustomers = 0;
    int duplicateCustomers = 0;
    double officialDistance = 0.0;
    double reportedDistance = 0.0;
    double distanceDelta = 0.0;
    std::string message;

    bool isFeasible() const {
        return customerCoverage && cargoCapacity && batteryAutonomy && fleetSize && routesClosed;
    }
};

class OfficialVerifier {
public:
    static double euclidean(const Instance &instance, int from, int to);
    static OfficialVerificationReport verify(const Chromosome &chromosome, const Instance &instance,
                                             double reportedDistance = -1.0);
    static OfficialVerificationReport verifyRoutes(const std::vector<std::vector<int>> &routes,
                                                   const Instance &instance,
                                                   double reportedDistance = -1.0);
    static Chromosome loadSolution(const std::string &path, const Instance &instance);
    static void dumpSolution(const Chromosome &chromosome, const Instance &instance,
                             const std::string &path, double reportedDistance);
};

#endif
