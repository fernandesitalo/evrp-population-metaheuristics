#include "LocalSearchRvndImpl.h"

#include "../../commons/Constants.h"
#include "../../commons/EvaluationBudget.h"
#include "../../commons/FleetRule.h"
#include "../../commons/Utils.h"
#include "../add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <unordered_set>

using namespace std;

namespace {

constexpr double kDistanceTolerance = 1.02;

double demandOf(const vector<int> &route, const Instance &instance) {
    double demand = 0.0;
    for (int customer: route) {
        demand += instance.getDemandDouble(customer);
    }
    return demand;
}

int prevNode(const vector<int> &route, int index, const Instance &instance) {
    return index == 0 ? instance.getDepotNode() : route[index - 1];
}

int nextNode(const vector<int> &route, int index, const Instance &instance) {
    return index + 1 >= static_cast<int>(route.size()) ? instance.getDepotNode() : route[index + 1];
}

void removeEmpty(vector<vector<int>> &routes) {
    routes.erase(remove_if(routes.begin(), routes.end(),
                           [](const vector<int> &route) { return route.empty(); }),
                 routes.end());
}

double decodedFitness(const vector<vector<int>> &routes, const Instance &instance,
                      AbstractAddChargingStations &chargingStations) {
    if (EvaluationBudget::exhausted()) {
        return INF_DOUBLE_VALUE;
    }
    Chromosome chromosome(routes, ChromosomeOrigin::Testing);
    chargingStations.execute(chromosome, instance);
    return chromosome.getFitnessAndViolations(instance);
}

double decodedRouteFitness(const vector<int> &route, const Instance &instance,
                           AbstractAddChargingStations &chargingStations) {
    if (route.empty()) {
        return 0.0;
    }
    return decodedFitness({route}, instance, chargingStations);
}

bool isBadFitness(double fitness) {
    return !isfinite(fitness) || fitness >= INF_DOUBLE_VALUE / 4.0;
}

struct SearchState {
    vector<vector<int>> routes;
    vector<double> routeFitness;
    vector<double> routeDistance;
    vector<char> routeInfeasible;
    double totalFitness = 0.0;
    double totalDistance = 0.0;
    bool granular = false;
    vector<vector<char>> neighbor;
    const Instance *instance = nullptr;
    AbstractAddChargingStations *stations = nullptr;

    void rebuild() {
        const Instance &inst = *instance;
        routeFitness.assign(routes.size(), 0.0);
        routeDistance.assign(routes.size(), 0.0);
        routeInfeasible.assign(routes.size(), 0);
        totalFitness = 0.0;
        totalDistance = 0.0;
        for (size_t r = 0; r < routes.size(); ++r) {
            routeDistance[r] = LocalSearchRvndImpl::customerRouteDistance(routes[r], inst);
            routeFitness[r] = decodedRouteFitness(routes[r], inst, *stations);
            routeInfeasible[r] = isBadFitness(routeFitness[r]) ? 1 : 0;
            totalFitness += routeFitness[r];
            totalDistance += routeDistance[r];
        }
    }

    bool isNeighbor(int a, int b) const {
        if (!granular) {
            return true;
        }
        if (a < 0 || b < 0 || a >= static_cast<int>(neighbor.size()) || b >= static_cast<int>(neighbor.size())) {
            return true;
        }
        return neighbor[a][b] != 0;
    }

