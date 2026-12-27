#include "ConstructiveInitialization.h"

#include "../../commons/Constants.h"
#include "../../commons/Utils.h"
#include "../make-feasible/MakeFeasibleProposedMethodImpl.h"
#include "../add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <utility>

using namespace std;

namespace {

double demandOf(const vector<int> &route, const Instance &instance) {
    double demand = 0.0;
    for (int customer: route) {
        demand += instance.getDemandDouble(customer);
    }
    return demand;
}

double routeDistance(const vector<int> &route, const Instance &instance) {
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

void twoOptImprove(vector<int> &route, const Instance &instance) {
    const int n = static_cast<int>(route.size());
    if (n < 3) {
        return;
    }
    bool improved = true;
    int guard = 0;
    while (improved && guard++ < 40) {
        improved = false;
        double current = routeDistance(route, instance);
        for (int i = 0; i < n - 1 && !improved; ++i) {
            for (int j = i + 1; j < n; ++j) {
                reverse(route.begin() + i, route.begin() + j + 1);
                double candidate = routeDistance(route, instance);
                if (candidate + 1e-9 < current) {
                    improved = true;
                    break;
                }
                reverse(route.begin() + i, route.begin() + j + 1);
            }
        }
    }
}

void improveRoutes(vector<vector<int>> &routes, const Instance &instance) {
    for (auto &route: routes) {
        twoOptImprove(route, instance);
    }
}

Chromosome finish(vector<vector<int>> routes, ChromosomeOrigin origin, const Instance &instance) {
    improveRoutes(routes, instance);
    Chromosome chromosome(routes, origin);
    ConstructiveInitialization::repairAndDecode(chromosome, instance);
    return chromosome;
}

struct Saving {
    int i;
    int j;
    double value;
};

}  // namespace

void ConstructiveInitialization::repairAndDecode(Chromosome &chromosome, const Instance &instance) {
    MakeFeasibleProposedMethodImpl repair;
    repair.execute(chromosome, instance);
    AddChargingStationsGreedyAndEvaluate greedy;
    greedy.execute(chromosome, instance);
}

vector<vector<int>> ConstructiveInitialization::clarkeWrightRoutes(const Instance &instance, bool randomized) {
    vector<int> customers = instance.getCustomersVector();
    const int depot = instance.getDepotNode();
    const int n = static_cast<int>(customers.size());

    vector<vector<int>> routes(n);
    vector<double> loads(n, 0.0);
    vector<int> routeOf(instance.getNumberOfNodes(), -1);
    for (int idx = 0; idx < n; ++idx) {
        int customer = customers[idx];
        routes[idx] = {customer};
        loads[idx] = instance.getDemandDouble(customer);
        routeOf[customer] = idx;
    }

    vector<Saving> savings;
    savings.reserve(static_cast<size_t>(n) * static_cast<size_t>(n - 1) / 2);
    for (int a = 0; a < n; ++a) {
        for (int b = a + 1; b < n; ++b) {
            int i = customers[a];
            int j = customers[b];
            double value = instance.nodeDist(depot, i) + instance.nodeDist(depot, j) - instance.nodeDist(i, j);
            savings.push_back({i, j, value});
        }
    }
    sort(savings.begin(), savings.end(), [](const Saving &left, const Saving &right) {
        if (fabs(left.value - right.value) > 1e-12) {
            return left.value > right.value;
        }
        if (left.i != right.i) {
            return left.i < right.i;
        }
        return left.j < right.j;
    });

    if (randomized && savings.size() > 1) {
        const int window = min(8, static_cast<int>(savings.size()));
        for (int start = 0; start < static_cast<int>(savings.size()); start += window) {
            int end = min(start + window, static_cast<int>(savings.size()));
            shuffle(savings.begin() + start, savings.begin() + end, Utils::generator);
        }
    }

    auto isEndpoint = [](const vector<int> &route, int customer) {
        return !route.empty() && (route.front() == customer || route.back() == customer);
    };

    for (const auto &saving: savings) {
        if (randomized && Utils::generateRandomNumberReal(0.0, 1.0) < 0.08) {
            continue;
        }
        int routeI = routeOf[saving.i];
        int routeJ = routeOf[saving.j];
        if (routeI < 0 || routeJ < 0 || routeI == routeJ) {
            continue;
        }
        if (!isEndpoint(routes[routeI], saving.i) || !isEndpoint(routes[routeJ], saving.j)) {
            continue;
        }
        if (loads[routeI] + loads[routeJ] > instance.getLoadCapacity() + EPS) {
            continue;
        }

        vector<int> left = routes[routeI];
        vector<int> right = routes[routeJ];
        if (left.front() == saving.i) {
            reverse(left.begin(), left.end());
        }
        if (right.back() == saving.j) {
            reverse(right.begin(), right.end());
        }
        if (left.back() != saving.i || right.front() != saving.j) {
            continue;
        }

        left.insert(left.end(), right.begin(), right.end());
        routes[routeI] = left;
        loads[routeI] += loads[routeJ];
        for (int customer: right) {
            routeOf[customer] = routeI;
        }
        routes[routeJ].clear();
        loads[routeJ] = 0.0;
    }

    vector<vector<int>> packed;
    for (auto &route: routes) {
        if (!route.empty()) {
            packed.push_back(route);
        }
    }
    return packed;
}

vector<vector<int>> ConstructiveInitialization::nearestNeighborRoutes(const Instance &instance, bool randomized) {
    vector<int> unvisited = instance.getCustomersVector();
    vector<vector<int>> routes;
    const int depot = instance.getDepotNode();

    while (!unvisited.empty()) {
        vector<int> route;
        double load = 0.0;
        int current = depot;
        while (true) {
            vector<pair<double, int>> candidates;
            for (int customer: unvisited) {
                if (load + instance.getDemandDouble(customer) <= instance.getLoadCapacity() + EPS) {
                    candidates.emplace_back(instance.nodeDist(current, customer), customer);
                }
            }
            if (candidates.empty()) {
                break;
            }
            sort(candidates.begin(), candidates.end());
            int pick = 0;
            if (randomized && candidates.size() > 1) {
                int limit = min(3, static_cast<int>(candidates.size()));
                pick = Utils::generateRandomNumber(0, limit - 1);
            }
            int chosen = candidates[pick].second;
            route.push_back(chosen);
            load += instance.getDemandDouble(chosen);
            current = chosen;
            unvisited.erase(remove(unvisited.begin(), unvisited.end(), chosen), unvisited.end());
        }
        if (route.empty()) {
            // Remaining customers cannot start a feasible route; dump them for repair.
            routes.push_back(unvisited);
            break;
        }
        routes.push_back(route);
    }
    return routes;
}

vector<vector<int>> ConstructiveInitialization::sweepRoutes(const Instance &instance, bool randomized) {
    Coord depot = instance.getCoordNode(instance.getDepotNode());
    vector<pair<double, int>> ordered;
    for (int customer: instance.getCustomersVector()) {
        ordered.emplace_back(instance.getAngleFromCustomer(depot, customer), customer);
    }
    sort(ordered.begin(), ordered.end());

    if (randomized && !ordered.empty()) {
        int offset = Utils::generateRandomNumber(0, static_cast<int>(ordered.size()) - 1);
        rotate(ordered.begin(), ordered.begin() + offset, ordered.end());
        if (Utils::generateRandomNumber(0, 1) == 1) {
            reverse(ordered.begin(), ordered.end());
        }
    }

    vector<vector<int>> routes;
    vector<int> current;
    double load = 0.0;
    for (const auto &entry: ordered) {
        int customer = entry.second;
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

Chromosome ConstructiveInitialization::clarkeWright(const Instance &instance, bool randomized) {
    return finish(clarkeWrightRoutes(instance, randomized), ChromosomeOrigin::ClarkeWrightClustering, instance);
}

Chromosome ConstructiveInitialization::nearestNeighbor(const Instance &instance, bool randomized) {
    return finish(nearestNeighborRoutes(instance, randomized),
                  ChromosomeOrigin::RandomizedNearestNeighborClustering, instance);
}

Chromosome ConstructiveInitialization::sweep(const Instance &instance, bool randomized) {
    return finish(sweepRoutes(instance, randomized), ChromosomeOrigin::SweepClustering, instance);
}

ConstructiveInitialization::Heuristic ConstructiveInitialization::heuristicForIndex(int index) {
    switch (index % 3) {
        case 0:
            return Heuristic::ClarkeWright;
        case 1:
            return Heuristic::NearestNeighbor;
        default:
            return Heuristic::Sweep;
    }
}

Chromosome ConstructiveInitialization::build(Heuristic heuristic, const Instance &instance, bool randomized) {
    switch (heuristic) {
        case Heuristic::ClarkeWright:
            return clarkeWright(instance, randomized);
        case Heuristic::NearestNeighbor:
            return nearestNeighbor(instance, randomized);
        case Heuristic::Sweep:
        default:
            return sweep(instance, randomized);
    }
}

Chromosome ConstructiveInitialization::randomHeuristic(const Instance &instance) {
    int choice = Utils::generateRandomNumber(0, 2);
    return build(heuristicForIndex(choice), instance, true);
}
