//
// Created by italo-fernandes on 3/2/24.
//
#ifndef MASTERDEGREE_ABSTRACTDECODER_H
#define MASTERDEGREE_ABSTRACTDECODER_H

#include <string>
#include <vector>

class AbstractDecoder {
public:
    virtual ~AbstractDecoder() = default;
    virtual double decode(const std::vector<double> &chromosome) const = 0;
    virtual int getBrkgaChromosomeSize() const = 0;
    virtual std::vector<std::vector<int>> decodeRoutes(const std::vector<double> &chromosome) const {
        (void) chromosome;
        return {};
    }
    virtual void setChargingStationStrategy(const std::string &strategy) {
        (void) strategy;
    }
};



#endif //MASTERDEGREE_ABSTRACTDECODER_H