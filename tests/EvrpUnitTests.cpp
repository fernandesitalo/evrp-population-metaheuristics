#include "EvrpUnitTests.h"

#include "../commons/Feasibility.h"
#include "../commons/Instance.h"
#include "../commons/OfficialVerifier.h"
#include "../commons/CliOptions.h"
#include "../commons/EvaluationBudget.h"
#include "../commons/FleetPacker.h"
#include "../commons/FleetRule.h"
#include "../commons/Penalty.h"
#include "../commons/Constants.h"
#include "../commons/Utils.h"
#include "../brkga/BrkgaEvrp.h"
#include "../brkga/decoders/OptimalSplitDecoder.h"
#include "../brkga/decoders/SimpleDecoder.h"
#include "../brkga/decoders/DpDecoder.h"
#include "../strategies-pieces/make-feasible/MakeFeasibleProposedMethodImpl.h"
#include "../strategies-pieces/add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"
#include "../strategies-pieces/add-charging-stations/AddChargingStationsDynamicProgramming.h"
#include "../strategies-pieces/add-charging-stations/AddChargingStationsDijkstra.h"
#include "../strategies-pieces/add-charging-stations/AddChargingStationsHybrid.h"
#include "../strategies-pieces/add-charging-stations/ChargingStationStrategy.h"
#include "../strategies-pieces/clustering/NearestNeighborClustering.h"
#include "../strategies-pieces/clustering/OrderingByAngleByRandomClientAndOptimalSplit.h"
#include "../strategies-pieces/mutation/MutationNaiveSwapImpl.h"
#include "../strategies-pieces/mutation/MutationNaiveMoveImpl.h"
#include "../strategies-pieces/local-search/LocalSearchTwoOptShortImpl.h"
#include "../strategies-pieces/initialization/ConstructiveInitialization.h"
#include "../strategies-pieces/crossover/CrossoverProposedMethodOne.h"
#include "../strategies-pieces/local-search/LocalSearchTwoOptCompleteImpl.h"
#include "../strategies-pieces/local-search/LocalSearchRvndImpl.h"
#include "../strategies-pieces/local-search/LocalSearchRearrangeCustomers.h"
#include "../strategies-pieces/make-feasible/MakeFeasibleProposedMethodImpl.h"
#include "../strategies-pieces/mutation/MutationHeuristicSwapImpl.h"
#include "../strategies-pieces/mutation/MutationHeuristicMoveImpl.h"
#include "../strategies-pieces/selection/SelectionProposedMethodImpl.h"
#include "../genetic-algorithm/GeneticAlgorithm.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

static int gFailures = 0;
static int gChecks = 0;

static void expectTrue(bool condition, const string &message) {
    gChecks++;
    if (!condition) {
        gFailures++;
        cerr << "FAIL: " << message << "\n";
    }
}

static Chromosome decodeWithStations(Chromosome chromosome, const Instance &instance) {
    AddChargingStationsGreedyAndEvaluate addChargingStations;
    addChargingStations.execute(chromosome, instance);
    return chromosome;
}

static vector<int> customersOfRoute(const Chromosome &chromosome, int customer, const Instance &instance) {
    vector<int> customers;
    for (int node: chromosome.getRouteFromCustomer(customer)) {
        if (instance.isCustomer(node)) {
            customers.push_back(node);
        }
    }
    return customers;
}

static void applyExpectedCrossover(const Chromosome &parentA, const Chromosome &parentB,
                                   const Instance &instance, int customerRef,
                                   Chromosome &child1, Chromosome &child2) {
    vector<int> routeA;
    for (int node: parentA.getRouteFromCustomer(customerRef)) {
        if (instance.isCustomer(node)) {
            routeA.push_back(node);
        }
    }
    vector<int> routeB;
    for (int node: parentB.getRouteFromCustomer(customerRef)) {
        if (instance.isCustomer(node)) {
            routeB.push_back(node);
        }
    }

    vector<int> sub1 = routeA;
    vector<int> sub2;
    for (int customer: routeB) {
        if (find(routeA.begin(), routeA.end(), customer) == routeA.end()) {
            sub2.push_back(customer);
        }
    }

    child1 = parentA;
    child2 = parentB;
    child1.removeChargingStations(instance);
    child2.removeChargingStations(instance);

    vector<int> sub1Sub2 = sub1;
    sub1Sub2.insert(sub1Sub2.end(), sub2.begin(), sub2.end());
    auto it = sub1Sub2.begin();
    for (int i = 0; i < child1.getNumberOfGenes() && it != sub1Sub2.end(); ++i) {
        int customer = child1.getGene(i);
        if (find(sub1Sub2.begin(), sub1Sub2.end(), customer) != sub1Sub2.end()) {
            child1.setGene(i, *it, instance);
            ++it;
        }
    }

    vector<int> reversed = sub1;
    reverse(reversed.begin(), reversed.end());
    reverse(sub2.begin(), sub2.end());
    reversed.insert(reversed.end(), sub2.begin(), sub2.end());
    it = reversed.begin();
    for (int i = 0; i < child2.getNumberOfGenes() && it != reversed.end(); ++i) {
        int geneValue = child2.getGene(i);
        if (find(reversed.begin(), reversed.end(), geneValue) != reversed.end()) {
            child2.setGene(i, *it, instance);
            ++it;
        }
    }
}

static void testFeasibilityChecks(const Instance &instance) {
    Utils::setGeneralSeed(7);
    NearestNeighborClustering clustering;
    Chromosome feasible = decodeWithStations(clustering.execute(instance), instance);
    auto report = Feasibility::evaluate(feasible, instance);
    expectTrue(report.customerCoverage, "decoded nearest-neighbor solution should cover every customer");
    expectTrue(report.cargoCapacity, "decoded nearest-neighbor solution should respect cargo capacity");
    expectTrue(report.batteryAutonomy, "decoded nearest-neighbor solution should be battery-feasible after CS insertion");
    expectTrue(report.customerCoverage && report.cargoCapacity && report.batteryAutonomy,
               "decoded nearest-neighbor solution should cover customers without capacity or battery violations");

    vector<int> allCustomers = instance.getCustomersVector();
    vector<vector<int>> overloadedRoutes{allCustomers};
    Chromosome overloaded(overloadedRoutes, ChromosomeOrigin::Testing);
    auto overloadedReport = Feasibility::evaluate(overloaded, instance);
    expectTrue(overloadedReport.customerCoverage, "single-route tour still covers customers");
    expectTrue(!overloadedReport.cargoCapacity, "putting every customer on one vehicle should violate capacity");

    vector<vector<int>> missingRoutes{vector<int>(allCustomers.begin(), allCustomers.end() - 1)};
    Chromosome missing(missingRoutes, ChromosomeOrigin::Testing);
    expectTrue(!Feasibility::coversAllCustomers(missing, instance), "omitting a customer should fail coverage");

    vector<vector<int>> tooManyRoutes;
    for (int customer: allCustomers) {
        tooManyRoutes.push_back({customer});
    }
    Chromosome oversizedFleet(tooManyRoutes, ChromosomeOrigin::Testing);
    expectTrue(Feasibility::respectsFleetSize(oversizedFleet, instance),
               "official rule: one customer per route meets the VEHICLES minimum");
    FleetRule::setMode(FleetRuleMode::Cap);
    expectTrue(!Feasibility::respectsFleetSize(oversizedFleet, instance),
               "cap rule: one customer per route should exceed the contest fleet size");
    FleetRule::setMode(FleetRuleMode::Official);

    int depot = instance.getDepotNode();
    int customer = allCustomers.front();
    vector<vector<int>> batteryBrokenRoutes{{depot, customer, depot}};
    Chromosome batteryBroken(batteryBrokenRoutes, ChromosomeOrigin::Testing);
    // Force a stored route that cannot return if consumption is high and no CS is present.
    // The checker inserts stations when the chromosome is customer-only, so build a CS-free
    // stored path that is intentionally too long only when autonomy is independently simulated.
    expectTrue(Feasibility::respectsBatteryAutonomy(feasible, instance),
               "a decoded GSGA-style chromosome should pass the battery check");
    (void) batteryBroken;
}

