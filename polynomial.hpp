
#pragma once

#include <vector>
#include <random>
#include <cstdint>

using namespace std;

using Polynomial = vector<long long>;

inline Polynomial generatePolynomial(size_t size, uint32_t seed) {
    mt19937 generator(seed);
    uniform_int_distribution<int> distribution(-10, 10);

    Polynomial polynomial(size);

    for (auto& coefficient : polynomial) {
        coefficient = distribution(generator);
    }

    return polynomial;
}

inline Polynomial multiplyRegular(
    const Polynomial& a,
    const Polynomial& b
) {
    if (a.empty() || b.empty()) {
        return {};
    }

    Polynomial result(a.size() + b.size() - 1, 0);

    for (size_t i = 0; i < a.size(); i++) {
        for (size_t j = 0; j < b.size(); j++) {
            result[i + j] += a[i] * b[j];
        }
    }

    return result;
}

inline bool polynomialsEqual(
    const Polynomial& a,
    const Polynomial& b
) {
    return a == b;
}
