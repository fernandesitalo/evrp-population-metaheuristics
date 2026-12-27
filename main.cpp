#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

#include "commons/Instance.h"
#include "commons/Feasibility.h"
#include "commons/OfficialVerifier.h"
#include "commons/CliOptions.h"
#include "commons/EvaluationBudget.h"
#include "commons/FleetRule.h"
#include "commons/Penalty.h"
#include "commons/Utils.h"
#include "strategies-pieces/clustering/NearestNeighborClustering.h"
#include "strategies-pieces/clustering/HierarchicalClustering.h"
#include "strategies-pieces/clustering/OrderingByAngleByRandomClientAndOptimalSplit.h"
#include "strategies-pieces/balancing/BalancingStrategyProposedMethodImpl.h"
#include "strategies-pieces/crossover/CrossoverProposedMethodOne.h"
#include "strategies-pieces/local-search/LocalSearchTwoOptCompleteImpl.h"
#include "strategies-pieces/mutation/MutationHeuristicSwapImpl.h"
#include "strategies-pieces/mutation/MutationNaiveSwapImpl.h"
#include "strategies-pieces/mutation/MutationNaiveMoveImpl.h"
#include "strategies-pieces/mutation/MutationHeuristicMoveImpl.h"
#include "strategies-pieces/selection/SelectionProposedMethodImpl.h"
#include "strategies-pieces/make-feasible/MakeFeasibleProposedMethodImpl.h"
#include "genetic-algorithm/GeneticAlgorithm.h"
#include "strategies-pieces/add-charging-stations/AddChargingStationsDynamicProgramming.h"
#include "strategies-pieces/selection/SelectionElitismImpl.h"
#include "strategies-pieces/clustering/ShuffleAndOptimalSplitImpl.h"
#include "tests/EvrpUnitTests.h"
#include "brkga/decoders/SimpleDecoder.h"
#include "brkga/BrkgaEvrp.h"
#include "brkga/decoders/DpDecoder.h"
#include "brkga/decoders/OptimalSplitDecoder.h"
#include "strategies-pieces/mutation/with-charging-stations/MutationHeuristicRemoveCS.h"
#include "strategies-pieces/local-search/LocalSearchRearrangeCustomers.h"
#include "strategies-pieces/mutation/with-charging-stations/MutationHeuristicAddCS.h"
#include "strategies-pieces/local-search/LocalSearchTwoOptShortImpl.h"
#include "strategies-pieces/add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"
#include "strategies-pieces/add-charging-stations/ChargingStationStrategy.h"
#include "strategies-pieces/local-search/LocalSearchRvndImpl.h"
#include <chrono>
#include <memory>

namespace fs = std::filesystem;
using namespace std;

int brkgaMain(const Instance &instance, const CliOptions &config, const string &csStrategy, bool useRvnd);
int gsgaMain(const Instance &instance, const CliOptions &config, const string &csStrategy, bool useRvnd);
int gsgaRvndMain(const Instance &instance, const CliOptions &config, const string &csStrategy,
                 bool constructiveInit, double constructiveFraction,
                 bool granularEnabled, int granularK);
int gaMain(const Instance &instance, const CliOptions &config, const string &csStrategy, bool useRvnd);

static vector<string> listContestInstances() {
    const vector<string> directories = {
            "instances/2020Contest/adapted",
            "../instances/2020Contest/adapted",
            "../../instances/2020Contest/adapted"
    };
    for (const auto &directory: directories) {
        if (!fs::exists(directory) || !fs::is_directory(directory)) {
            continue;
        }
        vector<string> instances;
        for (const auto &entry: fs::directory_iterator(directory)) {
            if (entry.path().extension() == ".evrp") {
                instances.push_back(entry.path().string());
            }
        }
        sort(instances.begin(), instances.end());
        if (!instances.empty()) {
            return instances;
        }
    }
    throw std::runtime_error("could not find instances/2020Contest/adapted");
}

