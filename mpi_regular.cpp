//mpirun -np 1 ./mpi_regular 1000
//mpirun -np 2 ./mpi_regular 1000
//mpirun -np 4 ./mpi_regular 1000
#include "polynomial.hpp"

#include <mpi.h>
#include <iostream>
#include <vector>

using namespace std;

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank, processes;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processes);

    size_t n = 1000;

    if (rank == 0 && argc >= 2) {
        n = stoull(argv[1]);
    }

    MPI_Bcast(&n, 1, MPI_UNSIGNED_LONG, 0, MPI_COMM_WORLD);

    Polynomial a, b;

    if (rank == 0) {
        a = generatePolynomial(n, 42);
        b = generatePolynomial(n, 123);
    }

    if (rank != 0) {
        a.resize(n);
        b.resize(n);
    }

    MPI_Bcast(a.data(), n, MPI_LONG_LONG, 0, MPI_COMM_WORLD);
    MPI_Bcast(b.data(), n, MPI_LONG_LONG, 0, MPI_COMM_WORLD);

    size_t resultSize = 2 * n - 1;

    size_t base = resultSize / processes;
    size_t remainder = resultSize % processes;

    size_t localSize = base + (rank < remainder ? 1 : 0);

    size_t start = rank * base + min(
        static_cast<size_t>(rank), remainder
    );

    Polynomial localResult(localSize, 0);

    MPI_Barrier(MPI_COMM_WORLD);
    double startTime = MPI_Wtime();

    for (size_t i = 0; i < localSize; i++) {
        size_t k = start + i;

        size_t first = k >= n ? k - n + 1 : 0;
        size_t last = min(k, n - 1);

        for (size_t j = first; j <= last; j++) {
            localResult[i] += a[j] * b[k - j];
        }
    }

    vector<int> counts(processes);
    vector<int> displacements(processes);

    for (int p = 0; p < processes; p++) {
        size_t count = base + (p < remainder ? 1 : 0);
        size_t offset = p * base + min(
            static_cast<size_t>(p), remainder
        );

        counts[p] = static_cast<int>(count);
        displacements[p] = static_cast<int>(offset);
    }

    Polynomial result;

    if (rank == 0) {
        result.resize(resultSize);
    }

    MPI_Gatherv(
        localResult.data(),
        static_cast<int>(localSize),
        MPI_LONG_LONG,
        rank == 0 ? result.data() : nullptr,
        counts.data(),
        displacements.data(),
        MPI_LONG_LONG,
        0,
        MPI_COMM_WORLD
    );

    double localElapsed = MPI_Wtime() - startTime;
    double elapsed;

    MPI_Reduce(
        &localElapsed,
        &elapsed,
        1,
        MPI_DOUBLE,
        MPI_MAX,
        0,
        MPI_COMM_WORLD
    );

    if (rank == 0) {
        Polynomial expected = multiplyRegular(a, b);

        cout << "MPI regular multiplication\n";
        cout << "Polynomial size: " << n << endl;
        cout << "Processes: " << processes << endl;
        cout << "Result size: " << result.size() << endl;
        cout << "Correctness: "
            << (polynomialsEqual(result, expected) ? "PASS" : "FAIL")
            << endl;
        cout << "Execution time: " << elapsed * 1000 << " ms" << endl;
    }

    MPI_Finalize();

    return 0;
}