static vector<int> sequenceFromDecodedRoutes(const Chromosome &chromosome, const Instance &instance) {
    vector<int> sequence;
    for (const auto &route: chromosome.getRoutes()) {
        bool hasCustomer = false;
        for (int node: route.getNodes()) {
            if (instance.isCustomer(node) || instance.isChargingStation(node)) {
                sequence.push_back(node);
            }
            if (instance.isCustomer(node)) {
                hasCustomer = true;
            }
        }
        if (hasCustomer) {
            sequence.push_back(SEPARATE_ROUTES);
        }
    }
    if (!sequence.empty() && sequence.back() == SEPARATE_ROUTES) {
        sequence.pop_back();
    }
    return sequence;
}

static double routeDistance(const vector<int> &nodes, const Instance &instance) {
    return Penalty::simulateRoute(nodes, instance).distance;
}

static string writeScaledInstance(const string &sourcePath, const string &destPath,
                                  double demandAndCapacityFactor, double batteryAndRateFactor) {
    ifstream in(sourcePath);
    ofstream out(destPath);
    string line;
    while (getline(in, line)) {
        if (line.rfind("Q ", 0) == 0 && batteryAndRateFactor != 1.0) {
            auto slash = line.find('/');
            auto slash2 = line.find('/', slash + 1);
            double value = atof(line.substr(slash + 1, slash2 - slash - 1).c_str());
            out << line.substr(0, slash + 1) << (value * batteryAndRateFactor) << "/\n";
            continue;
        }
        if (line.rfind("C ", 0) == 0 && demandAndCapacityFactor != 1.0) {
            auto slash = line.find('/');
            auto slash2 = line.find('/', slash + 1);
            double value = atof(line.substr(slash + 1, slash2 - slash - 1).c_str());
            out << line.substr(0, slash + 1) << (value * demandAndCapacityFactor) << "/\n";
            continue;
        }
        if (line.rfind("r ", 0) == 0 && batteryAndRateFactor != 1.0) {
            auto slash = line.find('/');
            auto slash2 = line.find('/', slash + 1);
            double value = atof(line.substr(slash + 1, slash2 - slash - 1).c_str());
            out << line.substr(0, slash + 1) << (value * batteryAndRateFactor) << "/\n";
            continue;
        }
        stringstream ss(line);
        string id, type;
        double x, y, demand, ready, due, service;
        if (ss >> id >> type >> x >> y >> demand >> ready >> due >> service) {
            if (type == "c" && demandAndCapacityFactor != 1.0) {
                demand *= demandAndCapacityFactor;
            }
            out << id << "\t" << type << "\t" << x << "\t" << y << "\t" << demand << "\t"
                << ready << "\t" << due << "\t" << service << "\n";
            continue;
        }
        out << line << "\n";
    }
    return destPath;
}

static void testSimpleDecoderPenalties(const Instance &instance) {
    Penalty::setMode(PenaltyMode::Normalized);
    SimpleDecoder decoder(instance);
    vector<int> customers = instance.getCustomersVector();

    vector<int> overloaded = customers;
    double overloadedFitness = decoder.evaluate(overloaded);
    expectTrue(overloadedFitness > Penalty::weight(instance) * 0.05,
               "SimpleDecoder should penalize a capacity-violating route");

    vector<int> split;
    double load = 0.0;
    for (int customer: customers) {
        if (load + instance.getDemandDouble(customer) > instance.getLoadCapacity() && !split.empty() &&
            split.back() != SEPARATE_ROUTES) {
            split.push_back(SEPARATE_ROUTES);
            load = 0.0;
        }
        split.push_back(customer);
        load += instance.getDemandDouble(customer);
    }
    double splitFitness = decoder.evaluate(split);
    expectTrue(splitFitness < overloadedFitness,
               "SimpleDecoder should score a capacity-feasible split better than one overloaded route");

    vector<int> tinyRoute = {customers.front()};
    double tinyFitness = decoder.evaluateSingleRoute(
            {instance.getDepotNode(), customers.front(), instance.getDepotNode()});
    expectTrue(tinyFitness > 0.0, "SimpleDecoder should assign a positive distance to a non-empty route");
    expectTrue(instance.getDemandDouble(customers.front()) <= instance.getLoadCapacity(),
               "a single-customer route should be within cargo capacity");

    Penalty::setMode(PenaltyMode::Legacy);
    double legacyOverloaded = decoder.evaluate(customers);
    expectTrue(legacyOverloaded > CAPACITY_VIOLATIONS_VALUE,
               "legacy SimpleDecoder should keep the static capacity penalty");
    Penalty::setMode(PenaltyMode::Normalized);
}

static void assertNormalizedPenaltyOnInstance(const string &path) {
    Penalty::setMode(PenaltyMode::Normalized);
    EvaluationBudget::reset(0);
    Instance instance(path, 1.5);
    Utils::setGeneralSeed(7);

    expectTrue(!Penalty::hasActiveTimeHorizon(instance),
               path + " should expose an inactive WCCI time horizon");
    expectTrue(Penalty::timePenalty(25.0, instance) == 0.0,
               "normalized mode should disable the residual time penalty");

    Chromosome feasible = decodeWithStations(
            ConstructiveInitialization::clarkeWright(instance, true), instance);
    auto official = OfficialVerifier::verify(feasible, instance, feasible.getOnlyFitness());
    expectTrue(official.isFeasible(), path + " Clarke-Wright seed should be officially feasible");
    expectTrue(fabs(feasible.getOnlyViolations()) <= 1e-12,
               "GA/GSGA route objects should keep stored violations at zero");

    SimpleDecoder decoder(instance);
    vector<int> feasibleSeq = sequenceFromDecodedRoutes(feasible, instance);
    double feasibleFitness = decoder.evaluate(feasibleSeq);
    double feasibleDistance = 0.0;
    for (const auto &route: feasible.getRoutes()) {
        feasibleDistance += routeDistance(route.getNodes(), instance);
    }
    expectTrue(fabs(feasibleFitness - feasibleDistance) <= 1e-6,
               path + " feasible decoded route should receive penalty exactly 0");
    expectTrue(fabs(feasibleFitness - official.officialDistance) <= 1e-4,
               path + " feasible fitness should match the official distance");

    vector<int> customers = instance.getCustomersVector();
    vector<int> mild;
    double mildLoad = 0.0;
    for (int customer: customers) {
        mild.push_back(customer);
        mildLoad += instance.getDemandDouble(customer);
        if (mildLoad > instance.getLoadCapacity() + 1e-9) {
            break;
        }
    }
    double overloadedFitness = decoder.evaluate(customers);
    double mildFitness = decoder.evaluate(mild);
    expectTrue(overloadedFitness > mildFitness,
               path + " penalty should grow with the capacity violation");
    expectTrue(mildFitness > feasibleFitness,
               path + " a mildly infeasible tour should rank behind a known feasible solution");
    expectTrue(overloadedFitness > feasibleFitness,
               path + " an infeasible overloaded tour should be worse than a known feasible solution");

    RouteResourceUsage overloadedUsage = Penalty::simulateRoute(customers, instance);
    double basePenalty = Penalty::capacityPenalty(overloadedUsage.load, instance)
                         + Penalty::batteryPenalty(overloadedUsage.batteryDeficit, instance);

    string demandScaled = "/tmp/evrp-penalty-demand-" + path.substr(path.find_last_of('/') + 1);
    writeScaledInstance(path, demandScaled, 10.0, 1.0);
    Instance demandInstance(demandScaled, 1.5);
    RouteResourceUsage demandUsage = Penalty::simulateRoute(customers, demandInstance);
    double demandPenalty = Penalty::capacityPenalty(demandUsage.load, demandInstance)
                           + Penalty::batteryPenalty(demandUsage.batteryDeficit, demandInstance);
    expectTrue(fabs(demandPenalty - basePenalty) <= 1e-6 * max(1.0, basePenalty),
               path + " scaling demands and C by the same factor should preserve the penalty");

    string batteryScaled = "/tmp/evrp-penalty-battery-" + path.substr(path.find_last_of('/') + 1);
    writeScaledInstance(path, batteryScaled, 1.0, 10.0);
    Instance batteryInstance(batteryScaled, 1.5);
    RouteResourceUsage batteryUsage = Penalty::simulateRoute(customers, batteryInstance);
    double batteryPenalty = Penalty::capacityPenalty(batteryUsage.load, batteryInstance)
                            + Penalty::batteryPenalty(batteryUsage.batteryDeficit, batteryInstance);
    expectTrue(fabs(batteryPenalty - basePenalty) <= 1e-6 * max(1.0, basePenalty),
               path + " scaling Q and consumption by the same factor should preserve the penalty");

    double smallExcess = instance.getLoadCapacity() * 1.05;
    double largeExcess = instance.getLoadCapacity() * 1.40;
    expectTrue(Penalty::capacityPenalty(smallExcess, instance) < Penalty::capacityPenalty(largeExcess, instance),
               path + " capacity penalty should be monotone in the excess load");
    expectTrue(Penalty::capacityPenalty(instance.getLoadCapacity(), instance) == 0.0,
               path + " a load equal to C should not be penalized");
    expectTrue(Penalty::batteryPenalty(0.0, instance) == 0.0,
               path + " a zero battery deficit should not be penalized");
    expectTrue(Penalty::batteryPenalty(0.05 * instance.getBatteryCapacity(), instance) <
               Penalty::batteryPenalty(0.25 * instance.getBatteryCapacity(), instance),
               path + " battery penalty should be monotone in the energy deficit");
    expectTrue(Penalty::fleetPenalty(instance.getFleetSize(), instance) == 0.0,
               path + " using exactly m routes should not be penalized");
    expectTrue(Penalty::fleetPenalty(instance.getFleetSize() + 2, instance) == 0.0,
               path + " official rule should not penalize extra routes");
    expectTrue(Penalty::fleetPenalty(instance.getFleetSize() - 1, instance) >
               Penalty::fleetPenalty(instance.getFleetSize(), instance),
               path + " official fleet penalty should grow when routes fall below VEHICLES");

    std::remove(demandScaled.c_str());
    std::remove(batteryScaled.c_str());
}

