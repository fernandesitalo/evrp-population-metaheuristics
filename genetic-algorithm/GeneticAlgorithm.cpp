//
// Created by italo-fernandes on 1/20/24.
//

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <utility>
#include <cassert>
#include "GeneticAlgorithm.h"
#include "../commons/Utils.h"
#include "../commons/EvaluationBudget.h"
#include "../strategies-pieces/initialization/ConstructiveInitialization.h"

void GeneticAlgorithm::reset() { this->generationCount = 0; }

void GeneticAlgorithm::setConstructiveInitialization(bool enabled, double fraction) {
    constructiveInit = enabled;
    constructiveFraction = max(0.0, min(1.0, fraction));
}

void GeneticAlgorithm::setElitePolishPeriod(int period) {
    elitePolishPeriod = max(1, period);
}

void GeneticAlgorithm::setTimeLimitSeconds(double seconds) {
    timeLimitSec = max(0.0, seconds);
}

void GeneticAlgorithm::setMaxEvaluations(long long evaluations) {
    maxEvaluations = max(0LL, evaluations);
}

bool GeneticAlgorithm::budgetExhausted() const {
    return EvaluationBudget::exhausted();
}

bool GeneticAlgorithm::timeLimitReached(const chrono::steady_clock::time_point &started) const {
    if (timeLimitSec <= 0.0) {
        return false;
    }
    double elapsed = chrono::duration<double>(chrono::steady_clock::now() - started).count();
    return elapsed >= timeLimitSec;
}

void GeneticAlgorithm::generateInitialPopulation(const chrono::steady_clock::time_point &started) {
    population.clear();
    int seeded = 0;
    if (constructiveInit) {
        seeded = static_cast<int>(llround(constructiveFraction * popSize));
        seeded = max(0, min(popSize, seeded));
    }
    for (int i = 0; i < popSize; ++i) {
        Chromosome newChromosome = i < seeded ? executeConstructive(i) : executeClustering();
        if (repairFeasibility) {
            makeFeasible.execute(newChromosome, instance);
        }
        addChargingStations.execute(newChromosome, instance);
        population.push_back(newChromosome);
        if ((budgetExhausted() || timeLimitReached(started)) && i + 1 < popSize) {
            while (static_cast<int>(population.size()) < popSize) {
                population.push_back(population.back());
            }
            break;
        }
    }
    bestGlobalChromosome = population[0];
    bestGlobalHasChanged = true;
}

void GeneticAlgorithm::geneticManipulation() {
    int crossoverNumber = int(crossoverRate * popSize);
    int mutationNumber = int(mutationRate * popSize);

    for (int i = 0; i < crossoverNumber; ++i) {
        int parentIdx1 = Utils::generateRandomNumber(0, popSize - 1);
        int parentIdx2 = Utils::generateRandomNumber(0, popSize - 1);

        if (budgetExhausted()) {
            break;
        }
        auto descendants = crossover.execute(population[parentIdx1], population[parentIdx2], instance);

        for (auto &chromosome: descendants) {
            if (repairFeasibility) {
                makeFeasible.execute(chromosome, instance);
            }
            addChargingStations.execute(chromosome, instance);
            population.emplace_back(chromosome);
        }
    }

    for (int i = 0; i < mutationNumber; ++i) {
        if (budgetExhausted()) {
            break;
        }
        int parentIdx = Utils::generateRandomNumber(0, popSize - 1);

        auto descendant = executeMutation(population[parentIdx]);

        if (!descendant.getGenes().empty()) {
            if (repairFeasibility) {
                makeFeasible.execute(descendant, instance);
            }
            addChargingStations.execute(descendant, instance);
            population.emplace_back(descendant);
        }
    }

    addChargingStationsOfAllChromosomes();
    updateBestChromosome();
    executeSelection();
}


Chromosome GeneticAlgorithm::getBestChromosome() {
    return bestGlobalChromosome;
}