static void dumpConfig(const CliOptions &config) {
    cout << "algorithm " << config.algorithm << "\n";
    cout << "instance " << config.instancePath << "\n";
    cout << "seed " << config.seed << "\n";
    cout << "generations " << config.generations << "\n";
    cout << "time_limit " << config.timeLimitSec << "\n";
    cout << "max_evals " << config.maxEvals << "\n";
    cout << "protocol " << config.protocol << "\n";
    cout << "penalty " << config.penalty << "\n";
    cout << "fleet_rule " << config.fleetRule << "\n";
    cout << "population " << config.population << "\n";
    cout << "cs_strategy " << config.csStrategy << "\n";
    cout << "local_search " << config.localSearch << "\n";
    cout << "brkga_rvnd " << (config.brkgaRvnd ? "yes" : "no") << "\n";
    cout << "dump_solution " << config.dumpSolutionPath << "\n";
    cout << "verify_solution " << config.verifySolutionPath << "\n";
}

static int verifySolutionFile(const CliOptions &config) {
    Instance instance(config.instancePath, 1.5);
    Chromosome solution = OfficialVerifier::loadSolution(config.verifySolutionPath, instance);
    auto official = OfficialVerifier::verify(solution, instance);
    if (!official.batteryAutonomy) {
        auto addChargingStations = makeChargingStationStrategy("greedy");
        addChargingStations->execute(solution, instance);
        official = OfficialVerifier::verify(solution, instance, solution.getOnlyFitness());
    }
    cout << "OFFICIAL_FEASIBLE " << (official.isFeasible() ? "yes" : "no") << "\n";
    cout << "OFFICIAL_DISTANCE " << official.officialDistance << "\n";
    cout << "OFFICIAL_ROUTES " << official.usedVehicles << "\n";
    cout << "FLEET_LIMIT " << instance.getFleetSize() << "\n";
    cout << "OFFICIAL_MESSAGE " << official.message << "\n";
    return official.isFeasible() ? 0 : 2;
}

static long long resolveMaxEvaluations(const CliOptions &config, const Instance &instance) {
    if (config.maxEvalsExplicit) {
        return config.maxEvals;
    }
    if (config.protocol == "official") {
        return EvaluationBudget::officialMaxEvaluations(instance);
    }
    return 0;
}

static double resolveTimeLimitSeconds(const CliOptions &config) {
    // Official / evaluation-budget runs must not be cut short by the fast 2s-8s clocks.
    if (config.protocol == "official" || config.maxEvalsExplicit) {
        return 0.0;
    }
    return config.timeLimitSec;
}

static int runAlgorithm(const CliOptions &config, const string &instancePath) {
    Instance instance(instancePath, 1.5);
    Utils::setGeneralSeed(config.seed);
    Penalty::setMode(config.penalty);
    FleetRule::setMode(config.fleetRule);
    EvaluationBudget::reset(resolveMaxEvaluations(config, instance));

    string csStrategy = config.csStrategy;
    if (config.algorithm == "gsga-rvnd" && !config.csStrategyExplicit) {
        csStrategy = "hybrid";
    }
    if (csStrategy != "greedy" && csStrategy != "dijkstra" && csStrategy != "dp" && csStrategy != "hybrid") {
        throw std::invalid_argument("unknown charging-station strategy: " + csStrategy);
    }
    auto parseToggle = [](const string &value, bool autoValue, const string &flag) {
        if (value == "on" || value == "true" || value == "1") {
            return true;
        }
        if (value == "off" || value == "false" || value == "0") {
            return false;
        }
        if (value == "auto") {
            return autoValue;
        }
        throw std::invalid_argument("invalid value for " + flag + ": " + value);
    };
    bool useRvnd = cliWantsRvnd(config);
    if (config.algorithm == "gsga") {
        return gsgaMain(instance, config, csStrategy, useRvnd);
    }
    if (config.algorithm == "gsga-rvnd") {
        bool constructive = parseToggle(config.constructiveInit, instance.getCustomerSize() > 60,
                                        "--constructive-init");
        bool granular = parseToggle(config.granular, true, "--granular");
        double fraction = config.constructiveFraction;
        if (!config.constructiveFractionExplicit && instance.getCustomerSize() >= 300) {
            fraction = 1.0;
        }
        if (!useRvnd) {
            return gsgaMain(instance, config, csStrategy, false);
        }
        return gsgaRvndMain(instance, config, csStrategy, constructive,
                            fraction, granular, config.granularK);
    }
    if (config.algorithm == "ga") {
        return gaMain(instance, config, csStrategy, useRvnd);
    }
    if (config.algorithm == "brkga-simple" || config.algorithm == "brkga-dp" ||
        config.algorithm == "brkga-opt") {
        return brkgaMain(instance, config, csStrategy, useRvnd);
    }
    throw std::invalid_argument("unknown algorithm: " + config.algorithm);
}