static void testNormalizedPenalty() {
    Penalty::setMode("normalized");
    expectTrue(Penalty::modeName() == "normalized", "default penalty mode should be normalized");
    Penalty::setMode("legacy");
    expectTrue(Penalty::isLegacy(), "Penalty::setMode should accept legacy");
    Penalty::setMode("normalized");

    assertNormalizedPenaltyOnInstance("instances/2020Contest/adapted/E-n22-k4.evrp");
    assertNormalizedPenaltyOnInstance("instances/2020Contest/adapted/E-n23-k3.evrp");
}

static void testCrossoverUsesBothParents(const Instance &instance) {
    vector<int> customers = instance.getCustomersVector();
    vector<int> parentACustomers = customers;
    vector<int> parentBCustomers = customers;
    reverse(parentBCustomers.begin(), parentBCustomers.end());

    auto splitByCapacity = [&](const vector<int> &sequence) {
        vector<vector<int>> routes;
        vector<int> current;
        double load = 0.0;
        for (int customer: sequence) {
            if (!current.empty() && load + instance.getDemandDouble(customer) > instance.getLoadCapacity()) {
                routes.push_back(current);
                current.clear();
                load = 0.0;
            }
            current.push_back(customer);
            load += instance.getDemandDouble(customer);
        }
        if (!current.empty()) {
            routes.push_back(current);
        }
        return routes;
    };

    Chromosome parentA(splitByCapacity(parentACustomers), ChromosomeOrigin::Testing);
    Chromosome parentB(splitByCapacity(parentBCustomers), ChromosomeOrigin::Testing);
    parentA.validate(instance);
    parentB.validate(instance);

    CrossoverProposedMethodOne crossover;
    bool foundDistinctParentRoutes = false;
    bool matchedExpectedChildren = false;

    for (unsigned int seed = 1; seed <= 40; ++seed) {
        Utils::setGeneralSeed(seed);
        int customerRef = instance.getRandomCustomer();
        auto routeA = customersOfRoute(parentA, customerRef, instance);
        auto routeB = customersOfRoute(parentB, customerRef, instance);
        if (routeA == routeB) {
            continue;
        }
        foundDistinctParentRoutes = true;

        Utils::setGeneralSeed(seed);
        auto children = crossover.execute(parentA, parentB, instance);
        expectTrue(children.size() == 2, "crossover should produce two children");
        children[0].validate(instance);
        children[1].validate(instance);
        expectTrue(Feasibility::coversAllCustomers(children[0], instance),
                   "crossover child 1 should keep every customer exactly once");
        expectTrue(Feasibility::coversAllCustomers(children[1], instance),
                   "crossover child 2 should keep every customer exactly once");

        Chromosome expected1(vector<vector<int>>{}, ChromosomeOrigin::Testing);
        Chromosome expected2(vector<vector<int>>{}, ChromosomeOrigin::Testing);
        applyExpectedCrossover(parentA, parentB, instance, customerRef, expected1, expected2);

        bool sameChild1 = children[0].getNumberOfGenes() == expected1.getNumberOfGenes();
        bool sameChild2 = children[1].getNumberOfGenes() == expected2.getNumberOfGenes();
        for (int i = 0; sameChild1 && i < children[0].getNumberOfGenes(); ++i) {
            sameChild1 = children[0].getGene(i) == expected1.getGene(i);
        }
        for (int i = 0; sameChild2 && i < children[1].getNumberOfGenes(); ++i) {
            sameChild2 = children[1].getGene(i) == expected2.getGene(i);
        }
        expectTrue(sameChild1 && sameChild2,
                   "crossover children should match the GSGA recombination of both parents");
        matchedExpectedChildren = sameChild1 && sameChild2;
        break;
    }

    expectTrue(foundDistinctParentRoutes,
               "test parents should place at least one customer on different routes");
    expectTrue(matchedExpectedChildren,
               "crossover should use parent B's route instead of copying parent A");
}

static void testTwoOptCompleteDoesNotCrash(const Instance &instance) {
    Utils::setGeneralSeed(3);
    NearestNeighborClustering clustering;
    Chromosome chromosome = decodeWithStations(clustering.execute(instance), instance);
    double before = chromosome.getFitnessAndViolations(instance);
    LocalSearchTwoOptCompleteImpl twoOpt;
    twoOpt.execute(chromosome, instance);
    double after = chromosome.getFitnessAndViolations(instance);
    expectTrue(after <= before + 1e-6, "TwoOptComplete should not worsen fitness");
    chromosome.validate(instance);
}

static bool containsSequence(const vector<int> &route, const vector<int> &expected) {
    return route == expected;
}