void GeneticAlgorithm::updateBestChromosome() {
    Chromosome previousBest = bestGlobalChromosome;
    addChargingStations.execute(bestGlobalChromosome, instance);
    if (addChargingStations.usesExactPolish() &&
        previousBest.getOnlyFitness() + 1e-9 < bestGlobalChromosome.getOnlyFitness()) {
        bestGlobalChromosome = previousBest;
    }
    for (auto &chromosome: population) {
        if (bestGlobalChromosome.getOnlyFitness() > chromosome.getOnlyFitness()) {
            bestGlobalChromosome = chromosome;
            bestGlobalHasChanged = true;
        }
    }
}


void GeneticAlgorithm::localSearchOfAllChromosomes() {
    assert(popSize == population.size());
    if (localSearchPeriod > 1 && generationCount % localSearchPeriod != 0) {
        return;
    }
    for (auto &chromosome: population) {
        if (budgetExhausted()) {
            break;
        }
        if (localSearchRate < 1.0 &&
            Utils::generateRandomNumberReal(0.0, 1.0) > localSearchRate) {
            continue;
        }
        executeLocalSearch(chromosome);
        if (repairFeasibility) {
            makeFeasible.execute(chromosome, instance);
            addChargingStations.execute(chromosome, instance);
        }
    }
    if (polishBest) {
        executeLocalSearch(bestGlobalChromosome);
        if (repairFeasibility) {
            makeFeasible.execute(bestGlobalChromosome, instance);
        }
        addChargingStations.execute(bestGlobalChromosome, instance);
    }
    if (addChargingStations.usesExactPolish() && generationCount % elitePolishPeriod == 0) {
        polishElite();
        updateBestChromosome();
    }
}

void GeneticAlgorithm::addChargingStationsOfAllChromosomes() {
    for (auto &chromosome: population) {
        // Even after the budget is exhausted, execute() marks unevaluated routes
        // with infinite fitness instead of leaving them invalid.
        addChargingStations.execute(chromosome, instance);
    }
}


GeneticAlgorithm::GeneticAlgorithm(AbstractAddChargingStations &addChargingStations,
                                   vector<AbstractClustering *> &clusterMethods,
                                   AbstractCrossover &crossover, vector<AbstractLocalSearch*> &localSearchMethods,
                                   AbstractMakeFeasible &makeFeasible,
                                   vector<AbstractMutation *> &mutations,
                                   vector<AbstractSelection *> &selections,
                                   Instance instance,
                                   int maxGenerations, int popSize, double crossoverRate, double mutationRate,
                                   unsigned int seed, bool repairFeasibility, double localSearchRate,
                                   int localSearchPeriod, bool polishBest) :
        addChargingStations(addChargingStations),
        clusterMethods(clusterMethods), crossover(crossover),
        localSearchMethods(localSearchMethods), makeFeasible(makeFeasible),
        mutationsMethods(mutations), selectionsMethods(selections),
        instance(std::move(instance)), maxGenerations(maxGenerations),
        popSize(popSize), crossoverRate(crossoverRate), mutationRate(mutationRate),
        bestGlobalChromosome(Chromosome(vector<Route>(), ChromosomeOrigin::InitialValue)),
        repairFeasibility(repairFeasibility), localSearchRate(localSearchRate),
        localSearchPeriod(max(1, localSearchPeriod)), polishBest(polishBest),
        constructiveInit(false), constructiveFraction(0.50), elitePolishPeriod(5),
        timeLimitSec(0.0), maxEvaluations(0) {

    this->seed = seed;
    Utils::setGeneralSeed(seed);
    this->mutationIt = this->mutationsMethods.begin();
    this->selectionIt = this->selectionsMethods.begin();
    this->localSearchIt = this->localSearchMethods.begin();
    this->clusteringIt = this->clusterMethods.begin();
    this->generationCount = 0;
    this->population = vector<Chromosome>();
}


void GeneticAlgorithm::executeLocalSearch(Chromosome &chromosome) {
    (*localSearchIt)->execute(chromosome, instance);
    localSearchIt++;
    if (localSearchIt == localSearchMethods.end()) {
        localSearchIt = localSearchMethods.begin();
    }
}

void GeneticAlgorithm::executeLocalSearch(Chromosome &chromosome, int idx) {
    (localSearchMethods[idx])->execute(chromosome, instance);
}