int main(int argc, char **argv) {
    try {
        CliOptions config = parseCliOptions(argc, argv);
        if (config.help) {
            cout << cliUsage(argv[0]);
            return 0;
        }
        if (config.unitTests) {
            return runEvrpUnitTests();
        }
        if (config.dumpConfig) {
            dumpConfig(config);
            return 0;
        }
        if (!config.verifySolutionPath.empty()) {
            return verifySolutionFile(config);
        }

        fs::create_directories(config.outputDir);
        vector<string> instances = config.batch ? listContestInstances()
                                                : vector<string>{config.instancePath};

        for (const auto &instancePath: instances) {
            string instanceName = fs::path(instancePath).filename().string();
            string outputFile = config.outputDir + "/" + instanceName + "_" +
                                to_string(config.generations) + "_iterations_" +
                                to_string(config.population) + "_popSize_seed" +
                                to_string(config.seed);
            cout << "=== " << config.algorithm << " | " << instanceName
                 << " | seed " << config.seed << " ===\n";

            cout.flush();
            int savedStdout = dup(fileno(stdout));
            FILE *redirected = freopen(outputFile.c_str(), "w", stdout);
            if (redirected == nullptr) {
                cerr << "Error opening file for writing: " << outputFile << endl;
                return 1;
            }
            runAlgorithm(config, instancePath);
            fflush(stdout);
            dup2(savedStdout, fileno(stdout));
            close(savedStdout);
            clearerr(stdout);
            cout.clear();
            cout << "wrote " << outputFile << "\n";
        }
        return 0;
    } catch (const exception &ex) {
        cerr << "error: " << ex.what() << "\n";
        cout << cliUsage(argv[0]);
        return 1;
    }
}

static void printSolutionReport(const string &label, Chromosome &best, const Instance &instance,
                                double elapsedMs, const CliOptions &config) {
    best.validate(instance);
    try {
        (void) best.getOnlyFitness();
    } catch (const std::exception &) {
        auto addChargingStations = makeChargingStationStrategy("greedy");
        addChargingStations->execute(best, instance);
    }
    auto feasibility = Feasibility::evaluate(best, instance);
    auto official = OfficialVerifier::verify(best, instance, best.getOnlyFitness());
    cout << label << ": " << best.getFitnessAndViolations(instance) << "\n";
    cout << "feasible\t\t: " << (feasibility.isFeasible() ? "yes" : "no") << "\n";
    cout << "customer coverage\t: " << (feasibility.customerCoverage ? "yes" : "no") << "\n";
    cout << "capacity ok\t\t: " << (feasibility.cargoCapacity ? "yes" : "no") << "\n";
    cout << "battery ok\t\t: " << (feasibility.batteryAutonomy ? "yes" : "no") << "\n";
    cout << "fleet ok\t\t: " << (feasibility.fleetSize ? "yes" : "no") << "\n";
    cout << "number routes\t\t: " << best.getGenes().size() << "\n";
    cout << "FITNESS " << best.getOnlyFitness() << "\n";
    cout << "ROUTES " << feasibility.usedVehicles << "\n";
    cout << "FEASIBLE " << (feasibility.isFeasible() ? "yes" : "no") << "\n";
    cout << "CAPACITY " << (feasibility.cargoCapacity ? "yes" : "no") << "\n";
    cout << "BATTERY " << (feasibility.batteryAutonomy ? "yes" : "no") << "\n";
    cout << "FLEET " << (feasibility.fleetSize ? "yes" : "no") << "\n";
    cout << "FLEET_LIMIT " << instance.getFleetSize() << "\n";
    cout << "OFFICIAL_FEASIBLE " << (official.isFeasible() ? "yes" : "no") << "\n";
    cout << "OFFICIAL_DISTANCE " << official.officialDistance << "\n";
    cout << "EVALS " << EvaluationBudget::count() << "\n";
    cout << "MAX_EVALS " << EvaluationBudget::limit() << "\n";
    cout << "TIME_MS " << elapsedMs << "\n";
    if (!config.dumpSolutionPath.empty()) {
        OfficialVerifier::dumpSolution(best, instance, config.dumpSolutionPath, best.getOnlyFitness());
        cout << "DUMP_SOLUTION " << config.dumpSolutionPath << "\n";
    }
}

