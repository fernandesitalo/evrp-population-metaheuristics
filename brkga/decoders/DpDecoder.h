//
// Created by Italo Goncalves on 16/02/23.
//

#ifndef MASTERDEGREE_DPDECODER_H
#define MASTERDEGREE_DPDECODER_H

#include "../../commons/Instance.h"
#include "AbstractDecoder.h"

class DpDecoder : public AbstractDecoder {
private:

    Instance instance;
    double *dp_cost{};
    int *dp_hasViolation{};
    int *dp_parent{};
    int dp_n{};


    vector<int> buildGiantTour(const vector<double> &genes) const;

    double calcFitnessQuadratic(bool allowViolations, const vector<int> &giantTour) const;

    void pdReset() const;

public:

    DpDecoder(Instance instance);

    int getBrkgaChromosomeSize() const override;

    double decode(const vector<double> &chromosome) const override;

    vector<vector<int>> decodeRoutes(const vector<double> &chromosome) const override;
};

#endif //MASTERDEGREE_DPDECODER_H
