#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <iomanip>
#include <omp.h>
using namespace std;

// Лабораторна робота 3, завдання 2 (варіант 11). Флойд–Уоршелл з OpenMP
// Запуск:  ./floyd_omp файл all потоки
//          ./floyd_omp файл pair i j потоки
//          ./floyd_omp bench кількість_вершин потоки

const double INF = numeric_limits<double>::infinity();

vector<vector<double> > d;   // матриця відстаней
vector<vector<int> > nxt;    // nxt[i][j] — наступна вершина після i на шляху до j
int n;

bool readNumber(const string& s, double& value) {
    if (s == "inf" || s == "INF" || s == "∞") {
        value = INF;
        return true;
    }
    size_t pos = 0;
    try {
        value = stod(s, &pos);
    } catch (...) {
        return false;
    }
    return pos == s.size() && isfinite(value);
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

bool readMatrix(const string& fileName) {
    ifstream in(fileName);
    if (!in) {
        cout << "Помилка: не вдалося відкрити файл " << fileName << endl;
        return false;
    }
    vector<vector<double> > rows;
    string line;
    while (getline(in, line)) {
        stringstream ss(line);
        string token;
        vector<double> row;
        while (ss >> token) {
            double value;
            if (!readNumber(token, value)) {
                cout << "Помилка: некоректне значення \"" << token
                     << "\" у рядку " << rows.size() + 1 << endl;
                return false;
            }
            row.push_back(value);
        }
        if (!row.empty()) rows.push_back(row);
    }
    n = rows.size();
    if (n == 0) {
        cout << "Помилка: файл не містить матриці" << endl;
        return false;
    }
    for (int i = 0; i < n; i++) {
        if ((int)rows[i].size() != n) {
            cout << "Помилка: матриця не квадратна (рядок " << i + 1 << ")" << endl;
            return false;
        }
        if (rows[i][i] != 0) {
            cout << "Помилка: на діагоналі має бути 0 (рядок " << i + 1 << ")"
                 << endl;
            return false;
        }
    }
    d = rows;
    return true;
}

// Випадковий граф для замірів: ребро з імовірністю 30 %, ваги від 1 до 100
void randomGraph(int size) {
    n = size;
    mt19937 rng(11);
    uniform_int_distribution<int> weight(1, 100), chance(0, 99);
    d.assign(n, vector<double>(n, INF));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (i == j) d[i][j] = 0;
            else if (chance(rng) < 30) d[i][j] = weight(rng);
}

void initNext() {
    nxt.assign(n, vector<int>(n, -1));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (d[i][j] != INF) nxt[i][j] = j;
}

// Оновлення рядка i для проміжної вершини k; rowK — копія рядка k
void relaxRow(int i, int k, const double* rowK) {
    double dik = d[i][k];
    if (dik == INF) return;
    double* di = d[i].data();
    int* ni = nxt[i].data();
    for (int j = 0; j < n; j++) {
        if (rowK[j] != INF && dik + rowK[j] < di[j]) {
            di[j] = dik + rowK[j];
            ni[j] = ni[k];
        }
    }
}

// Якщо від i можна дійти до від'ємного циклу, а від нього до j,
// то найкоротшого шляху з i в j не існує.
void markNegativeCycles() {
    for (int k = 0; k < n; k++) {
        if (d[k][k] >= 0) continue;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                if (d[i][k] != INF && d[k][j] != INF) {
                    d[i][j] = -INF;
                    nxt[i][j] = -1;
                }
    }
}

// Послідовна версія (працює в основному потоці)
void floydSequential() {
    initNext();
    vector<double> rowK(n);
    for (int k = 0; k < n; k++) {
        rowK = d[k];
        for (int i = 0; i < n; i++) relaxRow(i, k, rowK.data());
    }
    markNegativeCycles();
}

// Паралельна версія. Цикл по k іде послідовно; на кожному кроці
// рядки матриці розподіляються між потоками рівними блоками.
// threadTime[t] — час (с), який потік t витратив на обчислення своїх рядків.
void floydParallel(int threads, vector<double>& threadTime) {
    initNext();
    vector<double> rowK(n);
    threadTime.assign(threads, 0.0);
    #pragma omp parallel num_threads(threads)
    {
        double work = 0;
        for (int k = 0; k < n; k++) {
            #pragma omp single
            rowK = d[k];   // після single є неявний бар'єр

            double start = omp_get_wtime();
            #pragma omp for schedule(static) nowait
            for (int i = 0; i < n; i++) relaxRow(i, k, rowK.data());
            work += omp_get_wtime() - start;

            #pragma omp barrier   // крок k завершено всіма потоками
        }
        threadTime[omp_get_thread_num()] = work;
    }
    markNegativeCycles();
}

string valueText(double x) {
    if (x == INF) return "inf";
    if (x == -INF) return "-inf";
    ostringstream out;
    out << x;
    return out.str();
}

// Вершини шляху з a в b через стрілку, наприклад 1→7→4→2
string pathText(int a, int b, const string& arrow) {
    string s = to_string(a + 1);
    for (int v = a; v != b; ) {
        v = nxt[v][b];
        s += arrow + to_string(v + 1);
    }
    return s;
}

// Кількість символів у рядку UTF-8 (стрілка займає 3 байти, але 1 символ)
int textLength(const string& s) {
    int len = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) len++;
    return len;
}

