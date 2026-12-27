//
// Created by italo-fernandes on 3/2/24.
//

#ifndef MASTERDEGREE_BRKGAEVRP_H
#define MASTERDEGREE_BRKGAEVRP_H


#include "../commons/Instance.h"

#include <chrono>
#include <string>
#include <vector>

template<class Decoder>
class BrkgaEvrp {
public:


    unsigned brkgaChromosomeSize;              // size of chromosomes
    unsigned populationSize;              // size of population
    double fractionElite;              // fraction of population to be the elite-set
    double fractionMutation;              // fraction of population to be replaced by mutants
    double rhoeProbability;            // probability that offspring inherit an allele from elite parent
    unsigned numberOfIndependentPopulations;              // number of independent populations
    unsigned numberThreadsInParallelDecoding;           // number of threads for parallel decoding
    long rngSeed;            // random seed
    unsigned exchangeBestIndividualInterval;        // exchange the best individuals at every 100 generations
    unsigned numberOfBestIndividualsToExchange;        // exchange top 3 best between the populations
    unsigned numberOfGenerations;                    // execute for 1000 gens
    unsigned resetPopulationAfter;   // easy to understand
    Decoder decoder;
    double timeLimitSec;
    long long maxEvaluations;
    std::vector<double> bestKeys;

    BrkgaEvrp(Instance instance,
              unsigned int populationSize,
              double fractionElite,
              double fractionMutation,
              double rhoeProbability,
              unsigned int numberOfIndependentPopulations,
              unsigned int numberThreadsInParallelDecoding,
              long rngSeed,
              unsigned int exchangeBestIndividualInterval,
              unsigned int numberOfBestIndividualsToExchange,
              unsigned int numberOfGenerations,
              unsigned int resetPopulationAfter);

    double execute();

    bool stoppingCriterion(int currentGeneration);

    void setTimeLimitSeconds(double seconds);
    void setMaxEvaluations(long long evaluations);
    void setChargingStationStrategy(const std::string &strategy);
    const std::vector<double> &getBestKeys() const;
    Decoder &getDecoder();
};



#endif //MASTERDEGREE_BRKGAEVRP_H
