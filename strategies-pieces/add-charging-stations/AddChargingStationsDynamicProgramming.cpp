#include "AddChargingStationsDynamicProgramming.h"

#include "../../commons/Constants.h"
#include "../../commons/EvaluationBudget.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

using namespace std;

namespace {

constexpr int kBatteryBins = 240;

int energyToBin(double energy, double capacity) {
    if (capacity <= EPS) {
        return 0;
    }
    double ratio = max(0.0, min(1.0, energy / capacity));
    return static_cast<int>(llround(ratio * (kBatteryBins - 1)));
}

double binToEnergy(int bin, double capacity) {
    return capacity * static_cast<double>(bin) / static_cast<double>(kBatteryBins - 1);
}

double consumption(const Instance &instance, int from, int to) {
    return instance.nodeDist(from, to) * instance.getBatteryConsumptionRate();
}

}  // namespace

void AddChargingStationsDynamicProgramming::execute(Chromosome &chromosome, const Instance &instance) {
    chromosome.removeChargingStations(instance);
    for (auto &route: *chromosome.getRoutesRef()) {
        vector<int> customers = route.getNodes();
        vector<int> decoded;
        double fitness = 0.0;
        bool ok = insertStationsProcedure(customers, instance, decoded, fitness);
        if (!ok) {
            route.resetFitnessAndViolations(instance);
            route.setFitness(INF_DOUBLE_VALUE);
            route.setValidFitness(true);
            continue;
        }
        *route.getNodesRef() = decoded;
        route.setFitness(fitness);
        route.setValidFitness(true);
    }
}

AddChargingStationsDynamicProgramming::AddChargingStationsDynamicProgramming() = default;

bool AddChargingStationsDynamicProgramming::insertStationsProcedure(vector<int> &route, const Instance &instance) {
    vector<int> decoded;
    double fitness = 0.0;
    bool ok = insertStationsProcedure(route, instance, decoded, fitness);
    if (ok) {
        route = decoded;
    }
    return ok;
}

bool AddChargingStationsDynamicProgramming::insertStationsProcedure(
        const vector<int> &customerRoute,
        const Instance &instance,
        vector<int> &decodedRoute,
        double &fitness) {
    decodedRoute.clear();
    fitness = INF_DOUBLE_VALUE;
    if (!EvaluationBudget::tryConsume()) {
        return false;
    }
    if (customerRoute.empty()) {
        fitness = 0.0;
        return true;
    }

    vector<int> sequence;
    sequence.push_back(instance.getDepotNode());
    for (int node: customerRoute) {
        if (instance.isCustomer(node)) {
            sequence.push_back(node);
        }
    }
    sequence.push_back(instance.getDepotNode());

    const int n = static_cast<int>(sequence.size());
    const double capacity = instance.getBatteryCapacity();
    const double inf = numeric_limits<double>::infinity();

    vector<vector<double>> dp(n, vector<double>(kBatteryBins, inf));
    vector<vector<int>> parentBin(n, vector<int>(kBatteryBins, -1));
    vector<vector<int>> parentCs(n, vector<int>(kBatteryBins, -1));

    dp[0][kBatteryBins - 1] = 0.0;

    auto relax = [&](int nextIndex, int nextBin, double nextCost, int fromBin, int csNode) {
        if (nextBin < 0 || nextBin >= kBatteryBins) {
            return;
        }
        if (nextCost + EPS < dp[nextIndex][nextBin]) {
            dp[nextIndex][nextBin] = nextCost;
            parentBin[nextIndex][nextBin] = fromBin;
            parentCs[nextIndex][nextBin] = csNode;
        }
    };

    for (int i = 0; i < n - 1; ++i) {
        for (int bin = 0; bin < kBatteryBins; ++bin) {
            if (!isfinite(dp[i][bin])) {
                continue;
            }
            double remaining = binToEnergy(bin, capacity);
            int from = sequence[i];
            int to = sequence[i + 1];

            double directNeed = consumption(instance, from, to);
            if (directNeed <= remaining + EPS) {
                double leftover = remaining - directNeed;
                if (to == instance.getDepotNode() || instance.isChargingStation(to)) {
                    leftover = capacity;
                }
                relax(i + 1, energyToBin(leftover, capacity),
                      dp[i][bin] + instance.nodeDist(from, to), bin, -1);
            }

            for (int cs: instance.getChargeStationsNodes()) {
                double toCs = consumption(instance, from, cs);
                double fromCs = consumption(instance, cs, to);
                if (toCs > remaining + EPS || fromCs > capacity + EPS) {
                    continue;
                }
                double leftover = capacity - fromCs;
                if (to == instance.getDepotNode()) {
                    leftover = capacity;
                }
                double cost = dp[i][bin] + instance.nodeDist(from, cs) + instance.nodeDist(cs, to);
                relax(i + 1, energyToBin(leftover, capacity), cost, bin, cs);
            }
        }
    }

    double bestCost = inf;
    int bestBin = -1;
    for (int bin = 0; bin < kBatteryBins; ++bin) {
        if (dp[n - 1][bin] + EPS < bestCost) {
            bestCost = dp[n - 1][bin];
            bestBin = bin;
        }
    }
    if (bestBin < 0 || !isfinite(bestCost)) {
        return false;
    }

    vector<int> reconstructed;
    int bin = bestBin;
    for (int i = n - 1; i >= 1; --i) {
        reconstructed.push_back(sequence[i]);
        int cs = parentCs[i][bin];
        int prevBin = parentBin[i][bin];
        if (prevBin < 0) {
            return false;
        }
        if (cs >= 0) {
            reconstructed.push_back(cs);
        }
        bin = prevBin;
    }
    reconstructed.push_back(sequence[0]);
    reverse(reconstructed.begin(), reconstructed.end());

    decodedRoute.clear();
    for (size_t i = 1; i + 1 < reconstructed.size(); ++i) {
        decodedRoute.push_back(reconstructed[i]);
    }
    fitness = bestCost;
    return true;
}