void GeneticAlgorithm::executeSelection() {
    (*selectionIt)->execute(this->population, {bestGlobalChromosome}, this->instance, this->popSize);
    selectionIt++;
    if (selectionIt == selectionsMethods.end()) {
        selectionIt = selectionsMethods.begin();
    }
}

Chromosome GeneticAlgorithm::executeMutation(Chromosome &chromosome) {
    auto descendant = (*mutationIt)->execute(chromosome, instance);
    mutationIt++;
    if (mutationIt == mutationsMethods.end()) {
        mutationIt = mutationsMethods.begin();
    }
    return descendant;
}

Chromosome GeneticAlgorithm::executeClustering() {
    auto chromosome = (*clusteringIt)->execute(instance);
    clusteringIt++;
    if (clusteringIt == clusterMethods.end()) {
        clusteringIt = clusterMethods.begin();
    }
    return chromosome;
}

Chromosome GeneticAlgorithm::executeConstructive(int index) {
    return ConstructiveInitialization::build(
            ConstructiveInitialization::heuristicForIndex(index), instance, true);
}

void GeneticAlgorithm::polishElite() {
    if (!addChargingStations.usesExactPolish()) {
        return;
    }
    addChargingStations.polish(bestGlobalChromosome, instance);
    if (polishBest) {
        executeLocalSearch(bestGlobalChromosome);
        if (repairFeasibility) {
            makeFeasible.execute(bestGlobalChromosome, instance);
        }
        addChargingStations.polish(bestGlobalChromosome, instance);
    }
}

void GeneticAlgorithm::loggerParameters() const {
    cout << "maxGenerations " << this->maxGenerations << "\n";
    cout << "seed " << this->seed << "\n";
    cout << "popSize " << this->popSize << "\n";
    cout << "crossoverRate " << this->crossoverRate << "\n";
    cout << "mutationRate " << this->mutationRate << "\n";
    cout << "constructiveInit " << (this->constructiveInit ? "on" : "off") << "\n";
    cout << "constructiveFraction " << this->constructiveFraction << "\n";
    cout << "used-strategies-pieces: " << getStrategiesPiecesStringList() << "\n";
}

string GeneticAlgorithm::getStrategiesPiecesStringList() const {
    vector<string> strategiesPieces;
    Utils::addNameImplementation(strategiesPieces, this->clusterMethods);
    Utils::addNameImplementation(strategiesPieces, this->mutationsMethods);
    Utils::addNameImplementation(strategiesPieces, this->selectionsMethods);
    Utils::addNameImplementation(strategiesPieces, this->localSearchMethods);
    Utils::addNameImplementation(strategiesPieces, this->crossover);
    Utils::addNameImplementation(strategiesPieces, this->addChargingStations);
    Utils::addNameImplementation(strategiesPieces, this->makeFeasible);
    return Utils::vectorToStringList(strategiesPieces);
}


void GeneticAlgorithm::execute() {
    reset();
    loggerParameters();
    Utils::EmitMetricsHeader();
    auto started = chrono::steady_clock::now();
    generateInitialPopulation(started);
    do {
        generationCount++;
        auto begin = clock();
        addChargingStationsOfAllChromosomes();
        localSearchOfAllChromosomes();
        geneticManipulation();

        if(bestGlobalHasChanged || generationCount == 0 || generationCount == this->maxGenerations) {
            Utils::EmitMetrics(generationCount, population, bestGlobalChromosome, clock() - begin, instance);
        }
        this->bestGlobalHasChanged = false;

        if (timeLimitReached(started) || budgetExhausted()) {
            break;
        }
    } while (maxGenerations > generationCount);

    if (!budgetExhausted() && polishBest) {
        executeLocalSearch(bestGlobalChromosome);
        if (repairFeasibility) {
            makeFeasible.execute(bestGlobalChromosome, instance);
        }
        addChargingStations.execute(bestGlobalChromosome, instance);
        updateBestChromosome();
    }
    if (!budgetExhausted() && addChargingStations.usesExactPolish()) {
        polishElite();
        updateBestChromosome();
    }
}
