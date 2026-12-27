#include "Utils.h"

namespace Utils {

unsigned int seed = 1;
std::mt19937 generator{1};

void setGeneralSeed(unsigned int newSeed) {
    Utils::seed = newSeed;
    Utils::generator.seed(newSeed);
}

unsigned int getSeed() {
    return Utils::seed;
}

}