int gaMain(const Instance &instance, const CliOptions &config, const string &csStrategy, bool useRvnd) {

    MutationNaiveSwapImpl mutationNaiveSwap = MutationNaiveSwapImpl();
    MutationNaiveMoveImpl mutationNaiveMove = MutationNaiveMoveImpl();

    OrderingByAngleByRandomClientAndOptimalSplit orderingByAngleByRandomClientAndOptimalSplit = OrderingByAngleByRandomClientAndOptimalSplit();

    LocalSearchRearrangeCustomers localSearchRearrangeCustomers = LocalSearchRearrangeCustomers();
    LocalSearchTwoOptShortImpl localSearchTwoOptShort = LocalSearchTwoOptShortImpl();
    LocalSearchTwoOptCompleteImpl localSearchTwoOptComplete = LocalSearchTwoOptCompleteImpl();
    auto addChargingStations = makeChargingStationStrategy(csStrategy);
    LocalSearchRvndImpl localSearchRvnd(addChargingStations.get());

    SelectionProposedMethodImpl selectionProposedMethod = SelectionProposedMethodImpl();
    SelectionElitismImpl selectionElitism = SelectionElitismImpl();

    vector<AbstractClustering*> clusterApproaches;
    clusterApproaches.push_back(&orderingByAngleByRandomClientAndOptimalSplit);

    vector<AbstractMutation*> mutations;
    mutations.push_back(&mutationNaiveSwap);
    mutations.push_back(&mutationNaiveMove);

    CrossoverProposedMethodOne crossover = CrossoverProposedMethodOne();

    vector<AbstractLocalSearch*> localSearchMethods;
    if (useRvnd) {
        localSearchMethods.push_back(&localSearchRvnd);
    } else {
        localSearchMethods.push_back(&localSearchTwoOptShort);
    }

    vector<AbstractSelection*> selectionMethods;
    selectionMethods.push_back(&selectionProposedMethod);

    MakeFeasibleProposedMethodImpl makeFeasible = MakeFeasibleProposedMethodImpl();

    auto started = chrono::steady_clock::now();
    GeneticAlgorithm ga = GeneticAlgorithm(*addChargingStations,
                                           clusterApproaches, crossover, localSearchMethods,
                                           makeFeasible, mutations,
                                           selectionMethods, instance, config.generations,
                                           config.population, config.crossoverRate, config.mutationRate, config.seed,
                                           true, useRvnd ? config.rvndRate : 1.0,
                                           useRvnd ? config.rvndPeriod : 1, useRvnd);
    ga.setTimeLimitSeconds(resolveTimeLimitSeconds(config));
    ga.setMaxEvaluations(EvaluationBudget::limit());

    ga.execute();
    Chromosome best = ga.getBestChromosome();
    if (!EvaluationBudget::exhausted()) {
        addChargingStations->polish(best, instance);
    }
    double elapsedMs = chrono::duration<double, milli>(chrono::steady_clock::now() - started).count();
    printSolutionReport("improved GA", best, instance, elapsedMs, config);
    return 0;
}

