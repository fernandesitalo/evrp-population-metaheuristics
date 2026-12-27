//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_UTILS_H
#define MASTERDEGREE_UTILS_H


#include <random>
#include <iostream>
#include <map>
#include "Chromosome.h"
#include "../strategies-pieces/selection/AbstractSelection.h"
#include <algorithm>

namespace Utils {

    extern unsigned int seed;
    extern std::mt19937 generator;

    void setGeneralSeed(unsigned int newSeed);
    unsigned int getSeed();

    template<typename T>
    static auto generateRandomNumber(T min_, T max_) {
        max_ = max((T)0.0, max_);
        std::uniform_int_distribution<T> distribuicao(min_, max_); // Distribuição uniforme
        return distribuicao(Utils::generator); // Retorna o número aleatório gerado
    }

    template<typename T>
    static T generateRandomNumberReal(T min_, T max_) {
        std::uniform_real_distribution<T> distribuicao(min_, max_); // Distribuição uniforme
        return distribuicao(Utils::generator); // Retorna o número aleatório gerado
    }

    template<typename S>
    static auto select_random(const S &s) {
        auto n = generateRandomNumber(0, (int)s.size()) % s.size();
        auto it = std::begin(s);
        // 'advance' the iterator brkgaChromosomeSize times
        std::advance(it, n);
        return it;
    }

    static vector<vector<int>>
    getRoutesFromRangesAndCustomerSequence(vector<pair<int, int>> ranges, vector<int> customerSequence) {

        vector<vector<int>> routes;
        for (auto range: ranges) {
            int from = range.first;
            int to = range.second;
            vector<int> route;
            for (int i = from; i <= to; ++i) {
                route.push_back(customerSequence[i]);
            }
            routes.push_back(route);
        }
        return routes;
    }

    static double getAveragePopulationFitness(vector<Chromosome> &population, const Instance &instance) {
        double sumTotalFitness = 0.;
        for (auto &chromosome: population) {
            sumTotalFitness += chromosome.getOnlyFitness();
        }
        return sumTotalFitness / (double) population.size();
    }

    static Chromosome getBestChromosome(vector<Chromosome> &population, const Instance &instance) {
        auto bestChromosome = population[0];
        for (auto &chromosome: population) {
            if (bestChromosome.getOnlyFitness() > chromosome.getOnlyFitness()) {
                bestChromosome = chromosome;
            }
        }
        return bestChromosome;
    }

    static double getWorstPopulationFitness(vector<Chromosome> &population, const Instance &instance) {
        auto worstChromosome = population[0];
        for (auto &chromosome: population) {
            if (worstChromosome.getOnlyFitness() < chromosome.getOnlyFitness()) {
                worstChromosome = chromosome;
            }
        }
        return worstChromosome.getOnlyFitness();
    }


    static string mapToJson(const std::map<std::string, int> &myMap) {
        string jsonFormat = "{";

        bool first = true;
        for (const auto &pair: myMap) {
            if (pair.second == 0) continue;
            if (!first) {
                jsonFormat += ",";
            }
            jsonFormat += "\"" + pair.first + "\":" + to_string(pair.second);
            first = false;
        }
        jsonFormat += "}";
        return jsonFormat;
    }

    static string getPopulationOriginMap(const vector<Chromosome> &population) {
        map<string, int> mapa;
        for (auto i = (ChromosomeOrigin) 0; i < ChromosomeOrigin::endOrigin; i = ChromosomeOrigin(int(i) + 1)) {
            mapa[enumToString(i)] = 0;
        }
        for (const auto &chromosome: population) {
            mapa[chromosome.getOrigin()]++;
        }
        return mapToJson(mapa);
    }

    static void EmitMetrics(int iterationNumber, vector<Chromosome> &population, const Chromosome& bestGlobal, const clock_t iterationTime,
                            const Instance &instance) {

        auto bestChromosome = getBestChromosome(population, instance);

        cout << iterationNumber << "\t" <<
             (double) iterationTime / (CLOCKS_PER_SEC / 1000.0) << "\t" <<
             getAveragePopulationFitness(population, instance) << "\t" <<
             getWorstPopulationFitness(population, instance) << "\t" <<
             bestGlobal.getOnlyFitness() << "\t" << "\n";
//             bestGlobal.getOrigin() << "\t" <<
//             getPopulationOriginMap(population) << "\n";
    }

    static void EmitMetricsHeader() {
        cout<< "It\ttime(ms)\tAvg\tWorst\tBest\n"; //\tBestPopulationOrigin\tOriginPopulation\t\n";
    }


    template<class T>
    static void addNameImplementation(vector<string> &strategiesPiecesNames, vector<T *> &vecT) {
        for (auto t: vecT) {
            strategiesPiecesNames.emplace_back(get_typename(*t));
        }
    }

    template<class T>
    static void addNameImplementation(vector<string> &strategiesPiecesNames, T &t) {
        strategiesPiecesNames.emplace_back(get_typename(t));
    }

    static string vectorToStringList(const vector<string> &vec) {
        string stringList = "[";
        bool isFirst = true;
        for (const auto &name: vec) {
            if (!isFirst) stringList += ",";
            stringList += name;
            isFirst = false;
        }
        stringList += "]";
        return stringList;
    }

    template<class T>
    static bool areSame(T a, T b) {
        if(std::isinf(a) && std::isinf(b)) return true;
        return fabs(a-b) < 1e-5;
    }

}

#endif //MASTERDEGREE_UTILS_H