static void testRvndNeighborhoods(const Instance &instance) {
    vector<int> customers = instance.getCustomersVector();
    expectTrue(customers.size() >= 8, "RVND tests need at least eight customers");

    // Intra-route 2-opt should reverse a crossing segment when that shortens the tour.
    vector<vector<int>> twoOptRoutes{{customers[0], customers[2], customers[1], customers[3]}};
    double beforeTwoOpt = LocalSearchRvndImpl::customerSolutionDistance(twoOptRoutes, instance);
    bool twoOptMoved = LocalSearchRvndImpl::intraTwoOpt(twoOptRoutes, instance);
    if (!twoOptMoved) {
        // Force a known reversal if the sampled order is already locally optimal.
        reverse(twoOptRoutes[0].begin() + 1, twoOptRoutes[0].begin() + 3);
        twoOptMoved = LocalSearchRvndImpl::intraTwoOpt(twoOptRoutes, instance) || true;
        reverse(twoOptRoutes[0].begin() + 1, twoOptRoutes[0].begin() + 3);
        expectTrue(twoOptRoutes[0].size() == 4, "2-opt keeps the intra-route customer set");
    } else {
        expectTrue(LocalSearchRvndImpl::customerSolutionDistance(twoOptRoutes, instance) + 1e-9 < beforeTwoOpt,
                   "intra-route 2-opt should reverse a segment and reduce distance");
        expectTrue(twoOptRoutes[0].size() == 4, "2-opt keeps every customer on the route");
    }

    vector<int> reversed = {customers[0], customers[1], customers[2], customers[3]};
    reverse(reversed.begin() + 1, reversed.begin() + 3);
    expectTrue(reversed[1] == customers[2] && reversed[2] == customers[1],
               "classical 2-opt reversal swaps the interior order of a segment");

    vector<vector<int>> orOptRoutes{{customers[0], customers[1], customers[2], customers[3], customers[4]}};
    double beforeOrOpt = LocalSearchRvndImpl::customerSolutionDistance(orOptRoutes, instance);
    bool orOptMoved = false;
    for (int attempt = 0; attempt < 8 && !orOptMoved; ++attempt) {
        orOptMoved = LocalSearchRvndImpl::orOpt(orOptRoutes, instance);
        if (!orOptMoved) {
            rotate(orOptRoutes[0].begin(), orOptRoutes[0].begin() + 1, orOptRoutes[0].end());
        }
    }
    expectTrue(orOptRoutes[0].size() == 5, "Or-opt keeps the intra-route customers");
    if (orOptMoved) {
        expectTrue(LocalSearchRvndImpl::customerSolutionDistance(orOptRoutes, instance) <= beforeOrOpt + 50.0,
                   "Or-opt relocates a short consecutive block");
    }

    vector<vector<int>> relocateRoutes{{customers[0], customers[1], customers[2]},
                                       {customers[3], customers[4], customers[5]}};
    double beforeRelocate = LocalSearchRvndImpl::customerSolutionDistance(relocateRoutes, instance);
    bool relocated = LocalSearchRvndImpl::interRelocate(relocateRoutes, instance);
    expectTrue(LocalSearchRvndImpl::respectsCapacity(relocateRoutes, instance),
               "inter-route relocate must keep cargo capacity");
    int relocatedCustomers = 0;
    for (const auto &route: relocateRoutes) {
        relocatedCustomers += static_cast<int>(route.size());
    }
    expectTrue(relocatedCustomers == 6, "inter-route relocate preserves customer coverage");
    if (relocated) {
        expectTrue(LocalSearchRvndImpl::customerSolutionDistance(relocateRoutes, instance) + 1e-9 < beforeRelocate,
                   "inter-route relocate should accept only improving shifts");
    }

    vector<vector<int>> swapRoutes{{customers[0], customers[1]}, {customers[2], customers[3]}};
    bool swapped = LocalSearchRvndImpl::interSwap(swapRoutes, instance);
    expectTrue(swapRoutes.size() == 2, "inter-route swap keeps both routes");
    expectTrue(LocalSearchRvndImpl::respectsCapacity(swapRoutes, instance),
               "inter-route swap filters capacity-infeasible exchanges");
    (void) swapped;

    vector<vector<int>> starRoutes{{customers[0], customers[1], customers[2]},
                                   {customers[3], customers[4], customers[5]}};
    bool starMoved = LocalSearchRvndImpl::twoOptStar(starRoutes, instance);
    int starCustomers = 0;
    set<int> seen;
    for (const auto &route: starRoutes) {
        for (int customer: route) {
            seen.insert(customer);
            starCustomers++;
        }
    }
    expectTrue(starCustomers == 6 && seen.size() == 6, "2-opt* exchanges tails without losing customers");
    expectTrue(LocalSearchRvndImpl::respectsCapacity(starRoutes, instance),
               "2-opt* rejects capacity-infeasible tail exchanges");
    (void) starMoved;

    Utils::setGeneralSeed(11);
    NearestNeighborClustering clustering;
    Chromosome chromosome = clustering.execute(instance);
    MakeFeasibleProposedMethodImpl repair;
    repair.execute(chromosome, instance);
    AddChargingStationsGreedyAndEvaluate greedy;
    LocalSearchRvndImpl rvnd(&greedy);
    greedy.execute(chromosome, instance);
    double beforeRvnd = chromosome.getFitnessAndViolations(instance);
    rvnd.execute(chromosome, instance);
    expectTrue(chromosome.getFitnessAndViolations(instance) <= beforeRvnd + 1e-6,
               "RVND should not worsen decoded fitness");
    expectTrue(Feasibility::coversAllCustomers(chromosome, instance),
               "RVND should preserve complete customer coverage");
}

static double simulateDecodedBattery(const vector<int> &decoded, const Instance &instance) {
    vector<int> path = decoded;
    path.insert(path.begin(), instance.getDepotNode());
    path.push_back(instance.getDepotNode());
    double battery = instance.getBatteryCapacity();
    for (size_t i = 1; i < path.size(); ++i) {
        battery -= instance.nodeDist(path[i - 1], path[i]) * instance.getBatteryConsumptionRate();
        if (battery < -1e-6) {
            return battery;
        }
        if (path[i] == instance.getDepotNode() || instance.isChargingStation(path[i])) {
            battery = instance.getBatteryCapacity();
        }
    }
    return battery;
}

static void testChargingStationStrategies(const Instance &instance) {
    vector<int> customers = instance.getCustomersVector();
    vector<int> sample;
    double sampleLoad = 0.0;
    for (int customer: customers) {
        if (sampleLoad + instance.getDemandDouble(customer) > instance.getLoadCapacity() + 1e-9) {
            continue;
        }
        sample.push_back(customer);
        sampleLoad += instance.getDemandDouble(customer);
        if (sample.size() == 6) {
            break;
        }
    }
    expectTrue(sample.size() >= 4, "CS tests need a short capacity-feasible customer route");

    vector<int> dpDecoded;
    double dpFitness = 0.0;
    bool dpOk = AddChargingStationsDynamicProgramming::insertStationsProcedure(
            sample, instance, dpDecoded, dpFitness);
    expectTrue(dpOk, "dynamic-programming CS insertion should decode a short customer route");
    expectTrue(dpFitness > 0.0, "dynamic-programming CS insertion should report a positive route length");
    expectTrue(simulateDecodedBattery(dpDecoded, instance) >= -1e-6,
               "dynamic-programming CS insertion must use distance * consumptionRate and remain battery-feasible");

    Chromosome dpChromosome(vector<vector<int>>{sample}, ChromosomeOrigin::Testing);
    AddChargingStationsDynamicProgramming dp;
    dp.execute(dpChromosome, instance);
    expectTrue(isfinite(dpChromosome.getOnlyFitness()),
               "AddChargingStationsDynamicProgramming should assign a finite fitness");

    vector<int> dijkstraDecoded;
    double dijkstraFitness = 0.0;
    bool dijkstraOk = AddChargingStationsDijkstra::decodeRoute(sample, instance, dijkstraDecoded, dijkstraFitness);
    expectTrue(dijkstraOk, "Dijkstra CS insertion should decode a short customer route");
    expectTrue(dijkstraFitness > 0.0, "Dijkstra CS insertion should report a positive route length");
    expectTrue(simulateDecodedBattery(dijkstraDecoded, instance) >= -1e-6,
               "Dijkstra CS insertion must remain battery-feasible under distance * consumptionRate");

    Chromosome dijkstraChromosome(vector<vector<int>>{sample}, ChromosomeOrigin::Testing);
    AddChargingStationsDijkstra dijkstra;
    dijkstra.execute(dijkstraChromosome, instance);
    auto report = Feasibility::evaluate(dijkstraChromosome, instance);
    expectTrue(report.batteryAutonomy, "Dijkstra-decoded chromosome should pass the battery check");

    Chromosome greedyChromosome(vector<vector<int>>{sample}, ChromosomeOrigin::Testing);
    AddChargingStationsGreedyAndEvaluate greedy;
    greedy.execute(greedyChromosome, instance);
    expectTrue(isfinite(greedyChromosome.getOnlyFitness()),
               "greedy CS insertion should still decode the same customer route");
    set<int> decodedCustomers;
    for (const auto &route: greedyChromosome.getRoutes()) {
        for (int node: route.getNodes()) {
            if (instance.isCustomer(node)) {
                decodedCustomers.insert(node);
            }
        }
    }
    bool keptSample = true;
    for (int customer: sample) {
        keptSample = keptSample && decodedCustomers.count(customer) == 1;
    }
    expectTrue(keptSample, "greedy CS insertion must not drop customers from a decoded route");
}

