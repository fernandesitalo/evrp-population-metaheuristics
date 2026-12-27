#ifndef MASTERDEGREE_PENALTY_H
#define MASTERDEGREE_PENALTY_H

#include "Instance.h"

#include <string>
#include <vector>

// Constraint penalties used by the BRKGA Simple and DP decoders.
//
// Default mode ("normalized"):
//   D_ref = sum_{i in I} 2 d_{0i}
//   V_C   = sum_r max(0, L_r - C) / C
//   V_Q   = sum_arcs max(0, h d_ij - max(y, 0)) / Q
//   V_m   = max(0, m - k) / m   (official minimum; cap mode uses max(0, k - m) / m)
//   P     = lambda * D_ref * (V_C + V_Q + V_m),  lambda = 10
//   A feasible solution has P = 0, so fitness equals the official distance.
//
// Legacy mode keeps the historical static weights of 10000 per unit of
// capacity, battery or time violation, including the residual time term.
enum class PenaltyMode {
    Normalized,
    Legacy
};

struct RouteResourceUsage {
    double distance = 0.0;
    double load = 0.0;
    double batteryDeficit = 0.0;
    double timeOverage = 0.0;
};

class Penalty {
public:
    static constexpr double kLambda = 10.0;
    static constexpr double kLegacyWeight = 10000.0;
    static constexpr double kInactiveTimeHorizon = 1e12;

    static void setMode(PenaltyMode mode);
    static void setMode(const std::string &name);
    static PenaltyMode mode();
    static std::string modeName();
    static bool isLegacy();

    static double referenceDistance(const Instance &instance);
    static double weight(const Instance &instance);
    static bool hasActiveTimeHorizon(const Instance &instance);

    static double capacityViolation(double load, const Instance &instance);
    static double batteryViolation(double deficitEnergy, const Instance &instance);
    static double fleetViolation(int usedRoutes, const Instance &instance);

    static double capacityPenalty(double load, const Instance &instance);
    static double batteryPenalty(double deficitEnergy, const Instance &instance);
    static double fleetPenalty(int usedRoutes, const Instance &instance);
    static double timePenalty(double timeOverage, const Instance &instance);

    static double totalPenalty(double load, double batteryDeficit, int usedRoutes,
                               double timeOverage, const Instance &instance);

    // Simulate a depot-closed or customer/CS sequence. Nodes may omit the depot;
    // the simulator inserts it. Charging stations and the depot restore battery to Q.
    static RouteResourceUsage simulateRoute(const std::vector<int> &nodes, const Instance &instance);
};

#endif
