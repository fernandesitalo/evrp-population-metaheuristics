#include "EvaluationBudget.h"

#include <algorithm>
#include <atomic>

namespace {
std::atomic<long long> gCount{0};
std::atomic<long long> gLimit{0};
}

int EvaluationBudget::officialProblemSize(const Instance &instance) {
    // n = |I| + 1 + |F| = customers + depot + charging stations.
    return instance.getCustomerSize() + 1 + instance.getChargeStationsSize();
}

long long EvaluationBudget::officialMaxEvaluations(const Instance &instance) {
    return kOfficialEvaluationsPerNode * static_cast<long long>(officialProblemSize(instance));
}

void EvaluationBudget::reset(long long maxEvaluations) {
    gCount.store(0);
    gLimit.store(std::max(0LL, maxEvaluations));
}

long long EvaluationBudget::count() {
    return gCount.load();
}

long long EvaluationBudget::limit() {
    return gLimit.load();
}

bool EvaluationBudget::limited() {
    return gLimit.load() > 0;
}

bool EvaluationBudget::exhausted() {
    const long long maxEvaluations = gLimit.load();
    return maxEvaluations > 0 && gCount.load() >= maxEvaluations;
}

long long EvaluationBudget::remaining() {
    const long long maxEvaluations = gLimit.load();
    if (maxEvaluations <= 0) {
        return -1;
    }
    return std::max(0LL, maxEvaluations - gCount.load());
}

bool EvaluationBudget::canAfford(long long units) {
    if (units <= 0) {
        return true;
    }
    const long long maxEvaluations = gLimit.load();
    if (maxEvaluations <= 0) {
        return true;
    }
    return gCount.load() + units <= maxEvaluations;
}

bool EvaluationBudget::tryConsume(long long units) {
    if (units <= 0) {
        return true;
    }
    const long long maxEvaluations = gLimit.load();
    if (maxEvaluations <= 0) {
        gCount.fetch_add(units);
        return true;
    }
    long long current = gCount.load();
    while (true) {
        if (current + units > maxEvaluations) {
            return false;
        }
        if (gCount.compare_exchange_weak(current, current + units)) {
            return true;
        }
    }
}

void EvaluationBudget::consumeUnchecked(long long units) {
    if (units > 0) {
        gCount.fetch_add(units);
    }
}