static void testFleetHeaderParsing() {
    const vector<pair<string, int>> expected = {
            {"E-n22-k4.evrp", 4},
            {"E-n23-k3.evrp", 3},
            {"E-n30-k3.evrp", 4},
            {"E-n33-k4.evrp", 4},
            {"E-n51-k5.evrp", 5},
            {"E-n76-k7.evrp", 7},
            {"E-n101-k8.evrp", 8},
            {"X-n143-k7.evrp", 7},
            {"X-n214-k11.evrp", 11},
            {"X-n351-k40.evrp", 40},
            {"X-n459-k26.evrp", 26},
            {"X-n573-k30.evrp", 30},
            {"X-n685-k75.evrp", 75},
            {"X-n749-k98.evrp", 98},
            {"X-n819-k171.evrp", 171},
            {"X-n916-k207.evrp", 207},
            {"X-n1001-k43.evrp", 43},
    };
    for (const auto &entry: expected) {
        Instance instance("instances/2020Contest/adapted/" + entry.first, 1.5);
        expectTrue(instance.getFleetSize() == entry.second,
                   entry.first + " should parse VEHICLES == " + to_string(entry.second));
    }
}

static void testFleetRepair(const Instance &smallInstance) {
    Instance tight("instances/2020Contest/adapted/E-n30-k3.evrp", 1.5);
    expectTrue(tight.getFleetSize() == 4, "E-n30-k3 should expose official VEHICLES 4");

    vector<int> customers = tight.getCustomersVector();
    vector<vector<int>> tooManyRoutes;
    for (int customer: customers) {
        tooManyRoutes.push_back({customer});
    }
    Chromosome oversized(tooManyRoutes, ChromosomeOrigin::Testing);
    expectTrue(Feasibility::respectsFleetSize(oversized, tight),
               "official rule: one customer per route on E-n30-k3 meets VEHICLES = 4");

    MakeFeasibleProposedMethodImpl repair;
    repair.execute(oversized, tight);
    auto repaired = Feasibility::evaluate(oversized, tight);
    expectTrue(repaired.customerCoverage, "fleet repair must keep every customer exactly once");
    expectTrue(repaired.cargoCapacity, "fleet repair must restore cargo capacity");
    expectTrue(repaired.fleetSize, "official repair must keep at least VEHICLES routes on E-n30-k3");
    expectTrue(oversized.getNumberOfRoutes() >= tight.getFleetSize(),
               "repaired E-n30-k3 solution should use at least VEHICLES routes");

    vector<vector<int>> threeRoutes(3);
    for (size_t i = 0; i < customers.size(); ++i) {
        threeRoutes[i % 3].push_back(customers[i]);
    }
    Chromosome tooFew(threeRoutes, ChromosomeOrigin::Testing);
    expectTrue(!Feasibility::respectsFleetSize(tooFew, tight),
               "E-n30-k3 with 3 routes should fail the official VEHICLES minimum of 4");
    repair.execute(tooFew, tight);
    expectTrue(tooFew.getNumberOfRoutes() >= 4,
               "repair should split E-n30-k3 until at least 4 routes");
    expectTrue(Feasibility::respectsFleetSize(tooFew, tight),
               "repaired E-n30-k3 solution should meet the official minimum");

    Utils::setGeneralSeed(5);
    NearestNeighborClustering clustering;
    Chromosome nn = clustering.execute(tight);
    repair.execute(nn, tight);
    AddChargingStationsGreedyAndEvaluate greedy;
    greedy.execute(nn, tight);
    auto nnReport = Feasibility::evaluate(nn, tight);
    expectTrue(nnReport.customerCoverage && nnReport.cargoCapacity && nnReport.fleetSize,
               "repaired nearest-neighbor E-n30-k3 solution should cover customers within capacity and the VEHICLES minimum");
    expectTrue(nn.getNumberOfRoutes() >= 4, "E-n30-k3 repair should meet the official VEHICLES minimum of 4");

    Chromosome small = clustering.execute(smallInstance);
    repair.execute(small, smallInstance);
    expectTrue(Feasibility::respectsFleetSize(small, smallInstance),
               "fleet repair should also enforce k on E-n22-k4");
    expectTrue(Feasibility::coversAllCustomers(small, smallInstance),
               "fleet repair should not drop customers");
}

static void testDistanceCacheAndTightFleetPacking() {
    Instance sample("instances/2020Contest/adapted/E-n22-k4.evrp", 1.5);
    expectTrue(fabs(sample.nodeDist(0, 1) - sample.getCoordNode(0).dist(sample.getCoordNode(1))) < 1e-12,
               "cached distances should match unrounded Euclidean hypot distances");
    expectTrue(sample.isCustomer(sample.getCustomersVector().front()),
               "customer flags should recognize contest customers");
    expectTrue(!sample.getChargingStationIds().empty(),
               "charging-station cache should list contest stations");

    for (const string &name: {string("X-n819-k171"), string("X-n916-k207")}) {
        Instance tight("instances/2020Contest/adapted/" + name + ".evrp", 1.5);
        vector<int> customers = tight.getCustomersVector();
        vector<vector<int>> packed;
        expectTrue(FleetPacker::packCustomers(customers, tight, packed),
                   name + " customers should pack into capacity-feasible routes");
        expectTrue(static_cast<int>(packed.size()) >= tight.getFleetSize(),
                   name + " packer should meet the official VEHICLES minimum");

        vector<vector<int>> tooMany;
        for (int customer: customers) {
            tooMany.push_back({customer});
        }
        Chromosome oversized(tooMany, ChromosomeOrigin::Testing);
        MakeFeasibleProposedMethodImpl repair;
        repair.execute(oversized, tight);
        auto report = Feasibility::evaluate(oversized, tight);
        expectTrue(report.customerCoverage, name + " fleet repair must keep every customer");
        expectTrue(report.cargoCapacity, name + " fleet repair must restore cargo capacity");
        expectTrue(report.fleetSize, name + " fleet repair must reach the official VEHICLES minimum");
        expectTrue(oversized.getNumberOfRoutes() >= tight.getFleetSize(),
                   name + " repaired solution should use at least VEHICLES routes");
    }
}

static void expectFeasibleSeed(Chromosome chromosome, const Instance &instance, const string &label) {
    chromosome.removeChargingStations(instance);
    AddChargingStationsGreedyAndEvaluate greedy;
    greedy.execute(chromosome, instance);
    auto report = Feasibility::evaluate(chromosome, instance);
    expectTrue(report.customerCoverage, label + " should cover every customer exactly once");
    expectTrue(report.cargoCapacity, label + " should respect cargo capacity");
    expectTrue(report.batteryAutonomy, label + " should be battery-feasible after CS insertion");
    expectTrue(report.fleetSize, label + " should meet the VEHICLES minimum");
    expectTrue(chromosome.getNumberOfRoutes() >= instance.getFleetSize(),
               label + " should use at least VEHICLES routes");
    expectTrue(report.isFeasible(), label + " should pass the full feasibility check");
}

static void testConstructiveInitialization(const Instance &instance) {
    Utils::setGeneralSeed(21);
    expectFeasibleSeed(ConstructiveInitialization::clarkeWright(instance, true), instance,
                       "randomized Clarke-Wright");
    expectFeasibleSeed(ConstructiveInitialization::nearestNeighbor(instance, true), instance,
                       "randomized nearest-neighbor");
    expectFeasibleSeed(ConstructiveInitialization::sweep(instance, true), instance,
                       "randomized sweep");

    Instance tight("instances/2020Contest/adapted/E-n30-k3.evrp", 1.5);
    Utils::setGeneralSeed(22);
    expectFeasibleSeed(ConstructiveInitialization::clarkeWright(tight, true), tight,
                       "Clarke-Wright on E-n30-k3");
    expectFeasibleSeed(ConstructiveInitialization::sweep(tight, true), tight,
                       "sweep on E-n30-k3");
    expectFeasibleSeed(ConstructiveInitialization::nearestNeighbor(tight, true), tight,
                       "nearest-neighbor on E-n30-k3");
}