// Друкує таблицю; ширина стовпця — за найдовшою клітинкою в ньому
void printTable(const vector<vector<string> >& cell) {
    vector<int> width(n, 0);
    for (int j = 0; j < n; j++)
        for (int i = 0; i < n; i++)
            width[j] = max(width[j], textLength(cell[i][j]));
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            cout << cell[i][j];
            if (j < n - 1)
                cout << string(width[j] - textLength(cell[i][j]) + 2, ' ');
        }
        cout << endl;
    }
}

void printMatrices() {
    vector<vector<string> > dist(n, vector<string>(n));
    vector<vector<string> > path(n, vector<string>(n));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            dist[i][j] = valueText(d[i][j]);
            path[i][j] = nxt[i][j] == -1 ? "-" : pathText(i, j, "→");
        }
    cout << "Матриця мінімальних відстаней:" << endl;
    printTable(dist);
    cout << endl;
    cout << "Матриця найкоротших шляхів (вершини шляху з i до j):" << endl;
    printTable(path);
}

void printPair(int a, int b) {
    cout << "Від вершини " << a + 1 << " до вершини " << b + 1 << ": ";
    if (d[a][b] == INF) {
        cout << "шляху немає" << endl;
        return;
    }
    if (d[a][b] == -INF) {
        cout << "найкоротшого шляху не існує (на шляху є від'ємний цикл)" << endl;
        return;
    }
    cout << "відстань " << valueText(d[a][b]) << ", шлях "
         << pathText(a, b, " -> ") << endl;
}

// Запускає обидві версії на однакових даних; d і nxt містять результат
// паралельної версії, повернене значення — рядки з часом роботи.
string runBoth(int threads) {
    vector<vector<double> > start = d;
    double t0 = omp_get_wtime();
    floydSequential();
    double tSeq = (omp_get_wtime() - t0) * 1000;
    vector<vector<double> > seqD = d;
    vector<vector<int> > seqNxt = nxt;

    d = start;
    vector<double> threadTime;
    t0 = omp_get_wtime();
    floydParallel(threads, threadTime);
    double tPar = (omp_get_wtime() - t0) * 1000;
    bool same = (d == seqD && nxt == seqNxt);

    ostringstream out;
    out << fixed << setprecision(4);
    out << "Послідовна версія (основний потік): " << tSeq << " мс" << endl;
    out << "Паралельна версія (потоків: " << threads << "): " << tPar
        << " мс, прискорення " << setprecision(2) << tSeq / tPar << "x" << endl;
    out << setprecision(4);
    for (int t = 0; t < threads; t++)
        out << "  потік " << t << ": " << threadTime[t] * 1000 << " мс" << endl;
    out << "Результати послідовної і паралельної версій "
        << (same ? "збігаються" : "НЕ збігаються") << endl;
    return out.str();
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Використання:" << endl;
        cout << "  ./floyd_omp файл all потоки" << endl;
        cout << "  ./floyd_omp файл pair i j потоки" << endl;
        cout << "  ./floyd_omp bench кількість_вершин потоки" << endl;
        return 1;
    }
    string first = argv[1], mode = argv[2];
    bool bench = (first == "bench" && argc == 4);
    bool all = (mode == "all" && argc == 4);
    bool pair = (mode == "pair" && argc == 6);
    if (!bench && !all && !pair) {
        cout << "Помилка: режим має бути \"all потоки\", \"pair i j потоки\""
             << " або \"bench вершини потоки\"" << endl;
        return 1;
    }
    int threads;
    if (!readInt(argv[argc - 1], 1, 64, threads)) {
        cout << "Помилка: кількість потоків має бути цілим числом від 1 до 64"
             << endl;
        return 1;
    }

    if (bench) {
        int size;
        if (!readInt(mode, 2, 5000, size)) {
            cout << "Помилка: кількість вершин має бути від 2 до 5000" << endl;
            return 1;
        }
        randomGraph(size);
        cout << "Випадковий граф: " << n << " вершин" << endl;
        cout << runBoth(threads);
        return 0;
    }

    if (!readMatrix(first)) return 1;
    int a = 1, b = 1;
    if (pair && (!readInt(argv[3], 1, n, a) || !readInt(argv[4], 1, n, b))) {
        cout << "Помилка: номери вершин мають бути від 1 до " << n << endl;
        return 1;
    }
    string times = runBoth(threads);
    cout << "Кількість вершин: " << n << endl << endl;
    if (all) printMatrices();
    else printPair(a - 1, b - 1);
    cout << endl << times;
    return 0;
}
