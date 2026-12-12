//./sequential 1000
//./sequential 2000
//./sequential 4000
//./sequential 8000
#include "polynomial.hpp"

#include <iostream>
#include <chrono>

using namespace std;
using namespace chrono;

int main(int argc, char* argv[]) {
    size_t n = 1000;

    if (argc >= 2) {
        n = stoull(argv[1]);
    }

    Polynomial a = generatePolynomial(n, 42);
    Polynomial b = generatePolynomial(n, 123);

    auto start = high_resolution_clock::now();

    Polynomial result = multiplyRegular(a, b);

    auto end = high_resolution_clock::now();

    double elapsed = duration<double, milli>(
        end - start
    ).count();

    cout << "Sequential regular multiplication\n";
    cout << "Polynomial size: " << n << endl;
    cout << "Result size: " << result.size() << endl;
    cout << "Execution time: " << elapsed << " ms" << endl;

    return 0;
}
