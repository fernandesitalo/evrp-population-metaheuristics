#ifndef MASTERDEGREE_CONSTRUCTIVEINITIALIZATION_H
#define MASTERDEGREE_CONSTRUCTIVEINITIALIZATION_H

#include "../../commons/Chromosome.h"
#include "../../commons/Instance.h"

#include <string>
#include <vector>

class ConstructiveInitialization {
public:
    enum class Heuristic {
        ClarkeWright = 0,
        NearestNeighbor,
        Sweep
    };

    static Chromosome clarkeWright(const Instance &instance, bool randomized = true);
    static Chromosome nearestNeighbor(const Instance &instance, bool randomized = true);
    static Chromosome sweep(const Instance &instance, bool randomized = true);
    static Chromosome build(Heuristic heuristic, const Instance &instance, bool randomized = true);
    static Chromosome randomHeuristic(const Instance &instance);
    static Heuristic heuristicForIndex(int index);

    static std::vector<std::vector<int>> clarkeWrightRoutes(const Instance &instance, bool randomized);
    static std::vector<std::vector<int>> nearestNeighborRoutes(const Instance &instance, bool randomized);
    static std::vector<std::vector<int>> sweepRoutes(const Instance &instance, bool randomized);

    static void repairAndDecode(Chromosome &chromosome, const Instance &instance);
};

#endif //MASTERDEGREE_CONSTRUCTIVEINITIALIZATION_H