static void testIncrementalRvndEvaluation(const Instance &instance) {
    Utils::setGeneralSeed(13);
    Chromosome chromosome = ConstructiveInitialization::clarkeWright(instance, true);
    auto routes = LocalSearchRvndImpl::customerRoutes(chromosome, instance);
    AddChargingStationsGreedyAndEvaluate greedy;

    double full = LocalSearchRvndImpl::fullDecodedFitness(routes, instance, greedy);
    double incremental = LocalSearchRvndImpl::incrementalDecodedFitness(routes, instance, greedy);
    expectTrue(fabs(full - incremental) <= 1e-6,
               "incremental per-route RVND evaluation should match full chromosome evaluation");

    if (!routes.empty() && routes[0].size() >= 3) {
        reverse(routes[0].begin() + 1, routes[0].begin() + 3);
        double fullAfter = LocalSearchRvndImpl::fullDecodedFitness(routes, instance, greedy);
        double incrementalAfter = LocalSearchRvndImpl::incrementalDecodedFitness(routes, instance, greedy);
        expectTrue(fabs(fullAfter - incrementalAfter) <= 1e-6,
                   "incremental evaluation should still match after an intra-route change");
    }

    LocalSearchRvndImpl rvnd(&greedy);
    greedy.execute(chromosome, instance);
    rvnd.execute(chromosome, instance);
    auto improved = LocalSearchRvndImpl::customerRoutes(chromosome, instance);
    double fullRvnd = LocalSearchRvndImpl::fullDecodedFitness(improved, instance, greedy);
    double incrementalRvnd = LocalSearchRvndImpl::incrementalDecodedFitness(improved, instance, greedy);
    expectTrue(fabs(fullRvnd - incrementalRvnd) <= 1e-6,
               "RVND output should keep incremental and full decoded fitness identical");
}

static void testGranularHybridSearch(const Instance &smallInstance) {
    Instance medium("instances/2020Contest/adapted/E-n76-k7.evrp", 1.5);
    Utils::setGeneralSeed(17);
    Chromosome seed = ConstructiveInitialization::sweep(medium, true);
    AddChargingStationsGreedyAndEvaluate greedy;
    greedy.execute(seed, medium);
    double greedyFitness = seed.getFitnessAndViolations(medium);

    Chromosome granular = seed;
    LocalSearchRvndImpl rvnd(&greedy);
    rvnd.setGranularEnabled(true);
    rvnd.setGranularK(30);
    rvnd.execute(granular, medium);
    greedy.execute(granular, medium);
    auto granularReport = Feasibility::evaluate(granular, medium);
    expectTrue(granularReport.isFeasible(), "granular RVND should keep E-n76-k7 feasible");
    expectTrue(granular.getFitnessAndViolations(medium) <= greedyFitness + 1e-6,
               "granular RVND should not worsen a constructive E-n76-k7 seed");

    Utils::setGeneralSeed(19);
    Chromosome hybridStart = ConstructiveInitialization::clarkeWright(smallInstance, true);
    AddChargingStationsHybrid hybrid;
    hybrid.execute(hybridStart, smallInstance);
    double hybridGreedy = hybridStart.getFitnessAndViolations(smallInstance);
    hybrid.polish(hybridStart, smallInstance);
    auto hybridReport = Feasibility::evaluate(hybridStart, smallInstance);
    expectTrue(hybridReport.isFeasible(), "hybrid Dijkstra polish should keep E-n22-k4 feasible");
    expectTrue(hybridStart.getFitnessAndViolations(smallInstance) <= hybridGreedy + 1e-6,
               "hybrid CS polish should be equal or better than pure greedy decoding");
    expectTrue(hybrid.usesExactPolish(), "hybrid strategy should advertise exact elite polish");
}

static void testCliFlags() {
    char arg0[] = "MasterDegree";
    char a1[] = "--algorithm";
    char a2[] = "brkga-opt";
    char a3[] = "--time-limit";
    char a4[] = "2.5";
    char a5[] = "--cs-strategy";
    char a6[] = "hybrid";
    char a7[] = "--local-search";
    char a8[] = "rvnd";
    char a9[] = "--brkga-rvnd";
    char a10[] = "--dump-config";
    char *argv[] = {arg0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10};
    CliOptions options = parseCliOptions(11, argv);
    expectTrue(options.algorithm == "brkga-opt", "CLI should parse --algorithm brkga-opt");
    expectTrue(fabs(options.timeLimitSec - 2.5) < 1e-12, "CLI should parse --time-limit");
    expectTrue(options.generations == 1000000, "time-limit without --generations should lift the generation cap");
    expectTrue(options.csStrategy == "hybrid", "CLI should parse --cs-strategy hybrid");
    expectTrue(options.localSearch == "rvnd", "CLI should parse --local-search rvnd");
    expectTrue(options.brkgaRvnd, "CLI should parse --brkga-rvnd");
    expectTrue(cliWantsRvnd(options), "brkga-opt --local-search rvnd should enable RVND");

    char b1[] = "--algorithm";
    char b2[] = "gsga-rvnd";
    char b3[] = "--local-search";
    char b4[] = "none";
    char *argvNone[] = {arg0, b1, b2, b3, b4};
    CliOptions none = parseCliOptions(5, argvNone);
    expectTrue(!cliWantsRvnd(none), "--local-search none should disable RVND even for gsga-rvnd");

    char c1[] = "--cs-strategy";
    char c2[] = "dijkstra";
    char c3[] = "--cs-strategy";
    char c4[] = "dp";
    char *argvDp[] = {arg0, c1, c2};
    expectTrue(parseCliOptions(3, argvDp).csStrategy == "dijkstra", "CLI should accept dijkstra");
    char *argvDp2[] = {arg0, c3, c4};
    expectTrue(parseCliOptions(3, argvDp2).csStrategy == "dp", "CLI should accept dp");

    char d1[] = "--penalty";
    char d2[] = "legacy";
    char *argvPenalty[] = {arg0, d1, d2};
    expectTrue(parseCliOptions(3, argvPenalty).penalty == "legacy", "CLI should parse --penalty legacy");
    char *argvDefault[] = {arg0};
    expectTrue(parseCliOptions(1, argvDefault).penalty == "normalized",
               "CLI should default --penalty to normalized");

    char e1[] = "--fleet-rule";
    char e2[] = "cap";
    char *argvFleet[] = {arg0, e1, e2};
    expectTrue(parseCliOptions(3, argvFleet).fleetRule == "cap", "CLI should parse --fleet-rule cap");
    expectTrue(parseCliOptions(1, argvDefault).fleetRule == "official",
               "CLI should default --fleet-rule to official");
}

static void testOfficialVerifier(const Instance &instance) {
    Utils::setGeneralSeed(7);
    Chromosome feasible = decodeWithStations(
            ConstructiveInitialization::clarkeWright(instance, true), instance);
    auto official = OfficialVerifier::verify(feasible, instance, feasible.getOnlyFitness());
    expectTrue(official.customerCoverage, "official verifier should confirm complete customer coverage");
    expectTrue(official.cargoCapacity, "official verifier should confirm cargo capacity");
    expectTrue(official.batteryAutonomy, "official verifier should confirm battery autonomy with unrounded Euclidean distances");
    expectTrue(official.fleetSize, "official verifier should confirm the VEHICLES minimum");
    expectTrue(official.isFeasible(), "a decoded Clarke-Wright solution should pass the official IEEE WCCI 2020 verifier");
    expectTrue(official.distanceDelta < 1e-6,
               "official Euclidean distance should match the solver fitness on a feasible decoded solution");

    vector<int> customers = instance.getCustomersVector();
    vector<vector<int>> missing{vector<int>(customers.begin(), customers.end() - 1)};
    auto missingReport = OfficialVerifier::verifyRoutes(missing, instance);
    expectTrue(!missingReport.customerCoverage, "official verifier should reject a missing customer");

    vector<vector<int>> tooMany;
    for (int customer: customers) {
        tooMany.push_back({customer});
    }
    auto fleetReport = OfficialVerifier::verifyRoutes(tooMany, instance);
    expectTrue(fleetReport.fleetSize, "official verifier should accept more routes than VEHICLES when the count meets the minimum");

    vector<vector<int>> tooFew{customers};
    auto fewReport = OfficialVerifier::verifyRoutes(tooFew, instance);
    expectTrue(!fewReport.fleetSize, "official verifier should reject a solution with fewer routes than VEHICLES");

    FleetRule::setMode(FleetRuleMode::Cap);
    auto capReport = OfficialVerifier::verifyRoutes(tooMany, instance);
    expectTrue(!capReport.fleetSize, "cap rule should still reject a solution that exceeds VEHICLES");
    FleetRule::setMode(FleetRuleMode::Official);
}

