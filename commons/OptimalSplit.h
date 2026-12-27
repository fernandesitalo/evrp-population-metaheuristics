#ifndef MASTERDEGREE_OPTIMALSPLIT_H
#define MASTERDEGREE_OPTIMALSPLIT_H

#include <vector>
#include <limits>
#include <stdexcept>
#include <cstddef>
#include <cassert>
#include <iostream>
#include "Instance.h"
#include "MinQueue.h"
#include "Utils.h"
#include "Constants.h"

using namespace std;

class OptimalSplit {
public:
    static vector<vector<int>> optimalSplitProcedureWithoutFleetConsideration(
            const vector<int>& customerSequence,
            const Instance &instance
    ) {
        int n = instance.getCustomerSize();
        vector<double> distances;
        distances.reserve(n - 1);
        for (int i = 0; i < n - 1; ++i)
            distances.push_back(instance.nodeDist(customerSequence[i], customerSequence[i + 1]));

        vector<double> split;
        split.reserve(n);
        for (int i = 0; i < n - 1; ++i) {
            double d1 = instance.nodeDist(customerSequence[i], instance.getDepotNode());
            double d2 = instance.nodeDist(instance.getDepotNode(), customerSequence[i + 1]);
            split.push_back(d1 + d2 - distances[i]);
        }
        split.push_back(-1e9);

        double load = 0;
        int left = 0;
        vector<int> path(n, -1);
        MinQueue mq;
        mq.push({0.0, -1});

        for (int j = 0; j < n; ++j) {
            load += instance.getDemandDouble(customerSequence[j]);
            while (load > instance.getLoadCapacity()) {
                load -= instance.getDemandDouble(customerSequence[left]);
                mq.pop();
                left++;
            }
            auto best = mq.min();
            path[j] = best.second;
            mq.push({split[j] + best.first, j});
        }

        vector<int> ends;
        for (int v = n - 1; v >= 0; v = path[v])
            ends.push_back(v);
        reverse(ends.begin(), ends.end());

        vector<pair<int,int>> ranges;
        int prev = -1;
        for (int e : ends) {
            ranges.emplace_back(prev + 1, e);
            prev = e;
        }

        int cnt = 0;
        for (auto &pr : ranges) cnt += pr.second - pr.first + 1;
        if (cnt != n) {
            cerr << "[OptimalSplit] Assertion failed in WithoutFleet: total clients=" << n
                 << ", sum of ranges=" << cnt << "\n";
            for (auto &pr : ranges)
                cerr << "[" << pr.first << ',' << pr.second << "] ";
            cerr << "\n";
            assert(false);
        }

        return Utils::getRoutesFromRangesAndCustomerSequence(ranges, customerSequence);
    }

    static vector<vector<int>> optimalSplitProcedureWithFleetConsideration(
            const vector<int>& customerSequence,
            const Instance& instance
    ) {
        int n = static_cast<int>(customerSequence.size());
        if (n == 0) return {};

        int F = instance.getFleetSize();
        int C = static_cast<int>(instance.getLoadCapacity());
        int depot = instance.getDepotNode();

        struct State {
            double cost;
            int prevClient;
            int prevVehicle;
            int prevLoad;
            bool split;
        };

        const double INF = numeric_limits<double>::infinity();
        const long long stateCount = static_cast<long long>(n) * static_cast<long long>(max(1, F)) *
                                     static_cast<long long>(max(1, C + 1));
        if (F <= 0 || C < 0 || stateCount > 20000000LL) {
            return optimalSplitProcedureWithoutFleetConsideration(customerSequence, instance);
        }
        vector<State> DP(static_cast<size_t>(stateCount), {INF, -1, -1, 0, false});
        auto at = [&](int i, int v, int load) -> State & {
            return DP[(static_cast<size_t>(i) * F + v) * (C + 1) + load];
        };

        int d0 = instance.getDemand(customerSequence[0]);
        if (d0 > C) throw runtime_error("Customer demand exceeds vehicle capacity");
        at(0, 0, d0) = {instance.nodeDist(depot, customerSequence[0]), -1, -1, 0, false};

        for (int i = 0; i < n - 1; ++i) {
            for (int v = 0; v < F; ++v) {
                for (int load = 0; load <= C; ++load) {
                    State &st = at(i, v, load);
                    if (st.cost == INF) continue;
                    int curr = customerSequence[i];
                    int nxt = customerSequence[i + 1];
                    int dem = instance.getDemand(nxt);

                    // continue current vehicle
                    if (load + dem <= C) {
                        double nc = st.cost + instance.nodeDist(curr, nxt);
                        State &nx = at(i + 1, v, load + dem);
                        if (nc < nx.cost) {
                            nx.cost = nc;
                            nx.prevClient = i;
                            nx.prevVehicle = v;
                            nx.prevLoad = load;
                            nx.split = false;
                        }
                    }
                    // start new vehicle
                    if (v + 1 < F && dem <= C) {
                        double nc = st.cost + instance.nodeDist(curr, depot)
                                    + instance.nodeDist(depot, nxt);
                        State &nx = at(i + 1, v + 1, dem);
                        if (nc < nx.cost) {
                            nx.cost = nc;
                            nx.prevClient = i;
                            nx.prevVehicle = v;
                            nx.prevLoad = load;
                            nx.split = true;
                        }
                    }
                }
            }
        }

        double bestCost = INF;
        int bestLoad = 0;
        int bestF = -1;
        int last = customerSequence.back();
        for (int f = F - 1; f >= 0; --f) {
            for (int load = 0; load <= C; ++load) {
                State &st = at(n - 1, f, load);
                if (st.cost == INF) continue;
                double total = st.cost + instance.nodeDist(last, depot);
                if (total < bestCost) {
                    bestCost = total;
                    bestLoad = load;
                    bestF = f;
                    break;
                }
            }
            if (bestF >= 0) break;
        }

        vector<pair<int,int>> ranges;
        if (bestF < 0) {
            // no feasible fleet solution => unlimited split
            return optimalSplitProcedureWithoutFleetConsideration(customerSequence, instance);
        }

        // backtrack to find split points
        vector<int> ends;
        ends.push_back(n - 1);
        int idx = n - 1;
        int veh = bestF;
        int load = bestLoad;
        while (true) {
            State &st = at(idx, veh, load);
            if (st.prevClient < 0) break;
            if (st.split) {
                ends.push_back(st.prevClient);
            }
            int pClient = st.prevClient;
            int pVeh = st.prevVehicle;
            int pLoad = st.prevLoad;
            idx = pClient;
            veh = pVeh;
            load = pLoad;
        }
        reverse(ends.begin(), ends.end());

        int prev = -1;
        for (int e : ends) {
            ranges.emplace_back(prev + 1, e);
            prev = e;
        }

        int sum = 0;
        for (auto &pr : ranges) sum += pr.second - pr.first + 1;
        if (sum != n) {
            cerr << "[OptimalSplit] Assertion failed in WithFleet: total clients=" << n
                 << ", sum of ranges=" << sum << "\n";
            cerr << "Fleet used: " << bestF << ", load: " << bestLoad << "\n";
            cerr << "Ends: ";
            for (int e : ends) cerr << e << ' ';
            cerr << "\nRanges: ";
            for (auto &pr : ranges)
                cerr << "[" << pr.first << ',' << pr.second << "] ";
            cerr << "\n";
            assert(false);
        }

        return Utils::getRoutesFromRangesAndCustomerSequence(ranges, customerSequence);
    }
};

#endif // MASTERDEGREE_OPTIMALSPLIT_H
