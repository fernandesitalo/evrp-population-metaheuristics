#include "FleetPacker.h"

#include "Constants.h"
#include "FleetRule.h"

#include <algorithm>
#include <functional>
#include <map>
#include <numeric>
#include <unordered_map>
#include <utility>

using namespace std;

namespace {

int demandOf(int customer, const Instance &instance) {
    return instance.getDemand(customer);
}

double routeDemand(const vector<int> &route, const Instance &instance) {
    double demand = 0.0;
    for (int customer: route) {
        demand += instance.getDemandDouble(customer);
    }
    return demand;
}

bool bestFitDecreasing(vector<int> customers, const Instance &instance, vector<vector<int>> &routes) {
    const double capacity = instance.getLoadCapacity();
    const int fleet = instance.getFleetSize();
    sort(customers.begin(), customers.end(), [&](int a, int b) {
        int da = demandOf(a, instance);
        int db = demandOf(b, instance);
        if (da != db) {
            return da > db;
        }
        return a < b;
    });

    vector<vector<int>> bins;
    vector<double> loads;
    for (int customer: customers) {
        double demand = instance.getDemandDouble(customer);
        int best = -1;
        double bestResidual = capacity + 1.0;
        for (int i = 0; i < static_cast<int>(bins.size()); ++i) {
            double residual = capacity - loads[i] - demand;
            if (residual + EPS >= 0.0 && residual < bestResidual) {
                bestResidual = residual;
                best = i;
            }
        }
        if (best < 0) {
            if (static_cast<int>(bins.size()) >= fleet) {
                return false;
            }
            bins.push_back({customer});
            loads.push_back(demand);
        } else {
            bins[best].push_back(customer);
            loads[best] += demand;
        }
    }
    routes.swap(bins);
    return static_cast<int>(routes.size()) <= fleet;
}

struct SearchBudget {
    int nodes = 0;
    int limit = 250000;
    bool exhausted() const { return nodes >= limit; }
};

bool binCompletionSearch(vector<int> customers, const Instance &instance,
                         vector<vector<int>> &routes, int maxPatterns, int nodeLimit) {
    const int capacity = static_cast<int>(instance.getLoadCapacity());
    const int fleet = instance.getFleetSize();
    sort(customers.begin(), customers.end(), [&](int a, int b) {
        int da = demandOf(a, instance);
        int db = demandOf(b, instance);
        if (da != db) {
            return da > db;
        }
        return a < b;
    });

    SearchBudget budget;
    budget.limit = nodeLimit;
    vector<vector<int>> built;

    auto completions = [&](const vector<int> &remaining) {
        vector<pair<int, vector<int>>> patterns;
        vector<int> chosen{0};
        const int n = static_cast<int>(remaining.size());
        const int patternCap = max(8, maxPatterns * 30);

        function<void(int, int)> dfs = [&](int start, int load) {
            if (static_cast<int>(patterns.size()) >= patternCap) {
                return;
            }
            patterns.push_back({load, chosen});
            if (load == capacity) {
                return;
            }
            for (int j = start; j < n; ++j) {
                int demand = demandOf(remaining[j], instance);
                if (load + demand > capacity) {
                    continue;
                }
                if (j > start && demandOf(remaining[j], instance) == demandOf(remaining[j - 1], instance)) {
                    bool prevChosen = find(chosen.begin(), chosen.end(), j - 1) != chosen.end();
                    if (!prevChosen) {
                        continue;
                    }
                }
                chosen.push_back(j);
                dfs(j + 1, load + demand);
                chosen.pop_back();
            }
        };
        dfs(1, demandOf(remaining[0], instance));

        sort(patterns.begin(), patterns.end(), [](const auto &left, const auto &right) {
            if (left.first != right.first) {
                return left.first > right.first;
            }
            return left.second < right.second;
        });
        patterns.erase(unique(patterns.begin(), patterns.end(), [](const auto &left, const auto &right) {
            return left.second == right.second;
        }), patterns.end());

        vector<vector<int>> selected;
        int keptPartial = 0;
        for (const auto &pattern: patterns) {
            if (pattern.first == capacity || keptPartial < maxPatterns) {
                vector<int> ids;
                ids.reserve(pattern.second.size());
                for (int idx: pattern.second) {
                    ids.push_back(remaining[idx]);
                }
                selected.push_back(std::move(ids));
                if (pattern.first != capacity) {
                    keptPartial++;
                }
            }
        }
        return selected;
    };

    function<bool(vector<int>, int)> search = [&](vector<int> remaining, int binsLeft) -> bool {
        budget.nodes++;
        if (budget.exhausted()) {
            return false;
        }
        if (remaining.empty()) {
            return true;
        }
        if (binsLeft <= 0) {
            return false;
        }
        int total = 0;
        for (int customer: remaining) {
            total += demandOf(customer, instance);
        }
        if (total > binsLeft * capacity) {
            return false;
        }
        sort(remaining.begin(), remaining.end(), [&](int a, int b) {
            int da = demandOf(a, instance);
            int db = demandOf(b, instance);
            if (da != db) {
                return da > db;
            }
            return a < b;
        });
        for (const auto &pattern: completions(remaining)) {
            vector<char> used(remaining.size(), 0);
            for (int customer: pattern) {
                for (size_t i = 0; i < remaining.size(); ++i) {
                    if (!used[i] && remaining[i] == customer) {
                        used[i] = 1;
                        break;
                    }
                }
            }
            vector<int> next;
            next.reserve(remaining.size() - pattern.size());
            for (size_t i = 0; i < remaining.size(); ++i) {
                if (!used[i]) {
                    next.push_back(remaining[i]);
                }
            }
            built.push_back(pattern);
            if (search(std::move(next), binsLeft - 1)) {
                return true;
            }
            built.pop_back();
            if (budget.exhausted()) {
                return false;
            }
        }
        return false;
    };

    if (!search(customers, fleet)) {
        return false;
    }
    routes.swap(built);
    return static_cast<int>(routes.size()) <= fleet;
}

bool identicalItemSearch(const vector<int> &customers, const Instance &instance,
                         vector<vector<int>> &routes, int nodeLimit) {
    const int capacity = static_cast<int>(instance.getLoadCapacity());
    const int fleet = instance.getFleetSize();
    unordered_map<int, vector<int>> byDemand;
    for (int customer: customers) {
        byDemand[demandOf(customer, instance)].push_back(customer);
    }
    vector<int> types;
    types.reserve(byDemand.size());
    for (const auto &entry: byDemand) {
        types.push_back(entry.first);
    }
    sort(types.begin(), types.end());
    if (types.empty() || types.size() > 12) {
        return false;
    }

    vector<int> counts(types.size(), 0);
    for (size_t i = 0; i < types.size(); ++i) {
        counts[i] = static_cast<int>(byDemand[types[i]].size());
    }

    vector<pair<vector<int>, int>> patterns;
    vector<int> current(types.size(), 0);
    function<void(int, int)> generate = [&](int index, int load) {
        if (index == static_cast<int>(types.size())) {
            if (load > 0) {
                patterns.push_back({current, load});
            }
            return;
        }
        int maxCount = (capacity - load) / types[index];
        for (int take = 0; take <= maxCount; ++take) {
            current[index] = take;
            generate(index + 1, load + take * types[index]);
        }
        current[index] = 0;
    };
    generate(0, 0);
    sort(patterns.begin(), patterns.end(), [](const auto &left, const auto &right) {
        if (left.second != right.second) {
            return left.second > right.second;
        }
        return left.first < right.first;
    });

    SearchBudget budget;
    budget.limit = nodeLimit;
    vector<vector<int>> usedPatterns;
    map<pair<vector<int>, int>, char> failed;

    function<bool(vector<int>, int)> dfs = [&](vector<int> remaining, int binsLeft) -> bool {
        budget.nodes++;
        if (budget.exhausted()) {
            return false;
        }
        bool empty = true;
        int total = 0;
        for (size_t i = 0; i < remaining.size(); ++i) {
            if (remaining[i] > 0) {
                empty = false;
            }
            total += remaining[i] * types[i];
        }
        if (empty) {
            return true;
        }
        if (binsLeft <= 0 || total > binsLeft * capacity) {
            return false;
        }
        pair<vector<int>, int> key{remaining, binsLeft};
        if (failed.count(key)) {
            return false;
        }
        int pivot = -1;
        for (int i = static_cast<int>(types.size()) - 1; i >= 0; --i) {
            if (remaining[i] > 0) {
                pivot = i;
                break;
            }
        }
        for (const auto &pattern: patterns) {
            if (pattern.first[pivot] == 0) {
                continue;
            }
            bool fits = true;
            for (size_t i = 0; i < remaining.size(); ++i) {
                if (pattern.first[i] > remaining[i]) {
                    fits = false;
                    break;
                }
            }
            if (!fits) {
                continue;
            }
            vector<int> next = remaining;
            for (size_t i = 0; i < remaining.size(); ++i) {
                next[i] -= pattern.first[i];
            }
            usedPatterns.push_back(pattern.first);
            if (dfs(std::move(next), binsLeft - 1)) {
                return true;
            }
            usedPatterns.pop_back();
            if (budget.exhausted()) {
                return false;
            }
        }
        failed[key] = 1;
        return false;
    };

    if (!dfs(counts, fleet)) {
        return false;
    }

    unordered_map<int, vector<int>> pool = byDemand;
    routes.clear();
    for (const auto &pattern: usedPatterns) {
        vector<int> route;
        for (size_t i = 0; i < types.size(); ++i) {
            for (int k = 0; k < pattern[i]; ++k) {
                route.push_back(pool[types[i]].back());
                pool[types[i]].pop_back();
            }
        }
        if (!route.empty()) {
            routes.push_back(std::move(route));
        }
    }
    return static_cast<int>(routes.size()) <= fleet;
}

}  // namespace