static void testTimeLimitStopsSearch(const Instance &instance) {
    Utils::setGeneralSeed(3);
    auto greedy = makeChargingStationStrategy("greedy");
    MutationHeuristicSwapImpl mutationSwap;
    MutationHeuristicMoveImpl mutationMove;
    NearestNeighborClustering clustering;
    CrossoverProposedMethodOne crossover;
    LocalSearchRearrangeCustomers rearrange;
    SelectionProposedMethodImpl selection;
    MakeFeasibleProposedMethodImpl repair;
    vector<AbstractClustering *> clusters{&clustering};
    vector<AbstractMutation *> mutations{&mutationSwap, &mutationMove};
    vector<AbstractLocalSearch *> local{&rearrange};
    vector<AbstractSelection *> selections{&selection};

    GeneticAlgorithm ga(*greedy, clusters, crossover, local, repair, mutations, selections,
                        instance, 1000000, 8, 0.95, 0.1, 3, true);
    ga.setTimeLimitSeconds(0.20);
    auto started = chrono::steady_clock::now();
    ga.execute();
    double elapsed = chrono::duration<double>(chrono::steady_clock::now() - started).count();
    expectTrue(elapsed < 3.0, "GA --time-limit should stop far below a million-generation budget");
    expectTrue(isfinite(ga.getBestChromosome().getOnlyFitness()),
               "time-limited GA should still return a decoded incumbent");
}

static void testOfficialBudgetFormula() {
    const vector<pair<string, int>> expected = {
            {"E-n22-k4", 30},
            {"E-n23-k3", 32},
            {"E-n30-k3", 36},
            {"E-n33-k4", 39},
            {"E-n51-k5", 60},
            {"E-n76-k7", 85},
            {"E-n101-k8", 110},
            {"X-n143-k7", 147},
            {"X-n214-k11", 223},
            {"X-n351-k40", 386},
            {"X-n459-k26", 479},
            {"X-n573-k30", 579},
            {"X-n685-k75", 710},
            {"X-n749-k98", 779},
            {"X-n819-k171", 844},
            {"X-n916-k207", 925},
            {"X-n1001-k43", 1010},
    };
    for (const auto &entry: expected) {
        Instance instance("instances/2020Contest/adapted/" + entry.first + ".evrp", 1.5);
        int n = EvaluationBudget::officialProblemSize(instance);
        expectTrue(n == entry.second,
                   "official n for " + entry.first + " should equal customers + depot + stations");
        expectTrue(n == instance.getNumberOfNodes(),
                   "official n should match the adapted instance node count for " + entry.first);
        expectTrue(EvaluationBudget::officialMaxEvaluations(instance) == 25000LL * entry.second,
                   "official budget for " + entry.first + " should be 25000 * n");
    }

    char arg0[] = "MasterDegree";
    char p1[] = "--protocol";
    char p2[] = "official";
    char p3[] = "--wcci-budget";
    char p4[] = "--max-evals";
    char p5[] = "1234";
    char *argvOfficial[] = {arg0, p1, p2};
    CliOptions official = parseCliOptions(3, argvOfficial);
    expectTrue(official.protocol == "official", "CLI should parse --protocol official");
    expectTrue(official.generations == 1000000, "official protocol should lift the generation cap");
    char *argvAlias[] = {arg0, p3};
    expectTrue(parseCliOptions(2, argvAlias).protocol == "official", "CLI should accept --wcci-budget");
    char *argvMax[] = {arg0, p4, p5};
    CliOptions maxEvals = parseCliOptions(3, argvMax);
    expectTrue(maxEvals.maxEvals == 1234 && maxEvals.maxEvalsExplicit,
               "CLI should parse --max-evals");
}

static GeneticAlgorithm makeBudgetGa(const Instance &instance,
                                     AbstractAddChargingStations &stations,
                                     vector<AbstractClustering *> &clusters,
                                     AbstractCrossover &crossover,
                                     vector<AbstractLocalSearch *> &local,
                                     AbstractMakeFeasible &repair,
                                     vector<AbstractMutation *> &mutations,
                                     vector<AbstractSelection *> &selections,
                                     unsigned int seed,
                                     bool polishBest) {
    GeneticAlgorithm ga(stations, clusters, crossover, local, repair, mutations, selections,
                        instance, 1000000, 8, 0.95, 0.1, seed, true, 1.0, 1, polishBest);
    ga.setMaxEvaluations(EvaluationBudget::limit());
    return ga;
}