int gsgaMain(const Instance &instance, const CliOptions &config, const string &csStrategy, bool useRvnd) {

    MutationHeuristicSwapImpl mutationHeuristicSwap = MutationHeuristicSwapImpl();
    MutationHeuristicMoveImpl mutationHeuristicMove = MutationHeuristicMoveImpl();

    NearestNeighborClustering nearestNeighborClustering = NearestNeighborClustering();
    OrderingByAngleByRandomClientAndOptimalSplit orderingByAngleByRandomClientAndOptimalSplit = OrderingByAngleByRandomClientAndOptimalSplit();
    HierarchicalClustering hierarchicalClustering = HierarchicalClustering();

    LocalSearchRearrangeCustomers localSearchRearrangeCustomers = LocalSearchRearrangeCustomers();
    LocalSearchTwoOptShortImpl localSearchTwoOptShort = LocalSearchTwoOptShortImpl();
    LocalSearchTwoOptCompleteImpl localSearchTwoOptComplete = LocalSearchTwoOptCompleteImpl();
    auto addChargingStations = makeChargingStationStrategy(csStrategy);
    LocalSearchRvndImpl localSearchRvnd(addChargingStations.get());

    SelectionProposedMethodImpl selectionProposedMethod = SelectionProposedMethodImpl();
    SelectionElitismImpl selectionElitism = SelectionElitismImpl();

    vector<AbstractClustering*> clusterApproaches;
    clusterApproaches.push_back(&nearestNeighborClustering);

    vector<AbstractMutation*> mutations;
    mutations.push_back(&mutationHeuristicSwap);
    mutations.push_back(&mutationHeuristicMove);

    CrossoverProposedMethodOne crossover = CrossoverProposedMethodOne();

    vector<AbstractLocalSearch*> localSearchMethods;
    if (useRvnd) {
        localSearchMethods.push_back(&localSearchRvnd);
    } else {
        localSearchMethods.push_back(&localSearchRearrangeCustomers);
    }

    vector<AbstractSelection*> selectionMethods;
    selectionMethods.push_back(&selectionProposedMethod);

    MakeFeasibleProposedMethodImpl makeFeasible = MakeFeasibleProposedMethodImpl();

    auto started = chrono::steady_clock::now();
    GeneticAlgorithm ga = GeneticAlgorithm(*addChargingStations,
                                           clusterApproaches, crossover, localSearchMethods,
                                           makeFeasible, mutations,
                                           selectionMethods, instance, config.generations,
                                           config.population, config.crossoverRate, config.mutationRate, config.seed,
                                           true, useRvnd ? config.rvndRate : 1.0,
                                           useRvnd ? config.rvndPeriod : 1, useRvnd);
    ga.setTimeLimitSeconds(resolveTimeLimitSeconds(config));
    ga.setMaxEvaluations(EvaluationBudget::limit());

    ga.execute();
    Chromosome best = ga.getBestChromosome();
    if (!EvaluationBudget::exhausted()) {
        addChargingStations->polish(best, instance);
    }
    double elapsedMs = chrono::duration<double, milli>(chrono::steady_clock::now() - started).count();
    printSolutionReport("improved GSGA", best, instance, elapsedMs, config);
    return 0;
}

int gsgaRvndMain(const Instance &instance, const CliOptions &config, const string &csStrategy,
                 bool constructiveInit, double constructiveFraction,
                 bool granularEnabled, int granularK) {

    MutationHeuristicSwapImpl mutationHeuristicSwap = MutationHeuristicSwapImpl();
    MutationHeuristicMoveImpl mutationHeuristicMove = MutationHeuristicMoveImpl();

    NearestNeighborClustering nearestNeighborClustering = NearestNeighborClustering();

    auto addChargingStations = makeChargingStationStrategy(csStrategy);
    LocalSearchRvndImpl localSearchRvnd(addChargingStations.get());
    localSearchRvnd.setGranularEnabled(granularEnabled);
    if (granularK > 0) {
        localSearchRvnd.setGranularK(granularK);
    }

    SelectionProposedMethodImpl selectionProposedMethod = SelectionProposedMethodImpl();

    vector<AbstractClustering*> clusterApproaches;
    clusterApproaches.push_back(&nearestNeighborClustering);

    vector<AbstractMutation*> mutations;
    mutations.push_back(&mutationHeuristicSwap);
    mutations.push_back(&mutationHeuristicMove);

    CrossoverProposedMethodOne crossover = CrossoverProposedMethodOne();

    vector<AbstractLocalSearch*> localSearchMethods;
    localSearchMethods.push_back(&localSearchRvnd);

    vector<AbstractSelection*> selectionMethods;
    selectionMethods.push_back(&selectionProposedMethod);

    MakeFeasibleProposedMethodImpl makeFeasible = MakeFeasibleProposedMethodImpl();

    auto started = chrono::steady_clock::now();
    GeneticAlgorithm ga = GeneticAlgorithm(*addChargingStations,
                                           clusterApproaches, crossover, localSearchMethods,
                                           makeFeasible, mutations,
                                           selectionMethods, instance, config.generations,
                                           config.population, config.crossoverRate, config.mutationRate, config.seed,
                                           true, config.rvndRate, config.rvndPeriod, true);
    ga.setConstructiveInitialization(constructiveInit, constructiveFraction);
    ga.setElitePolishPeriod(5);
    ga.setTimeLimitSeconds(resolveTimeLimitSeconds(config));
    ga.setMaxEvaluations(EvaluationBudget::limit());

    ga.execute();
    Chromosome best = ga.getBestChromosome();
    if (!EvaluationBudget::exhausted()) {
        addChargingStations->polish(best, instance);
    }
    double elapsedMs = chrono::duration<double, milli>(chrono::steady_clock::now() - started).count();
    printSolutionReport("improved GSGA-RVND", best, instance, elapsedMs, config);
    return 0;
}

