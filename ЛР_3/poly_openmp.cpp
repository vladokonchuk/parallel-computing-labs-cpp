#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <iomanip>
#include <omp.h>
using namespace std;

// Лабораторна робота 3, завдання 1 (варіант 11). Обчислення полінома з OpenMP
// Запуск:  ./poly_openmp N [потоки...]

// C[i] = 0.0002*B[i]^6 - 0.003*B[i]^4 + 0.05*B[i]^2 + 0.7
double poly(double a, double b) {
    (void)a; // у варіанті 11 масив A у формулі не використовується
    double b2 = b * b;
    return 0.0002 * b2 * b2 * b2 - 0.003 * b2 * b2 + 0.05 * b2 + 0.7;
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

const int REPEATS = 1001;

// Повертає медіану часу (мс) послідовного обчислення
double sequential(const vector<double>& a, const vector<double>& b,
                  vector<double>& c) {
    int n = a.size();
    vector<double> times;
    for (int r = 0; r < REPEATS; r++) {
        double start = omp_get_wtime();
        for (int i = 0; i < n; i++) c[i] = poly(a[i], b[i]);
        times.push_back((omp_get_wtime() - start) * 1000);
    }
    sort(times.begin(), times.end());
    return times[REPEATS / 2];
}

// Повертає медіану часу (мс) паралельного обчислення на threads потоках
double parallel(const vector<double>& a, const vector<double>& b,
                vector<double>& c, int threads) {
    int n = a.size();
    vector<double> times;
    for (int r = 0; r < REPEATS; r++) {
        double start = omp_get_wtime();
        #pragma omp parallel for num_threads(threads) schedule(static)
        for (int i = 0; i < n; i++) c[i] = poly(a[i], b[i]);
        times.push_back((omp_get_wtime() - start) * 1000);
    }
    sort(times.begin(), times.end());
    return times[REPEATS / 2];
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Використання: ./poly_openmp N [потоки...]" << endl;
        cout << "  N від 10000 до 1000000" << endl;
        cout << "  потоки від 1 до 64 (якщо не вказано: 2 4 8)" << endl;
        return 1;
    }
    int n;
    if (!readInt(argv[1], 10000, 1000000, n)) {
        cout << "Помилка: N має бути цілим числом від 10000 до 1000000" << endl;
        return 1;
    }
    vector<int> threadList;
    for (int i = 2; i < argc; i++) {
        int t;
        if (!readInt(argv[i], 1, 64, t)) {
            cout << "Помилка: кількість потоків має бути від 1 до 64" << endl;
            return 1;
        }
        threadList.push_back(t);
    }
    if (threadList.empty()) threadList = {2, 4, 8};

    mt19937 rng(11);
    uniform_real_distribution<double> dist(-10.0, 10.0);
    vector<double> a(n), b(n), cs(n), cp(n);
    for (int i = 0; i < n; i++) {
        a[i] = dist(rng);
        b[i] = dist(rng);
    }

    cout << fixed << setprecision(4);
    cout << "Варіант 11: C[i] = 0.0002*B^6 - 0.003*B^4 + 0.05*B^2 + 0.7" << endl;
    cout << "N = " << n << ", доступно ядер: " << omp_get_num_procs() << endl;
    cout << endl;

    double tSeq = sequential(a, b, cs);
    double sum = 0;
    for (int i = 0; i < n; i++) sum += cs[i];
    cout << "Послідовно:           " << tSeq << " мс   (сума C = "
         << setprecision(2) << sum << setprecision(4) << ")" << endl;

    for (int t : threadList) {
        double tPar = parallel(a, b, cp, t);
        bool ok = true;
        for (int i = 0; i < n; i++)
            if (cp[i] != cs[i]) ok = false;
        cout << "OpenMP (потоків: " << t << "):  " << tPar << " мс   прискорення "
             << setprecision(2) << tSeq / tPar << setprecision(4)
             << "x   результат " << (ok ? "збігається" : "НЕ збігається") << endl;
    }
    return 0;
}