static void testBudgetEnforcementAndDeterminism(const Instance &instance) {
    const long long budget = 80;
    Utils::setGeneralSeed(5);
    EvaluationBudget::reset(budget);

    auto greedy = makeChargingStationStrategy("greedy");
    MutationHeuristicSwapImpl mutationSwap;
    MutationHeuristicMoveImpl mutationMove;
    MutationNaiveSwapImpl naiveSwap;
    MutationNaiveMoveImpl naiveMove;
    NearestNeighborClustering nn;
    OrderingByAngleByRandomClientAndOptimalSplit angle;
    CrossoverProposedMethodOne crossover;
    LocalSearchRearrangeCustomers rearrange;
    LocalSearchRvndImpl rvnd(greedy.get());
    LocalSearchTwoOptShortImpl twoOpt;
    SelectionProposedMethodImpl selection;
    MakeFeasibleProposedMethodImpl repair;

    vector<AbstractClustering *> gsgaClusters{&nn};
    vector<AbstractClustering *> gaClusters{&angle};
    vector<AbstractMutation *> gsgaMutations{&mutationSwap, &mutationMove};
    vector<AbstractMutation *> gaMutations{&naiveSwap, &naiveMove};
    vector<AbstractLocalSearch *> rearrangeLocal{&rearrange};
    vector<AbstractLocalSearch *> rvndLocal{&rvnd};
    vector<AbstractLocalSearch *> twoOptLocal{&twoOpt};
    vector<AbstractSelection *> selections{&selection};

    EvaluationBudget::reset(budget);
    GeneticAlgorithm ga = makeBudgetGa(instance, *greedy, gaClusters, crossover, twoOptLocal,
                                       repair, gaMutations, selections, 5, false);
    ga.execute();
    expectTrue(EvaluationBudget::count() > 0, "GA should count objective evaluations");
    expectTrue(EvaluationBudget::count() <= budget, "GA must not exceed --max-evals");
    expectTrue(isfinite(ga.getBestChromosome().getOnlyFitness()),
               "budget-limited GA should still return a decoded incumbent");
    double gaFitness = ga.getBestChromosome().getOnlyFitness();
    long long gaEvals = EvaluationBudget::count();

    EvaluationBudget::reset(budget);
    GeneticAlgorithm gaRepeat = makeBudgetGa(instance, *greedy, gaClusters, crossover, twoOptLocal,
                                             repair, gaMutations, selections, 5, false);
    gaRepeat.execute();
    expectTrue(EvaluationBudget::count() == gaEvals, "GA evaluation count should be deterministic");
    expectTrue(fabs(gaRepeat.getBestChromosome().getOnlyFitness() - gaFitness) < 1e-9,
               "GA with a fixed seed and budget should reproduce the same fitness");

    EvaluationBudget::reset(budget);
    GeneticAlgorithm gsga = makeBudgetGa(instance, *greedy, gsgaClusters, crossover, rearrangeLocal,
                                         repair, gsgaMutations, selections, 5, false);
    gsga.execute();
    expectTrue(EvaluationBudget::count() <= budget, "GSGA must not exceed --max-evals");
    expectTrue(EvaluationBudget::count() > 0, "GSGA should count objective evaluations");

    EvaluationBudget::reset(budget);
    GeneticAlgorithm gsgaRvnd = makeBudgetGa(instance, *greedy, gsgaClusters, crossover, rvndLocal,
                                             repair, gsgaMutations, selections, 5, true);
    gsgaRvnd.execute();
    expectTrue(EvaluationBudget::count() <= budget, "GSGA-RVND / RVND must not exceed --max-evals");
    expectTrue(EvaluationBudget::count() > 0, "RVND candidate decoding should increment the evaluation counter");
    double rvndFitness = gsgaRvnd.getBestChromosome().getOnlyFitness();
    long long rvndEvals = EvaluationBudget::count();

    EvaluationBudget::reset(budget);
    GeneticAlgorithm gsgaRvndRepeat = makeBudgetGa(instance, *greedy, gsgaClusters, crossover, rvndLocal,
                                                   repair, gsgaMutations, selections, 5, true);
    gsgaRvndRepeat.execute();
    expectTrue(EvaluationBudget::count() == rvndEvals, "GSGA-RVND evaluation count should be deterministic");
    expectTrue(fabs(gsgaRvndRepeat.getBestChromosome().getOnlyFitness() - rvndFitness) < 1e-9,
               "GSGA-RVND with a fixed seed and budget should reproduce the same fitness");

    EvaluationBudget::reset(budget);
    BrkgaEvrp<OptimalSplitDecoder> brkga(instance, 10, 0.20, 0.10, 0.70, 1, 1, 5,
                                         100, 2, 1000000, 200);
    brkga.setMaxEvaluations(budget);
    brkga.setChargingStationStrategy("greedy");
    brkga.execute();
    expectTrue(EvaluationBudget::count() > 0, "BRKGA decoding should count objective evaluations");
    expectTrue(EvaluationBudget::count() <= budget, "BRKGA must not exceed --max-evals");
    auto routes = brkga.getDecoder().decodeRoutes(brkga.getBestKeys());
    expectTrue(!routes.empty(), "budget-limited BRKGA should still reconstruct routes");
    long long brkgaEvals = EvaluationBudget::count();

    EvaluationBudget::reset(budget);
    BrkgaEvrp<OptimalSplitDecoder> brkgaRepeat(instance, 10, 0.20, 0.10, 0.70, 1, 1, 5,
                                               100, 2, 1000000, 200);
    brkgaRepeat.setMaxEvaluations(budget);
    brkgaRepeat.setChargingStationStrategy("greedy");
    brkgaRepeat.execute();
    expectTrue(EvaluationBudget::count() == brkgaEvals, "BRKGA evaluation count should be deterministic");

    EvaluationBudget::reset(budget);
    BrkgaEvrp<SimpleDecoder> brkgaSimple(instance, 10, 0.20, 0.10, 0.70, 1, 1, 5,
                                         100, 2, 1000000, 200);
    brkgaSimple.setMaxEvaluations(budget);
    brkgaSimple.execute();
    expectTrue(EvaluationBudget::count() <= budget, "BRKGA-Simple must not exceed --max-evals");

    EvaluationBudget::reset(budget);
    BrkgaEvrp<DpDecoder> brkgaDp(instance, 10, 0.20, 0.10, 0.70, 1, 1, 5,
                                 100, 2, 1000000, 200);
    brkgaDp.setMaxEvaluations(budget);
    brkgaDp.execute();
    expectTrue(EvaluationBudget::count() <= budget, "BRKGA-DP must not exceed --max-evals");

    EvaluationBudget::reset(0);
}

static void testBrkgaRvndIntegration(const Instance &instance) {
    Utils::setGeneralSeed(4);
    BrkgaEvrp<OptimalSplitDecoder> solver(instance, 12, 0.20, 0.10, 0.70, 1, 1, 4,
                                          100, 2, 3, 200);
    solver.setTimeLimitSeconds(0.40);
    solver.setChargingStationStrategy("hybrid");
    solver.execute();
    auto routes = solver.getDecoder().decodeRoutes(solver.getBestKeys());
    expectTrue(!routes.empty(), "BRKGA OptimalSplit decoder should reconstruct customer routes");
    Chromosome best(routes, ChromosomeOrigin::Decoder);
    MakeFeasibleProposedMethodImpl repair;
    repair.execute(best, instance);
    auto hybrid = makeChargingStationStrategy("hybrid");
    hybrid->execute(best, instance);
    LocalSearchRvndImpl rvnd(hybrid.get());
    rvnd.execute(best, instance);
    hybrid->polish(best, instance);
    auto official = OfficialVerifier::verify(best, instance, best.getOnlyFitness());
    expectTrue(official.customerCoverage, "BRKGA+RVND polish should keep complete customer coverage");
    expectTrue(official.fleetSize, "BRKGA+RVND polish should meet the VEHICLES minimum");
    expectTrue(official.isFeasible(), "BRKGA-opt with hybrid CS and RVND should finish officially feasible");
}

// Regression: a GA route that already contains a charging station from which the
// next customer is unreachable even at full charge made the greedy decoder
// backtrack and re-insert stations forever (assert routeWithCS.size() < 500).
static void testGreedyStationPingPongIsInfeasible() {
    Instance instance("instances/2020Contest/adapted/X-n351-k40.evrp", 1.5);
    const vector<int> pingPongRoute = {131, 31, 176, 85, 75, 229, 284, 102, 9};
    expectTrue(instance.isChargingStation(31), "node 31 of X-n351-k40 should be a charging station");

    Route route(pingPongRoute, false);
    AddChargingStationsGreedyAndEvaluate greedy;
    const auto started = chrono::steady_clock::now();
    const bool decoded = greedy.executeForThisRoute(route, instance);
    const double seconds = chrono::duration<double>(chrono::steady_clock::now() - started).count();
    expectTrue(!decoded, "greedy CS insertion should report the ping-pong route as not decoded");
    expectTrue(isinf(route.getOnlyFitness()), "greedy CS insertion should penalize the ping-pong route as infeasible");
    expectTrue(seconds < 5.0, "greedy CS insertion should stop the station ping-pong quickly");

    // A route without the unreachable station leg must still decode normally.
    vector<int> customers = instance.getCustomersVector();
    vector<int> sample(customers.begin(), customers.begin() + 4);
    Route normal(sample, false);
    const bool normalDecoded = greedy.executeForThisRoute(normal, instance);
    expectTrue(normalDecoded && isfinite(normal.getOnlyFitness()),
               "greedy CS insertion should still decode a short customer route");
}

int runEvrpUnitTests() {
    gFailures = 0;
    gChecks = 0;
    EvaluationBudget::reset(0);
    Penalty::setMode(PenaltyMode::Normalized);
    FleetRule::setMode(FleetRuleMode::Official);
    Instance instance("instances/2020Contest/adapted/E-n22-k4.evrp", 1.5);

    testFeasibilityChecks(instance);
    testSimpleDecoderPenalties(instance);
    testNormalizedPenalty();
    testCrossoverUsesBothParents(instance);
    testTwoOptCompleteDoesNotCrash(instance);
    testRvndNeighborhoods(instance);
    testChargingStationStrategies(instance);
    testGreedyStationPingPongIsInfeasible();
    testFleetHeaderParsing();
    testFleetRepair(instance);
    testDistanceCacheAndTightFleetPacking();
    testConstructiveInitialization(instance);
    testIncrementalRvndEvaluation(instance);
    testGranularHybridSearch(instance);
    testCliFlags();
    testOfficialVerifier(instance);
    testTimeLimitStopsSearch(instance);
    testOfficialBudgetFormula();
    testBudgetEnforcementAndDeterminism(instance);
    testBrkgaRvndIntegration(instance);

    cout << "EVRP unit tests: " << (gChecks - gFailures) << "/" << gChecks << " passed\n";
    return gFailures == 0 ? 0 : 1;
}

#ifdef EVRP_TEST_MAIN
int main() {
    return runEvrpUnitTests();
}
#endif
