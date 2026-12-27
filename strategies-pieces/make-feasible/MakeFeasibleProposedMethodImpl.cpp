#include "MakeFeasibleProposedMethodImpl.h"

#include "../../commons/Constants.h"
#include "../../commons/FleetPacker.h"
#include "../../commons/FleetRule.h"
#include "../../commons/OptimalSplit.h"

#include <algorithm>
#include <limits>
#include <numeric>

using namespace std;

namespace {

vector<int> customersOf(const Route &route, const Instance &instance) {
    vector<int> customers;
    for (int node: route.getNodes()) {
        if (instance.isCustomer(node)) {
            customers.push_back(node);
        }
    }
    return customers;
}

double routeDemand(const vector<int> &customers, const Instance &instance) {
    double demand = 0.0;
    for (int customer: customers) {
        demand += instance.getDemandDouble(customer);
    }
    return demand;
}

vector<vector<int>> splitByCapacity(const vector<int> &customers, const Instance &instance) {
    vector<vector<int>> routes;
    vector<int> current;
    double load = 0.0;
    for (int customer: customers) {
        double demand = instance.getDemandDouble(customer);
        if (!current.empty() && load + demand > instance.getLoadCapacity() + EPS) {
            routes.push_back(current);
            current.clear();
            load = 0.0;
        }
        current.push_back(customer);
        load += demand;
    }
    if (!current.empty()) {
        routes.push_back(current);
    }
    return routes;
}

double mergeCost(const vector<int> &left, const vector<int> &right, const Instance &instance) {
    if (left.empty() || right.empty()) {
        return 0.0;
    }
    int depot = instance.getDepotNode();
    double separate = instance.nodeDist(left.back(), depot) + instance.nodeDist(depot, right.front());
    double joined = instance.nodeDist(left.back(), right.front());
    return joined - separate;
}

bool tryMergeOnce(vector<vector<int>> &routes, const Instance &instance) {
    int bestI = -1;
    int bestJ = -1;
    bool bestReversed = false;
    double bestCost = numeric_limits<double>::infinity();

    for (int i = 0; i < static_cast<int>(routes.size()); ++i) {
        for (int j = i + 1; j < static_cast<int>(routes.size()); ++j) {
            if (routeDemand(routes[i], instance) + routeDemand(routes[j], instance) >
                instance.getLoadCapacity() + EPS) {
                continue;
            }
            vector<int> reversedJ = routes[j];
            reverse(reversedJ.begin(), reversedJ.end());
            double costIJ = mergeCost(routes[i], routes[j], instance);
            double costJI = mergeCost(routes[j], routes[i], instance);
            double costIRev = mergeCost(routes[i], reversedJ, instance);
            if (costIJ < bestCost) {
                bestCost = costIJ;
                bestI = i;
                bestJ = j;
                bestReversed = false;
            }
            if (costJI < bestCost) {
                bestCost = costJI;
                bestI = j;
                bestJ = i;
                bestReversed = false;
            }
            if (costIRev < bestCost) {
                bestCost = costIRev;
                bestI = i;
                bestJ = j;
                bestReversed = true;
            }
        }
    }

    if (bestI < 0) {
        return false;
    }
    vector<int> donor = routes[bestJ];
    if (bestReversed) {
        reverse(donor.begin(), donor.end());
    }
    routes[bestI].insert(routes[bestI].end(), donor.begin(), donor.end());
    routes.erase(routes.begin() + bestJ);
    return true;
}

double customerRouteDistance(const vector<int> &route, const Instance &instance) {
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

void twoOptRoute(vector<int> &route, const Instance &instance) {
    const int n = static_cast<int>(route.size());
    if (n < 3) {
        return;
    }
    bool improved = true;
    int guard = 0;
    while (improved && guard++ < 30) {
        improved = false;
        double current = customerRouteDistance(route, instance);
        for (int i = 0; i < n - 1 && !improved; ++i) {
            for (int j = i + 1; j < n; ++j) {
                reverse(route.begin() + i, route.begin() + j + 1);
                double candidate = customerRouteDistance(route, instance);
                if (candidate + 1e-9 < current) {
                    improved = true;
                    break;
                }
                reverse(route.begin() + i, route.begin() + j + 1);
            }
        }
    }
}

vector<int> nearestNeighborOrder(vector<int> customers, const Instance &instance) {
    vector<int> ordered;
    int current = instance.getDepotNode();
    while (!customers.empty()) {
        int bestIdx = 0;
        double bestDist = instance.nodeDist(current, customers[0]);
        for (int i = 1; i < static_cast<int>(customers.size()); ++i) {
            double dist = instance.nodeDist(current, customers[i]);
            if (dist < bestDist) {
                bestDist = dist;
                bestIdx = i;
            }
        }
        current = customers[bestIdx];
        ordered.push_back(current);
        customers.erase(customers.begin() + bestIdx);
    }
    return ordered;
}

bool packIntoFleet(vector<vector<int>> &routes, const Instance &instance) {
    vector<int> customers;
    for (const auto &route: routes) {
        customers.insert(customers.end(), route.begin(), route.end());
    }
    sort(customers.begin(), customers.end(), [&](int a, int b) {
        return instance.getDemandDouble(a) > instance.getDemandDouble(b);
    });

    vector<vector<int>> bins(instance.getFleetSize());
    vector<double> loads(instance.getFleetSize(), 0.0);
    for (int customer: customers) {
        int bestBin = -1;
        double bestResidual = numeric_limits<double>::infinity();
        double demand = instance.getDemandDouble(customer);
        for (int b = 0; b < instance.getFleetSize(); ++b) {
            double residual = instance.getLoadCapacity() - loads[b] - demand;
            if (residual + EPS >= 0 && residual < bestResidual) {
                bestResidual = residual;
                bestBin = b;
            }
        }
        if (bestBin < 0) {
            return false;
        }
        bins[bestBin].push_back(customer);
        loads[bestBin] += demand;
    }

    routes.clear();
    for (auto &bin: bins) {
        if (!bin.empty()) {
            auto ordered = nearestNeighborOrder(bin, instance);
            twoOptRoute(ordered, instance);
            routes.push_back(std::move(ordered));
        }
    }
    return static_cast<int>(routes.size()) <= instance.getFleetSize();
}

bool relocateToReduceFleet(vector<vector<int>> &routes, const Instance &instance) {
    int smallest = 0;
    for (int i = 1; i < static_cast<int>(routes.size()); ++i) {
        if (routes[i].size() < routes[smallest].size()) {
            smallest = i;
        }
    }
    vector<int> leftover = routes[smallest];
    vector<vector<int>> others = routes;
    others.erase(others.begin() + smallest);

    for (int customer: leftover) {
        int bestRoute = -1;
        int bestPos = -1;
        double bestDelta = numeric_limits<double>::infinity();
        for (int r = 0; r < static_cast<int>(others.size()); ++r) {
            if (routeDemand(others[r], instance) + instance.getDemandDouble(customer) >
                instance.getLoadCapacity() + EPS) {
                continue;
            }
            for (int pos = 0; pos <= static_cast<int>(others[r].size()); ++pos) {
                int prev = pos == 0 ? instance.getDepotNode() : others[r][pos - 1];
                int next = pos == static_cast<int>(others[r].size()) ? instance.getDepotNode() : others[r][pos];
                double delta = instance.nodeDist(prev, customer) + instance.nodeDist(customer, next) -
                               instance.nodeDist(prev, next);
                if (delta < bestDelta) {
                    bestDelta = delta;
                    bestRoute = r;
                    bestPos = pos;
                }
            }
        }
        if (bestRoute < 0) {
            return false;
        }
        others[bestRoute].insert(others[bestRoute].begin() + bestPos, customer);
    }
    routes.swap(others);
    return true;
}

}  // namespace

void MakeFeasibleProposedMethodImpl::execute(Chromosome &chromosome, const Instance &instance) {
    chromosome.removeChargingStations(instance);

    vector<vector<int>> routes;
    for (const auto &route: chromosome.getRoutes()) {
        auto customers = customersOf(route, instance);
        if (customers.empty()) {
            continue;
        }
        if (routeDemand(customers, instance) > instance.getLoadCapacity() + EPS) {
            auto pieces = splitByCapacity(customers, instance);
            routes.insert(routes.end(), pieces.begin(), pieces.end());
        } else {
            routes.push_back(customers);
        }
    }

    const int fleetSize = instance.getFleetSize();
    if (FleetRule::isCap()) {
        int guard = 0;
        while (static_cast<int>(routes.size()) > fleetSize && guard++ < 64) {
            if (tryMergeOnce(routes, instance)) {
                continue;
            }
            if (relocateToReduceFleet(routes, instance)) {
                continue;
            }
            break;
        }

        if (static_cast<int>(routes.size()) > fleetSize) {
            vector<int> customers;
            for (const auto &route: routes) {
                customers.insert(customers.end(), route.begin(), route.end());
            }
            vector<vector<int>> packed;
            if (FleetPacker::packCustomers(customers, instance, packed)) {
                for (auto &route: packed) {
                    route = nearestNeighborOrder(route, instance);
                    twoOptRoute(route, instance);
                }
                routes.swap(packed);
            }
        }

        if (static_cast<int>(routes.size()) > fleetSize) {
            packIntoFleet(routes, instance);
        }

        const long long splitStates = static_cast<long long>(instance.getCustomerSize()) *
                                      static_cast<long long>(max(1, fleetSize)) *
                                      static_cast<long long>(max(1, static_cast<int>(instance.getLoadCapacity()) + 1));
        if (static_cast<int>(routes.size()) > fleetSize && splitStates <= 2000000LL) {
            vector<int> giant;
            for (const auto &route: routes) {
                giant.insert(giant.end(), route.begin(), route.end());
            }
            auto packed = OptimalSplit::optimalSplitProcedureWithFleetConsideration(giant, instance);
            if (static_cast<int>(packed.size()) <= fleetSize) {
                routes = packed;
            }
        }
    } else {
        FleetRule::ensureMinimumRoutes(routes, instance);
    }

    chromosome = Chromosome(routes, ChromosomeOrigin::MakeFeasible);
}

MakeFeasibleProposedMethodImpl::MakeFeasibleProposedMethodImpl() = default;
