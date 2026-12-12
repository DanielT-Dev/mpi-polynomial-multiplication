//mpirun -np 1 ./mpi_karatsuba 1000
//mpirun -np 2 ./mpi_karatsuba 1000
//mpirun -np 4 ./mpi_karatsuba 1000
#include <mpi.h>
#include "polynomial.hpp"
#include <climits>
#include <algorithm>
#include <iostream>
#include <vector>

using namespace std;

Polynomial addPoly(const Polynomial& a, const Polynomial& b) {
    Polynomial result(max(a.size(), b.size()), 0);

    for (size_t i = 0; i < a.size(); i++)
        result[i] += a[i];

    for (size_t i = 0; i < b.size(); i++)
        result[i] += b[i];

    return result;
}

Polynomial subtractPoly(const Polynomial& a, const Polynomial& b) {
    Polynomial result(max(a.size(), b.size()), 0);

    for (size_t i = 0; i < a.size(); i++)
        result[i] += a[i];

    for (size_t i = 0; i < b.size(); i++)
        result[i] -= b[i];

    return result;
}

void addShifted(Polynomial& result, const Polynomial& value, size_t shift) {
    for (size_t i = 0; i < value.size(); i++)
        result[i + shift] += value[i];
}

Polynomial karatsuba(const Polynomial& a, const Polynomial& b) {
    if (a.empty() || b.empty())
        return {};

    if (max(a.size(), b.size()) <= 32)
        return multiplyRegular(a, b);

    size_t middle = max(a.size(), b.size()) / 2;

    Polynomial a0(a.begin(), a.begin() + min(middle, a.size()));
    Polynomial b0(b.begin(), b.begin() + min(middle, b.size()));

    Polynomial a1, b1;

    if (a.size() > middle)
        a1 = Polynomial(a.begin() + middle, a.end());

    if (b.size() > middle)
        b1 = Polynomial(b.begin() + middle, b.end());

    Polynomial z0 = karatsuba(a0, b0);
    Polynomial z2 = karatsuba(a1, b1);

    Polynomial sumA = addPoly(a0, a1);
    Polynomial sumB = addPoly(b0, b1);

    Polynomial z1 = karatsuba(sumA, sumB);
    Polynomial middleProduct = subtractPoly(subtractPoly(z1, z0), z2);

    Polynomial result(a.size() + b.size() - 1, 0);

    addShifted(result, z0, 0);
    addShifted(result, middleProduct, middle);
    addShifted(result, z2, 2 * middle);

    return result;
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank, processes;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processes);

    unsigned long long n = 1000;

    if (rank == 0 && argc > 1)
        n = stoull(argv[1]);

    MPI_Bcast(&n, 1, MPI_UNSIGNED_LONG_LONG, 0, MPI_COMM_WORLD);

    if (n == 0 || n > static_cast<unsigned long long>(INT_MAX / 6)) {
        if (rank == 0)
            cerr << "Invalid polynomial size.\n";
        MPI_Finalize();
        return 1;
    }

    Polynomial a(n), b(n);

    if (rank == 0) {
        a = generatePolynomial(n, 42);
        b = generatePolynomial(n, 123);
    }

    MPI_Bcast(a.data(), static_cast<int>(n), MPI_LONG_LONG_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(b.data(), static_cast<int>(n), MPI_LONG_LONG_INT, 0, MPI_COMM_WORLD);

    size_t middle = (n + 1) / 2;

    Polynomial a0(a.begin(), a.begin() + middle);
    Polynomial b0(b.begin(), b.begin() + middle);
    Polynomial a1(a.begin() + middle, a.end());
    Polynomial b1(b.begin() + middle, b.end());

    vector<Polynomial> taskA = {
        a0,
        addPoly(a0, a1),
        a1
    };

    vector<Polynomial> taskB = {
        b0,
        addPoly(b0, b1),
        b1
    };

    size_t blockSize = 2 * n - 1;
    int count = static_cast<int>(3 * blockSize);

    Polynomial localResults(count, 0);
    Polynomial globalResults(count, 0);

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();

    for (int task = rank; task < 3; task += processes) {
        Polynomial product = karatsuba(taskA[task], taskB[task]);

        for (size_t i = 0; i < product.size(); i++)
            localResults[task * blockSize + i] = product[i];
    }

    MPI_Reduce(
        localResults.data(),
        globalResults.data(),
        count,
        MPI_LONG_LONG_INT,
        MPI_SUM,
        0,
        MPI_COMM_WORLD
    );

    double elapsed = MPI_Wtime() - start;
    double maxElapsed = 0;

    MPI_Reduce(
        &elapsed, &maxElapsed, 1,
        MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD
    );

    if (rank == 0) {
        size_t z0Size = a0.size() + b0.size() - 1;
        size_t z1Size = taskA[1].size() + taskB[1].size() - 1;
        size_t z2Size = a1.empty() ? 0 : a1.size() + b1.size() - 1;

        Polynomial z0(globalResults.begin(), globalResults.begin() + z0Size);
        Polynomial z1(globalResults.begin() + blockSize,
            globalResults.begin() + blockSize + z1Size);
        Polynomial z2;

        if (z2Size > 0) {
            z2 = Polynomial(
                globalResults.begin() + 2 * blockSize,
                globalResults.begin() + 2 * blockSize + z2Size
            );
        }

        Polynomial middleProduct = subtractPoly(subtractPoly(z1, z0), z2);

        Polynomial result(2 * n - 1, 0);

        addShifted(result, z0, 0);
        addShifted(result, middleProduct, middle);
        addShifted(result, z2, 2 * middle);

        Polynomial expected = multiplyRegular(a, b);

        cout << "MPI Karatsuba multiplication\n";
        cout << "Polynomial size: " << n << '\n';
        cout << "Processes: " << processes << '\n';
        cout << "Result size: " << result.size() << '\n';
        cout << "Correctness: "
            << (polynomialsEqual(result, expected) ? "PASS" : "FAIL")
            << '\n';
        cout << "Execution time: " << maxElapsed * 1000 << " ms\n";
    }

    MPI_Finalize();
    return 0;
}