template<class Decoder>
static Chromosome finishBrkgaSolution(BrkgaEvrp<Decoder> &solver, const Instance &instance,
                                      const string &csStrategy, bool useRvnd, const CliOptions &config) {
    solver.setTimeLimitSeconds(resolveTimeLimitSeconds(config));
    solver.setMaxEvaluations(EvaluationBudget::limit());
    solver.setChargingStationStrategy(csStrategy);
    solver.execute();
    auto routes = solver.getDecoder().decodeRoutes(solver.getBestKeys());
    Chromosome best(routes, ChromosomeOrigin::Decoder);
    MakeFeasibleProposedMethodImpl repair;
    repair.execute(best, instance);
    auto addChargingStations = makeChargingStationStrategy(csStrategy);
    addChargingStations->execute(best, instance);
    if (useRvnd && !EvaluationBudget::exhausted()) {
        LocalSearchRvndImpl rvnd(addChargingStations.get());
        rvnd.execute(best, instance);
        repair.execute(best, instance);
        addChargingStations->execute(best, instance);
    }
    if (!EvaluationBudget::exhausted()) {
        addChargingStations->polish(best, instance);
    }
    if (!Feasibility::coversAllCustomers(best, instance)) {
        repair.execute(best, instance);
        addChargingStations->execute(best, instance);
        if (!EvaluationBudget::exhausted()) {
            addChargingStations->polish(best, instance);
        }
    }
    return best;
}

int brkgaMain(const Instance &instance, const CliOptions &config, const string &csStrategy, bool useRvnd) {

    const double pe = 0.20;
    const double rhoe = 0.70;
    const unsigned K = 3;
    const unsigned MAXT = 2;
    const unsigned X_INTVL = 100;
    const unsigned X_NUMBER = 2;
    const unsigned RESET_AFTER = 200;

    auto started = chrono::steady_clock::now();
    Chromosome best(vector<vector<int>>{}, ChromosomeOrigin::Decoder);
    string label = "BRKGA";
    if (config.algorithm == "brkga-simple") {
        BrkgaEvrp<SimpleDecoder> solver(instance, config.population, pe, config.mutationRate, rhoe, K, MAXT, config.seed,
                                        X_INTVL, X_NUMBER, config.generations, RESET_AFTER);
        best = finishBrkgaSolution(solver, instance, csStrategy, useRvnd, config);
        label = "SimpleDecoder BRKGA";
    } else if (config.algorithm == "brkga-dp") {
        BrkgaEvrp<DpDecoder> solver(instance, config.population, pe, config.mutationRate, rhoe, K, MAXT, config.seed,
                                    X_INTVL, X_NUMBER, config.generations, RESET_AFTER);
        best = finishBrkgaSolution(solver, instance, csStrategy, useRvnd, config);
        label = "DpDecoder BRKGA";
    } else {
        BrkgaEvrp<OptimalSplitDecoder> solver(instance, config.population, pe, config.mutationRate, rhoe, K, MAXT, config.seed,
                                              X_INTVL, X_NUMBER, config.generations, RESET_AFTER);
        best = finishBrkgaSolution(solver, instance, csStrategy, useRvnd, config);
        label = "OptimalSplitDecoder BRKGA";
    }
    double elapsedMs = chrono::duration<double, milli>(chrono::steady_clock::now() - started).count();
    printSolutionReport(label, best, instance, elapsedMs, config);
    return 0;
}
