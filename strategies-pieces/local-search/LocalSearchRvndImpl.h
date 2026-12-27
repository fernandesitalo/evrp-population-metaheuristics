#ifndef MASTERDEGREE_LOCALSEARCHRVNDIMPL_H
#define MASTERDEGREE_LOCALSEARCHRVNDIMPL_H

#include "AbstractLocalSearch.h"
#include "../add-charging-stations/AbstractAddChargingStations.h"

#include <string>
#include <vector>

class LocalSearchRvndImpl : public AbstractLocalSearch {
public:
    explicit LocalSearchRvndImpl(AbstractAddChargingStations *chargingStations = nullptr);

    void execute(Chromosome &chromosome, const Instance &instance) override;
    void setChargingStations(AbstractAddChargingStations *chargingStations);
    void setGranularEnabled(bool enabled);
    void setGranularK(int granularK);

    static std::vector<std::vector<int>> customerRoutes(const Chromosome &chromosome, const Instance &instance);
    static Chromosome chromosomeFromCustomerRoutes(const std::vector<std::vector<int>> &routes);

    static bool intraTwoOpt(std::vector<std::vector<int>> &routes, const Instance &instance);
    static bool orOpt(std::vector<std::vector<int>> &routes, const Instance &instance);
    static bool intraSwap(std::vector<std::vector<int>> &routes, const Instance &instance);
    static bool intraRelocate(std::vector<std::vector<int>> &routes, const Instance &instance);
    static bool interRelocate(std::vector<std::vector<int>> &routes, const Instance &instance);
    static bool interSwap(std::vector<std::vector<int>> &routes, const Instance &instance);
    static bool twoOptStar(std::vector<std::vector<int>> &routes, const Instance &instance);

    static double customerRouteDistance(const std::vector<int> &route, const Instance &instance);
    static double customerSolutionDistance(const std::vector<std::vector<int>> &routes, const Instance &instance);
    static bool respectsCapacity(const std::vector<std::vector<int>> &routes, const Instance &instance);

    static double decodeRouteFitness(const std::vector<int> &route, const Instance &instance,
                                     AbstractAddChargingStations &chargingStations);
    static double fullDecodedFitness(const std::vector<std::vector<int>> &routes, const Instance &instance,
                                     AbstractAddChargingStations &chargingStations);
    static double incrementalDecodedFitness(const std::vector<std::vector<int>> &routes, const Instance &instance,
                                            AbstractAddChargingStations &chargingStations);

    static std::vector<std::vector<int>> buildGranularNeighbors(const Instance &instance, int granularK);
    static int defaultGranularK(const Instance &instance);

private:
    AbstractAddChargingStations *chargingStations_;
    bool granularEnabled_ = true;
    int granularK_ = -1;
    int cachedGranularNodes_ = -1;
    int cachedGranularK_ = -1;
    std::vector<std::vector<char>> cachedNeighbor_;
};

#endif //MASTERDEGREE_LOCALSEARCHRVNDIMPL_H