bool FleetPacker::packCustomers(const vector<int> &customers,
                                const Instance &instance,
                                vector<vector<int>> &routes) {
    routes.clear();
    if (customers.empty()) {
        return true;
    }
    for (int customer: customers) {
        if (instance.getDemandDouble(customer) > instance.getLoadCapacity() + EPS) {
            return false;
        }
    }

    vector<vector<int>> packed;
    if (bestFitDecreasing(customers, instance, packed)) {
        routes.swap(packed);
        return true;
    }

    int uniqueDemands = 0;
    {
        vector<int> demands;
        demands.reserve(customers.size());
        for (int customer: customers) {
            demands.push_back(demandOf(customer, instance));
        }
        sort(demands.begin(), demands.end());
        uniqueDemands = static_cast<int>(unique(demands.begin(), demands.end()) - demands.begin());
    }

    if (uniqueDemands <= 12 && identicalItemSearch(customers, instance, packed, 400000)) {
        routes.swap(packed);
        return true;
    }

    const int patternLimits[] = {4, 8, 6, 12, 16};
    for (int maxPatterns: patternLimits) {
        if (binCompletionSearch(customers, instance, packed, maxPatterns, 300000)) {
            routes.swap(packed);
            return true;
        }
    }

    if (identicalItemSearch(customers, instance, packed, 400000)) {
        routes.swap(packed);
        return true;
    }
    return false;
}