    bool connectedByGranular(int customer, const vector<int> &route, int insertAt) const {
        if (!granular) {
            return true;
        }
        const Instance &inst = *instance;
        int prev = insertAt == 0 ? inst.getDepotNode() : route[insertAt - 1];
        int next = insertAt >= static_cast<int>(route.size()) ? inst.getDepotNode() : route[insertAt];
        return isNeighbor(customer, prev) || isNeighbor(customer, next) ||
               prev == inst.getDepotNode() || next == inst.getDepotNode();
    }
};

bool acceptIntra(SearchState &state, int routeIndex, const vector<int> &candidateRoute, double candidateDistance) {
    const Instance &instance = *state.instance;
    if (demandOf(candidateRoute, instance) > instance.getLoadCapacity() + EPS) {
        return false;
    }
    bool repairing = state.routeInfeasible[routeIndex] != 0;
    if (!repairing && candidateDistance > state.routeDistance[routeIndex] * kDistanceTolerance + 1e-6) {
        return false;
    }
    double candidateFitness = decodedRouteFitness(candidateRoute, instance, *state.stations);
    if (candidateFitness + 1e-9 < state.routeFitness[routeIndex]) {
        state.totalFitness += candidateFitness - state.routeFitness[routeIndex];
        state.totalDistance += candidateDistance - state.routeDistance[routeIndex];
        state.routes[routeIndex] = candidateRoute;
        state.routeFitness[routeIndex] = candidateFitness;
        state.routeDistance[routeIndex] = candidateDistance;
        state.routeInfeasible[routeIndex] = isBadFitness(candidateFitness) ? 1 : 0;
        return true;
    }
    return false;
}

bool acceptInter(SearchState &state, int r1, int r2,
                 const vector<int> &route1, const vector<int> &route2,
                 double dist1, double dist2) {
    const Instance &instance = *state.instance;
    if (demandOf(route1, instance) > instance.getLoadCapacity() + EPS ||
        demandOf(route2, instance) > instance.getLoadCapacity() + EPS) {
        return false;
    }
    bool repairing = state.routeInfeasible[r1] != 0 || state.routeInfeasible[r2] != 0;
    double currentPair = state.routeDistance[r1] + state.routeDistance[r2];
    double candidatePair = dist1 + dist2;
    if (!repairing && candidatePair > currentPair * kDistanceTolerance + 1e-6) {
        return false;
    }
    double fit1 = route1.empty() ? 0.0 : decodedRouteFitness(route1, instance, *state.stations);
    double fit2 = route2.empty() ? 0.0 : decodedRouteFitness(route2, instance, *state.stations);
    double candidateTotal = state.totalFitness - state.routeFitness[r1] - state.routeFitness[r2] + fit1 + fit2;
    if (candidateTotal + 1e-9 < state.totalFitness) {
        bool emptied = route1.empty() || route2.empty();
        if (emptied) {
            vector<vector<int>> nextRoutes = state.routes;
            nextRoutes[r1] = route1;
            nextRoutes[r2] = route2;
            removeEmpty(nextRoutes);
            if (FleetRule::exceedsCap(static_cast<int>(nextRoutes.size()), instance)) {
                return false;
            }
            state.routes.swap(nextRoutes);
            state.rebuild();
        } else {
            state.routes[r1] = route1;
            state.routes[r2] = route2;
            state.totalFitness = candidateTotal;
            state.totalDistance += candidatePair - currentPair;
            state.routeFitness[r1] = fit1;
            state.routeFitness[r2] = fit2;
            state.routeDistance[r1] = dist1;
            state.routeDistance[r2] = dist2;
            state.routeInfeasible[r1] = isBadFitness(fit1) ? 1 : 0;
            state.routeInfeasible[r2] = isBadFitness(fit2) ? 1 : 0;
        }
        return true;
    }
    return false;
}

double twoOptDistance(const vector<int> &route, int i, int j, double currentDistance, const Instance &instance) {
    int before = prevNode(route, i, instance);
    int after = nextNode(route, j, instance);
    double removed = instance.nodeDist(before, route[i]) + instance.nodeDist(route[j], after);
    double added = instance.nodeDist(before, route[j]) + instance.nodeDist(route[i], after);
    return currentDistance - removed + added;
}

double relocateDelta(const vector<int> &route, int from, int insertAt, const Instance &instance) {
    int customer = route[from];
    int prev = prevNode(route, from, instance);
    int next = nextNode(route, from, instance);
    double delta = instance.nodeDist(prev, next) - instance.nodeDist(prev, customer) - instance.nodeDist(customer, next);
    vector<int> remainder = route;
    remainder.erase(remainder.begin() + from);
    int target = insertAt > from ? insertAt - 1 : insertAt;
    int insPrev = target == 0 ? instance.getDepotNode() : remainder[target - 1];
    int insNext = target >= static_cast<int>(remainder.size()) ? instance.getDepotNode() : remainder[target];
    delta += instance.nodeDist(insPrev, customer) + instance.nodeDist(customer, insNext) - instance.nodeDist(insPrev, insNext);
    return delta;
}

bool decodedTwoOpt(SearchState &state) {
    const Instance &instance = *state.instance;
    for (int r = 0; r < static_cast<int>(state.routes.size()); ++r) {
        const int n = static_cast<int>(state.routes[r].size());
        for (int i = 0; i < n - 1; ++i) {
            for (int j = i + 1; j < n; ++j) {
                double distance = twoOptDistance(state.routes[r], i, j, state.routeDistance[r], instance);
                if (!state.routeInfeasible[r] &&
                    distance > state.routeDistance[r] * kDistanceTolerance + 1e-6) {
                    continue;
                }
                auto candidate = state.routes[r];
                reverse(candidate.begin() + i, candidate.begin() + j + 1);
                if (acceptIntra(state, r, candidate, distance)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool decodedOrOpt(SearchState &state) {
    const Instance &instance = *state.instance;
    for (int r = 0; r < static_cast<int>(state.routes.size()); ++r) {
        const int n = static_cast<int>(state.routes[r].size());
        for (int length = 1; length <= 3; ++length) {
            if (n <= length) {
                continue;
            }
            for (int start = 0; start + length <= n; ++start) {
                vector<int> segment(state.routes[r].begin() + start, state.routes[r].begin() + start + length);
                vector<int> remainder = state.routes[r];
                remainder.erase(remainder.begin() + start, remainder.begin() + start + length);
                for (int insertAt = 0; insertAt <= static_cast<int>(remainder.size()); ++insertAt) {
                    if (insertAt == start) {
                        continue;
                    }
                    for (int reversed = 0; reversed < 2; ++reversed) {
                        vector<int> moved = segment;
                        if (reversed) {
                            reverse(moved.begin(), moved.end());
                        }
                        vector<int> candidate = remainder;
                        candidate.insert(candidate.begin() + insertAt, moved.begin(), moved.end());
                        double distance = LocalSearchRvndImpl::customerRouteDistance(candidate, instance);
                        if (acceptIntra(state, r, candidate, distance)) {
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

bool decodedIntraSwap(SearchState &state) {
    const Instance &instance = *state.instance;
    for (int r = 0; r < static_cast<int>(state.routes.size()); ++r) {
        const int n = static_cast<int>(state.routes[r].size());
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                auto candidate = state.routes[r];
                swap(candidate[i], candidate[j]);
                double distance = LocalSearchRvndImpl::customerRouteDistance(candidate, instance);
                if (acceptIntra(state, r, candidate, distance)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool decodedIntraRelocate(SearchState &state) {
    const Instance &instance = *state.instance;
    for (int r = 0; r < static_cast<int>(state.routes.size()); ++r) {
        const int n = static_cast<int>(state.routes[r].size());
        for (int from = 0; from < n; ++from) {
            for (int insertAt = 0; insertAt < n; ++insertAt) {
                if (insertAt == from) {
                    continue;
                }
                double distance = state.routeDistance[r] + relocateDelta(state.routes[r], from, insertAt, instance);
                if (!state.routeInfeasible[r] &&
                    distance > state.routeDistance[r] * kDistanceTolerance + 1e-6) {
                    continue;
                }
                auto candidate = state.routes[r];
                int customer = candidate[from];
                candidate.erase(candidate.begin() + from);
                int target = insertAt > from ? insertAt - 1 : insertAt;
                candidate.insert(candidate.begin() + target, customer);
                if (acceptIntra(state, r, candidate, distance)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool decodedInterRelocate(SearchState &state) {
    const Instance &instance = *state.instance;
    const int routeCount = static_cast<int>(state.routes.size());
    for (int fromRoute = 0; fromRoute < routeCount; ++fromRoute) {
        for (int fromPos = 0; fromPos < static_cast<int>(state.routes[fromRoute].size()); ++fromPos) {
            int customer = state.routes[fromRoute][fromPos];
            for (int toRoute = 0; toRoute < routeCount; ++toRoute) {
                if (toRoute == fromRoute) {
                    continue;
                }
                if (demandOf(state.routes[toRoute], instance) + instance.getDemandDouble(customer) >
                    instance.getLoadCapacity() + EPS) {
                    continue;
                }
                for (int insertAt = 0; insertAt <= static_cast<int>(state.routes[toRoute].size()); ++insertAt) {
                    if (!state.connectedByGranular(customer, state.routes[toRoute], insertAt)) {
                        continue;
                    }
                    vector<int> left = state.routes[fromRoute];
                    vector<int> right = state.routes[toRoute];
                    left.erase(left.begin() + fromPos);
                    right.insert(right.begin() + insertAt, customer);
                    double distLeft = LocalSearchRvndImpl::customerRouteDistance(left, instance);
                    double distRight = LocalSearchRvndImpl::customerRouteDistance(right, instance);
                    if (acceptInter(state, fromRoute, toRoute, left, right, distLeft, distRight)) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool decodedInterSwap(SearchState &state) {
    const Instance &instance = *state.instance;
    const int routeCount = static_cast<int>(state.routes.size());
    for (int r1 = 0; r1 < routeCount; ++r1) {
        for (int r2 = r1 + 1; r2 < routeCount; ++r2) {
            for (int i = 0; i < static_cast<int>(state.routes[r1].size()); ++i) {
                for (int j = 0; j < static_cast<int>(state.routes[r2].size()); ++j) {
                    int a = state.routes[r1][i];
                    int b = state.routes[r2][j];
                    if (state.granular && !state.isNeighbor(a, b) &&
                        !state.isNeighbor(a, prevNode(state.routes[r2], j, instance)) &&
                        !state.isNeighbor(a, nextNode(state.routes[r2], j, instance)) &&
                        !state.isNeighbor(b, prevNode(state.routes[r1], i, instance)) &&
                        !state.isNeighbor(b, nextNode(state.routes[r1], i, instance))) {
                        continue;
                    }
                    double demand1 = demandOf(state.routes[r1], instance) - instance.getDemandDouble(a) +
                                     instance.getDemandDouble(b);
                    double demand2 = demandOf(state.routes[r2], instance) - instance.getDemandDouble(b) +
                                     instance.getDemandDouble(a);
                    if (demand1 > instance.getLoadCapacity() + EPS || demand2 > instance.getLoadCapacity() + EPS) {
                        continue;
                    }
                    vector<int> left = state.routes[r1];
                    vector<int> right = state.routes[r2];
                    swap(left[i], right[j]);
                    double distLeft = LocalSearchRvndImpl::customerRouteDistance(left, instance);
                    double distRight = LocalSearchRvndImpl::customerRouteDistance(right, instance);
                    if (acceptInter(state, r1, r2, left, right, distLeft, distRight)) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool decodedTwoOptStar(SearchState &state) {
    const Instance &instance = *state.instance;
    const int routeCount = static_cast<int>(state.routes.size());
    for (int r1 = 0; r1 < routeCount; ++r1) {
        for (int r2 = r1 + 1; r2 < routeCount; ++r2) {
            const int n1 = static_cast<int>(state.routes[r1].size());
            const int n2 = static_cast<int>(state.routes[r2].size());
            for (int i = 0; i <= n1; ++i) {
                for (int j = 0; j <= n2; ++j) {
                    if ((i == 0 && j == 0) || (i == n1 && j == n2)) {
                        continue;
                    }
                    int leftTail = i == 0 ? instance.getDepotNode() : state.routes[r1][i - 1];
                    int rightHead = j == n2 ? instance.getDepotNode() : state.routes[r2][j];
                    int rightTail = j == 0 ? instance.getDepotNode() : state.routes[r2][j - 1];
                    int leftHead = i == n1 ? instance.getDepotNode() : state.routes[r1][i];
                    if (state.granular &&
                        !state.isNeighbor(leftTail, rightHead) &&
                        !state.isNeighbor(rightTail, leftHead) &&
                        leftTail != instance.getDepotNode() && rightHead != instance.getDepotNode() &&
                        rightTail != instance.getDepotNode() && leftHead != instance.getDepotNode()) {
                        continue;
                    }
                    vector<int> newLeft(state.routes[r1].begin(), state.routes[r1].begin() + i);
                    newLeft.insert(newLeft.end(), state.routes[r2].begin() + j, state.routes[r2].end());
                    vector<int> newRight(state.routes[r2].begin(), state.routes[r2].begin() + j);
                    newRight.insert(newRight.end(), state.routes[r1].begin() + i, state.routes[r1].end());
                    if (demandOf(newLeft, instance) > instance.getLoadCapacity() + EPS ||
                        demandOf(newRight, instance) > instance.getLoadCapacity() + EPS) {
                        continue;
                    }
                    double distLeft = LocalSearchRvndImpl::customerRouteDistance(newLeft, instance);
                    double distRight = LocalSearchRvndImpl::customerRouteDistance(newRight, instance);
                    if (acceptInter(state, r1, r2, newLeft, newRight, distLeft, distRight)) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

}  // namespace

LocalSearchRvndImpl::LocalSearchRvndImpl(AbstractAddChargingStations *chargingStations)
        : chargingStations_(chargingStations) {}

void LocalSearchRvndImpl::setChargingStations(AbstractAddChargingStations *chargingStations) {
    chargingStations_ = chargingStations;
}

void LocalSearchRvndImpl::setGranularEnabled(bool enabled) {
    granularEnabled_ = enabled;
}

void LocalSearchRvndImpl::setGranularK(int granularK) {
    granularK_ = granularK;
}

vector<vector<int>> LocalSearchRvndImpl::customerRoutes(const Chromosome &chromosome, const Instance &instance) {
    vector<vector<int>> routes;
    for (const auto &route: chromosome.getRoutes()) {
        vector<int> customers;
        for (int node: route.getNodes()) {
            if (instance.isCustomer(node)) {
                customers.push_back(node);
            }
        }
        if (!customers.empty()) {
            routes.push_back(customers);
        }
    }
    return routes;
}

Chromosome LocalSearchRvndImpl::chromosomeFromCustomerRoutes(const vector<vector<int>> &routes) {
    return Chromosome(routes, ChromosomeOrigin::LocalSearchRvnd);
}

double LocalSearchRvndImpl::customerRouteDistance(const vector<int> &route, const Instance &instance) {
    if (route.empty()) {
        return 0.0;
    }
    double distance = instance.nodeDist(instance.getDepotNode(), route.front());
    for (size_t i = 1; i < route.size(); ++i) {
        distance += instance.nodeDist(route[i - 1], route[i]);
    }
    distance += instance.nodeDist(route.back(), instance.getDepotNode());
    return distance;
}

double LocalSearchRvndImpl::customerSolutionDistance(const vector<vector<int>> &routes, const Instance &instance) {
    double distance = 0.0;
    for (const auto &route: routes) {
        distance += customerRouteDistance(route, instance);
    }
    return distance;
}

bool LocalSearchRvndImpl::respectsCapacity(const vector<vector<int>> &routes, const Instance &instance) {
    for (const auto &route: routes) {
        if (demandOf(route, instance) > instance.getLoadCapacity() + EPS) {
            return false;
        }
    }
    return true;
}

double LocalSearchRvndImpl::decodeRouteFitness(const vector<int> &route, const Instance &instance,
                                               AbstractAddChargingStations &chargingStations) {
    return decodedRouteFitness(route, instance, chargingStations);
}

double LocalSearchRvndImpl::fullDecodedFitness(const vector<vector<int>> &routes, const Instance &instance,
                                               AbstractAddChargingStations &chargingStations) {
    return decodedFitness(routes, instance, chargingStations);
}

double LocalSearchRvndImpl::incrementalDecodedFitness(const vector<vector<int>> &routes, const Instance &instance,
                                                      AbstractAddChargingStations &chargingStations) {
    double fitness = 0.0;
    for (const auto &route: routes) {
        fitness += decodedRouteFitness(route, instance, chargingStations);
    }
    return fitness;
}

int LocalSearchRvndImpl::defaultGranularK(const Instance &instance) {
    const int n = instance.getCustomerSize();
    if (n <= 60) {
        return n;
    }
    return min(40, max(25, n / 8));
}

vector<vector<int>> LocalSearchRvndImpl::buildGranularNeighbors(const Instance &instance, int granularK) {
    const int nodeCount = instance.getNumberOfNodes();
    vector<vector<int>> neighbors(nodeCount);
    vector<int> customers = instance.getCustomersVector();
    int depot = instance.getDepotNode();
    int k = max(1, granularK);
    for (int node = 0; node < nodeCount; ++node) {
        if (!instance.isCustomer(node) && node != depot) {
            continue;
        }
        vector<pair<double, int>> ranked;
        ranked.reserve(customers.size());
        for (int customer: customers) {
            if (customer == node) {
                continue;
            }
            ranked.emplace_back(instance.nodeDist(node, customer), customer);
        }
        sort(ranked.begin(), ranked.end());
        int take = min(k, static_cast<int>(ranked.size()));
        neighbors[node].reserve(take + 1);
        neighbors[node].push_back(depot);
        for (int i = 0; i < take; ++i) {
            neighbors[node].push_back(ranked[i].second);
        }
    }
    return neighbors;
}

bool LocalSearchRvndImpl::intraTwoOpt(vector<vector<int>> &routes, const Instance &instance) {
    for (auto &route: routes) {
        const int n = static_cast<int>(route.size());
        if (n < 3) {
            continue;
        }
        double current = customerRouteDistance(route, instance);
        for (int i = 0; i < n - 1; ++i) {
            for (int j = i + 1; j < n; ++j) {
                reverse(route.begin() + i, route.begin() + j + 1);
                double candidate = customerRouteDistance(route, instance);
                if (candidate + 1e-9 < current) {
                    return true;
                }
                reverse(route.begin() + i, route.begin() + j + 1);
            }
        }
    }
    return false;
}

bool LocalSearchRvndImpl::orOpt(vector<vector<int>> &routes, const Instance &instance) {
    for (auto &route: routes) {
        const int n = static_cast<int>(route.size());
        for (int length = 1; length <= 3; ++length) {
            if (n <= length) {
                continue;
            }
            double current = customerRouteDistance(route, instance);
            for (int start = 0; start + length <= n; ++start) {
                vector<int> segment(route.begin() + start, route.begin() + start + length);
                vector<int> remainder = route;
                remainder.erase(remainder.begin() + start, remainder.begin() + start + length);
                for (int insertAt = 0; insertAt <= static_cast<int>(remainder.size()); ++insertAt) {
                    if (insertAt == start) {
                        continue;
                    }
                    vector<int> candidate = remainder;
                    candidate.insert(candidate.begin() + insertAt, segment.begin(), segment.end());
                    if (customerRouteDistance(candidate, instance) + 1e-9 < current) {
                        route.swap(candidate);
                        return true;
                    }
                    reverse(segment.begin(), segment.end());
                    candidate = remainder;
                    candidate.insert(candidate.begin() + insertAt, segment.begin(), segment.end());
                    reverse(segment.begin(), segment.end());
                    if (customerRouteDistance(candidate, instance) + 1e-9 < current) {
                        route.swap(candidate);
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool LocalSearchRvndImpl::intraSwap(vector<vector<int>> &routes, const Instance &instance) {
    for (auto &route: routes) {
        const int n = static_cast<int>(route.size());
        double current = customerRouteDistance(route, instance);
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                swap(route[i], route[j]);
                if (customerRouteDistance(route, instance) + 1e-9 < current) {
                    return true;
                }
                swap(route[i], route[j]);
            }
        }
    }
    return false;
}

bool LocalSearchRvndImpl::intraRelocate(vector<vector<int>> &routes, const Instance &instance) {
    for (auto &route: routes) {
        const int n = static_cast<int>(route.size());
        if (n < 2) {
            continue;
        }
        double current = customerRouteDistance(route, instance);
        for (int from = 0; from < n; ++from) {
            int customer = route[from];
            vector<int> remainder = route;
            remainder.erase(remainder.begin() + from);
            for (int insertAt = 0; insertAt <= static_cast<int>(remainder.size()); ++insertAt) {
                if (insertAt == from) {
                    continue;
                }
                vector<int> candidate = remainder;
                candidate.insert(candidate.begin() + insertAt, customer);
                if (customerRouteDistance(candidate, instance) + 1e-9 < current) {
                    route.swap(candidate);
                    return true;
                }
            }
        }
    }
    return false;
}

bool LocalSearchRvndImpl::interRelocate(vector<vector<int>> &routes, const Instance &instance) {
    const int routeCount = static_cast<int>(routes.size());
    if (routeCount < 2) {
        return false;
    }
    double current = customerSolutionDistance(routes, instance);
    for (int fromRoute = 0; fromRoute < routeCount; ++fromRoute) {
        for (int fromPos = 0; fromPos < static_cast<int>(routes[fromRoute].size()); ++fromPos) {
            int customer = routes[fromRoute][fromPos];
            for (int toRoute = 0; toRoute < routeCount; ++toRoute) {
                if (toRoute == fromRoute) {
                    continue;
                }
                if (demandOf(routes[toRoute], instance) + instance.getDemandDouble(customer) >
                    instance.getLoadCapacity() + EPS) {
                    continue;
                }
                for (int insertAt = 0; insertAt <= static_cast<int>(routes[toRoute].size()); ++insertAt) {
                    auto candidate = routes;
                    candidate[fromRoute].erase(candidate[fromRoute].begin() + fromPos);
                    candidate[toRoute].insert(candidate[toRoute].begin() + insertAt, customer);
                    removeEmpty(candidate);
                    if (customerSolutionDistance(candidate, instance) + 1e-9 < current) {
                        routes.swap(candidate);
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool LocalSearchRvndImpl::interSwap(vector<vector<int>> &routes, const Instance &instance) {
    const int routeCount = static_cast<int>(routes.size());
    if (routeCount < 2) {
        return false;
    }
    double current = customerSolutionDistance(routes, instance);
    for (int r1 = 0; r1 < routeCount; ++r1) {
        for (int r2 = r1 + 1; r2 < routeCount; ++r2) {
            for (int i = 0; i < static_cast<int>(routes[r1].size()); ++i) {
                for (int j = 0; j < static_cast<int>(routes[r2].size()); ++j) {
                    int a = routes[r1][i];
                    int b = routes[r2][j];
                    double demand1 = demandOf(routes[r1], instance) - instance.getDemandDouble(a) +
                                     instance.getDemandDouble(b);
                    double demand2 = demandOf(routes[r2], instance) - instance.getDemandDouble(b) +
                                     instance.getDemandDouble(a);
                    if (demand1 > instance.getLoadCapacity() + EPS || demand2 > instance.getLoadCapacity() + EPS) {
                        continue;
                    }
                    swap(routes[r1][i], routes[r2][j]);
                    if (customerSolutionDistance(routes, instance) + 1e-9 < current) {
                        return true;
                    }
                    swap(routes[r1][i], routes[r2][j]);
                }
            }
        }
    }
    return false;
}

bool LocalSearchRvndImpl::twoOptStar(vector<vector<int>> &routes, const Instance &instance) {
    const int routeCount = static_cast<int>(routes.size());
    if (routeCount < 2) {
        return false;
    }
    double current = customerSolutionDistance(routes, instance);
    for (int r1 = 0; r1 < routeCount; ++r1) {
        for (int r2 = r1 + 1; r2 < routeCount; ++r2) {
            const int n1 = static_cast<int>(routes[r1].size());
            const int n2 = static_cast<int>(routes[r2].size());
            for (int i = 0; i <= n1; ++i) {
                for (int j = 0; j <= n2; ++j) {
                    if ((i == 0 && j == 0) || (i == n1 && j == n2)) {
                        continue;
                    }
                    vector<int> left = routes[r1];
                    vector<int> right = routes[r2];
                    vector<int> newLeft(left.begin(), left.begin() + i);
                    newLeft.insert(newLeft.end(), right.begin() + j, right.end());
                    vector<int> newRight(right.begin(), right.begin() + j);
                    newRight.insert(newRight.end(), left.begin() + i, left.end());
                    if (demandOf(newLeft, instance) > instance.getLoadCapacity() + EPS ||
                        demandOf(newRight, instance) > instance.getLoadCapacity() + EPS) {
                        continue;
                    }
                    auto candidate = routes;
                    candidate[r1] = newLeft;
                    candidate[r2] = newRight;
                    removeEmpty(candidate);
                    if (customerSolutionDistance(candidate, instance) + 1e-9 < current) {
                        routes.swap(candidate);
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

void LocalSearchRvndImpl::execute(Chromosome &chromosome, const Instance &instance) {
    AddChargingStationsGreedyAndEvaluate defaultStations;
    AbstractAddChargingStations &stations = chargingStations_ ? *chargingStations_ : defaultStations;

    auto routes = customerRoutes(chromosome, instance);
    if (routes.empty()) {
        return;
    }

    chromosome.removeChargingStations(instance);
    stations.execute(chromosome, instance);

    SearchState state;
    state.routes = routes;
    state.instance = &instance;
    state.stations = &stations;
    int granularK = granularK_ > 0 ? granularK_ : defaultGranularK(instance);
    state.granular = granularEnabled_ && instance.getCustomerSize() > 60 && granularK < instance.getCustomerSize();
    if (state.granular) {
        if (cachedGranularNodes_ != instance.getNumberOfNodes() || cachedGranularK_ != granularK) {
            auto lists = buildGranularNeighbors(instance, granularK);
            cachedNeighbor_.assign(instance.getNumberOfNodes(), vector<char>(instance.getNumberOfNodes(), 0));
            for (int node = 0; node < instance.getNumberOfNodes(); ++node) {
                for (int neighbor: lists[node]) {
                    if (neighbor >= 0 && neighbor < instance.getNumberOfNodes()) {
                        cachedNeighbor_[node][neighbor] = 1;
                        cachedNeighbor_[neighbor][node] = 1;
                    }
                }
            }
            cachedGranularNodes_ = instance.getNumberOfNodes();
            cachedGranularK_ = granularK;
        }
        state.neighbor = cachedNeighbor_;
    }
    state.rebuild();
    auto bestRoutes = state.routes;
    double bestFitness = state.totalFitness;

    enum Neighborhood {
        TwoOpt = 0,
        OrOpt,
        IntraSwap,
        IntraRelocate,
        InterRelocate,
        InterSwap,
        TwoOptStar,
        NeighborhoodCount
    };

    vector<int> active(NeighborhoodCount);
    iota(active.begin(), active.end(), 0);
    shuffle(active.begin(), active.end(), Utils::generator);

    const int customerCount = instance.getCustomerSize();
    const int maxPasses = customerCount > 200 ? 16 : customerCount > 80 ? 22 : 36;
    int passes = 0;

    auto applyNeighborhood = [&](int neighborhood) {
        switch (neighborhood) {
            case TwoOpt:
                return decodedTwoOpt(state);
            case OrOpt:
                return decodedOrOpt(state);
            case IntraSwap:
                return decodedIntraSwap(state);
            case IntraRelocate:
                return decodedIntraRelocate(state);
            case InterRelocate:
                return decodedInterRelocate(state);
            case InterSwap:
                return decodedInterSwap(state);
            case TwoOptStar:
                return decodedTwoOptStar(state);
            default:
                return false;
        }
    };

    while (!active.empty() && passes++ < maxPasses) {
        if (EvaluationBudget::exhausted()) {
            break;
        }
        int neighborhood = active.front();
        if (applyNeighborhood(neighborhood)) {
            bestRoutes = state.routes;
            bestFitness = state.totalFitness;
            active.resize(NeighborhoodCount);
            iota(active.begin(), active.end(), 0);
            shuffle(active.begin(), active.end(), Utils::generator);
        } else {
            active.erase(active.begin());
        }
    }

    Chromosome improved = chromosomeFromCustomerRoutes(bestRoutes);
    stations.execute(improved, instance);
    stations.execute(chromosome, instance);
    if (improved.getFitnessAndViolations(instance) <= chromosome.getFitnessAndViolations(instance) + 1e-9 ||
        isBadFitness(chromosome.getFitnessAndViolations(instance))) {
        chromosome = improved;
        chromosome.setOrigin(ChromosomeOrigin::LocalSearchRvnd);
    }
    (void) bestFitness;
}
