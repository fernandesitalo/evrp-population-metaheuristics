//
// Created by italo-fernandes on 3/2/24.
//

#include "BrkgaEvrp.h"
#include "../commons/EvaluationBudget.h"

#include "decoders/DpDecoder.h"
#include "brkgaAPI/src/MTRand.h"
#include "brkgaAPI/src/BRKGA.h"
#include "decoders/OptimalSplitDecoder.h"
#include "decoders/SimpleDecoder.h"

template<class Decoder>
BrkgaEvrp<Decoder>::BrkgaEvrp(Instance instance, unsigned int populationSize, double fractionElite, double fractionMutation,
                              double rhoeProbability, unsigned int numberOfIndependentPopulations,
                              unsigned int numberThreadsInParallelDecoding, long rngSeed,
                              unsigned int exchangeBestIndividualInterval,
                              unsigned int numberOfBestIndividualsToExchange, unsigned int numberOfGenerations,
                              unsigned int resetPopulationAfter):
                              populationSize(populationSize),
                              fractionElite(fractionElite),
                              fractionMutation(fractionMutation),
                              rhoeProbability(rhoeProbability),
                              numberOfIndependentPopulations(numberOfIndependentPopulations),
                              numberThreadsInParallelDecoding(numberThreadsInParallelDecoding),
                              rngSeed(rngSeed),
                              exchangeBestIndividualInterval(exchangeBestIndividualInterval),
                              numberOfBestIndividualsToExchange(numberOfBestIndividualsToExchange),
                              numberOfGenerations(numberOfGenerations),
                              resetPopulationAfter(resetPopulationAfter),
                              decoder(Decoder(instance)),
                              timeLimitSec(0.0),
                              maxEvaluations(0)
                              {
    this->brkgaChromosomeSize = this->decoder.getBrkgaChromosomeSize();
}

template<class Decoder>
void BrkgaEvrp<Decoder>::setTimeLimitSeconds(double seconds) {
    this->timeLimitSec = seconds < 0.0 ? 0.0 : seconds;
}

template<class Decoder>
void BrkgaEvrp<Decoder>::setMaxEvaluations(long long evaluations) {
    this->maxEvaluations = evaluations < 0 ? 0 : evaluations;
}

template<class Decoder>
void BrkgaEvrp<Decoder>::setChargingStationStrategy(const std::string &strategy) {
    this->decoder.setChargingStationStrategy(strategy);
}

template<class Decoder>
const std::vector<double> &BrkgaEvrp<Decoder>::getBestKeys() const {
    return this->bestKeys;
}

template<class Decoder>
Decoder &BrkgaEvrp<Decoder>::getDecoder() {
    return this->decoder;
}

template<class Decoder>
double BrkgaEvrp<Decoder>::execute() {

    auto rng = MTRand(this->rngSeed);
    BRKGA<Decoder, MTRand> algorithm(brkgaChromosomeSize,
                                     populationSize,
                                     fractionElite,
                                     fractionMutation,
                                     rhoeProbability,
                                     decoder,
                                     rng,
                                     numberOfIndependentPopulations,
                                     numberThreadsInParallelDecoding);

    double bestFitness = INFINITY;
    auto started = std::chrono::steady_clock::now();
    this->bestKeys = algorithm.getBestChromosome();

    // Run the evolution loop:
    unsigned generation = 1;        // current generation
    unsigned relevantGeneration = 1;
    do {
        algorithm.evolve();    // evolve the population for one generation

        double thisBestFitness = algorithm.getBestFitness();

        // Bookeeping: has the best solution thus far improved?
        if (bestFitness > thisBestFitness) {
            // Save the best solution to be used after the evolution chain:
            relevantGeneration = generation;
            bestFitness = thisBestFitness;
            this->bestKeys = algorithm.getBestChromosome();
        }

        //  Evolution strategy: restart
        if (generation - relevantGeneration > this->resetPopulationAfter) {
            algorithm.reset();    // restart the algorithm with random keys
            relevantGeneration = generation;
        }

        // Evolution strategy: exchange top individuals among the populations
        if (generation % this->exchangeBestIndividualInterval == 0 && relevantGeneration != generation) {
            algorithm.exchangeElite(this->numberOfBestIndividualsToExchange);
        }

        // Next generation?
        ++generation;
        if (this->timeLimitSec > 0.0) {
            double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
            if (elapsed >= this->timeLimitSec) {
                break;
            }
        }
        if (EvaluationBudget::exhausted()) {
            break;
        }
    } while (stoppingCriterion(generation));

    this->bestKeys = algorithm.getBestChromosome();
    return algorithm.getBestFitness();
}

template<class Decoder>
inline bool BrkgaEvrp<Decoder>::stoppingCriterion(int currentGeneration) {
    return numberOfGenerations > currentGeneration;
}

template class BrkgaEvrp<SimpleDecoder>;
template class BrkgaEvrp<DpDecoder>;
template class BrkgaEvrp<OptimalSplitDecoder>;