#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <mpi.h>
using namespace std;

// Лабораторна робота 4 (варіант 11). Обчислення полінома з MPI
// Запуск:  mpiexec -n 4 ./poly_mpi 1000000

// C[i] = 0.00018*B[i]^6 - 0.0026*B[i]^4 + 0.045*B[i]^2 + 0.82
double poly(double b) {
    double b2 = b * b;
    return 0.00018 * b2 * b2 * b2 - 0.0026 * b2 * b2 + 0.045 * b2 + 0.82;
}

// Обчислює C[i] для count елементів; спільна для послідовної і MPI-версії
void compute(const double* b, double* c, int count) {
    for (int i = 0; i < count; i++) c[i] = poly(b[i]);
}

bool readInt(const string& s, int lo, int hi, int& value) {
    size_t pos = 0;
    try {
        value = stoi(s, &pos);
    } catch (...) {
        return false;
    }
    return pos == s.size() && value >= lo && value <= hi;
}

double median(vector<double> v) {
    sort(v.begin(), v.end());
    return v[v.size() / 2];
}

const int REPEATS = 1001;

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // Усі процеси перевіряють аргумент однаково, повідомляє лише процес 0
    int n = 0;
    if (argc != 2 || !readInt(argv[1], 10000, 1000000, n)) {
        if (rank == 0) {
            cout << "Використання: mpiexec -n P ./poly_mpi N" << endl;
            cout << "Помилка: N має бути цілим числом від 10000 до 1000000" << endl;
        }
        MPI_Finalize();
        return 1;
    }

    // Скільки елементів отримує кожен процес і з якого місця
    vector<int> counts(size), offsets(size);
    for (int p = 0; p < size; p++) {
        counts[p] = n / size + (p < n % size ? 1 : 0);
        offsets[p] = (p == 0 ? 0 : offsets[p - 1] + counts[p - 1]);
    }
    int local = counts[rank];

    vector<double> A, B, cSeq, cPar;
    if (rank == 0) {
        mt19937 rng(11);
        uniform_real_distribution<double> dist(-10.0, 10.0);
        A.resize(n);
        B.resize(n);
        for (int i = 0; i < n; i++) {
            A[i] = dist(rng);
            B[i] = dist(rng);
        }
        cSeq.resize(n);
        cPar.resize(n);
    }
    vector<double> bLocal(local), cLocal(local);

    // 1) Послідовне обчислення — виконує лише процес 0
    vector<double> seqTimes;
    if (rank == 0) {
        for (int r = 0; r < REPEATS; r++) {
            double t0 = MPI_Wtime();
            compute(B.data(), cSeq.data(), n);
            seqTimes.push_back(MPI_Wtime() - t0);
        }
    }

    // 2) Паралельне обчислення: Scatterv -> обчислення -> Gatherv
    vector<double> totalTimes, computeTimes;
    double myCompute = 0;
    for (int r = 0; r < REPEATS; r++) {
        MPI_Barrier(MPI_COMM_WORLD);
        double t0 = MPI_Wtime();
        MPI_Scatterv(B.data(), counts.data(), offsets.data(), MPI_DOUBLE,
                     bLocal.data(), local, MPI_DOUBLE, 0, MPI_COMM_WORLD);
        double c0 = MPI_Wtime();
        compute(bLocal.data(), cLocal.data(), local);
        myCompute = MPI_Wtime() - c0;
        MPI_Gatherv(cLocal.data(), local, MPI_DOUBLE, cPar.data(),
                    counts.data(), offsets.data(), MPI_DOUBLE, 0, MPI_COMM_WORLD);
        double total = MPI_Wtime() - t0;

        // Час версії визначає найповільніший процес
        double totalMax = 0, computeMax = 0;
        MPI_Reduce(&total, &totalMax, 1, MPI_DOUBLE, MPI_MAX, 0,
                   MPI_COMM_WORLD);
        MPI_Reduce(&myCompute, &computeMax, 1, MPI_DOUBLE, MPI_MAX, 0,
                   MPI_COMM_WORLD);
        if (rank == 0) {
            totalTimes.push_back(totalMax);
            computeTimes.push_back(computeMax);
        }
    }

    // Час обчислення кожного процесу (останній прогін) збираємо на процес 0
    vector<double> perProcess(size);
    MPI_Gather(&myCompute, 1, MPI_DOUBLE,
               perProcess.data(), 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        bool ok = (cSeq == cPar);
        double sum = 0;
        for (int i = 0; i < n; i++) sum += cSeq[i];
        double tSeq = median(seqTimes) * 1000;
        double tTotal = median(totalTimes) * 1000;
        double tComp = median(computeTimes) * 1000;
        cout << fixed << setprecision(4);
        cout << "Варіант 11: C[i] = 0.00018*B^6 - 0.0026*B^4 + 0.045*B^2 + 0.82"
             << endl;
        cout << "N = " << n << ", процесів MPI: " << size << endl << endl;
        cout << "Послідовно (процес 0):          " << tSeq << " мс   (сума C = "
             << setprecision(2) << sum << setprecision(4) << ")" << endl;
        cout << "MPI, лише обчислення:           " << tComp
             << " мс   прискорення " << setprecision(2) << tSeq / tComp << "x"
             << endl;
        cout << "MPI, разом з Scatterv/Gatherv:  " << setprecision(4) << tTotal
             << " мс   прискорення " << setprecision(2) << tSeq / tTotal << "x"
             << endl;
        cout << setprecision(4);
        for (int p = 0; p < size; p++)
            cout << "  процес " << p << ": " << counts[p] << " елементів, "
                 << perProcess[p] * 1000 << " мс" << endl;
        cout << "Результат " << (ok ? "збігається" : "НЕ збігається")
             << " з послідовним" << endl;
    }
    MPI_Finalize();
    return 0;
}
