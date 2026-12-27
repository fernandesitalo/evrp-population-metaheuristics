//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_GENETICALGORITHM_H
#define MASTERDEGREE_GENETICALGORITHM_H

#include "../strategies-pieces/add-charging-stations/AbstractAddChargingStations.h"
#include "../strategies-pieces/clustering/AbstractClustering.h"
#include "../strategies-pieces/balancing/AbstractBalancing.h"
#include "../strategies-pieces/crossover/AbstractCrossover.h"
#include "../strategies-pieces/local-search/AbstractLocalSearch.h"
#include "../strategies-pieces/selection/AbstractSelection.h"
#include "../strategies-pieces/make-feasible/AbstractMakeFeasible.h"
#include "../strategies-pieces/mutation/AbstractMutation.h"

#include <chrono>

using namespace std;

class GeneticAlgorithm {

private:

    AbstractAddChargingStations& addChargingStations;

    vector<AbstractClustering*> &clusterMethods;
    vector<AbstractClustering*>::iterator clusteringIt;

    AbstractCrossover &crossover;

    vector<AbstractLocalSearch*> &localSearchMethods;
    vector<AbstractLocalSearch*>::iterator localSearchIt;

    vector<AbstractMutation*> &mutationsMethods;
    vector<AbstractMutation*>::iterator mutationIt;

    vector<AbstractSelection*> &selectionsMethods;
    vector<AbstractSelection*>::iterator selectionIt;


    AbstractMakeFeasible &makeFeasible;
    Instance instance;
    vector<Chromosome> population;
    int maxGenerations{};

    int generationCount;
    int popSize;
    double crossoverRate;
    double mutationRate;
    unsigned int seed;

    Chromosome bestGlobalChromosome;
    bool bestGlobalHasChanged;
    bool repairFeasibility;
    double localSearchRate;
    int localSearchPeriod;
    bool polishBest;
    bool constructiveInit;
    double constructiveFraction;
    int elitePolishPeriod;
    double timeLimitSec;
    long long maxEvaluations;

private:
    void generateInitialPopulation(const std::chrono::steady_clock::time_point &started);
    void geneticManipulation();
    void localSearchOfAllChromosomes();
    void addChargingStationsOfAllChromosomes();
    void updateBestChromosome();
    void executeLocalSearch(Chromosome &chromosome);
    Chromosome executeMutation(Chromosome &chromosome);
    Chromosome executeClustering();
    Chromosome executeConstructive(int index);
    void polishElite();
    string getStrategiesPiecesStringList() const;
    void loggerParameters() const;

public:


    GeneticAlgorithm(AbstractAddChargingStations &addChargingStations, vector<AbstractClustering *> &clusterMethods,
                     AbstractCrossover &crossover, vector<AbstractLocalSearch *> &localSearchMethods,
                     AbstractMakeFeasible &makeFeasible, vector<AbstractMutation *> &mutations,
                     vector<AbstractSelection *> &selections, Instance instance, int maxGenerations, int popSize,
                     double crossoverRate, double mutationRate, unsigned int seed,
                     bool repairFeasibility = false, double localSearchRate = 1.0,
                     int localSearchPeriod = 1, bool polishBest = false);

    void setConstructiveInitialization(bool enabled, double fraction = 0.50);
    void setElitePolishPeriod(int period);
    void setTimeLimitSeconds(double seconds);
    void setMaxEvaluations(long long maxEvaluations);
    bool budgetExhausted() const;
    bool timeLimitReached(const std::chrono::steady_clock::time_point &started) const;


    void execute();
    Chromosome getBestChromosome();
    void reset();

    void executeLocalSearch(Chromosome &chromosome, int idx);

    void executeSelection();
};


#endif //MASTERDEGREE_GENETICALGORITHM_H
