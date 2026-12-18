#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <limits>
using namespace std;

// Лабораторна робота 2. Алгоритм Флойда–Уоршелла (варіант 11)
// Запуск:  ./floyd файл all
//          ./floyd файл pair i j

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

bool readVertex(const string& s, int& v) {
    size_t pos = 0;
    try {
        v = stoi(s, &pos);
    } catch (...) {
        return false;
    }
    return pos == s.size() && v >= 1 && v <= n;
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

void floyd() {
    nxt.assign(n, vector<int>(n, -1));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (d[i][j] != INF) nxt[i][j] = j;

    for (int k = 0; k < n; k++) {
        vector<double> rowK = d[k];
        for (int i = 0; i < n; i++) {
            double dik = d[i][k];
            if (dik == INF) continue;
            for (int j = 0; j < n; j++) {
                if (rowK[j] != INF && dik + rowK[j] < d[i][j]) {
                    d[i][j] = dik + rowK[j];
                    nxt[i][j] = nxt[i][k];
                }
            }
        }
    }

    // Якщо від i можна дійти до від'ємного циклу, а від нього до j,
    // то найкоротшого шляху з i в j не існує.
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

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Використання:" << endl;
        cout << "  ./floyd файл all" << endl;
        cout << "  ./floyd файл pair i j" << endl;
        return 1;
    }
    string mode = argv[2];
    if (!(mode == "all" && argc == 3) && !(mode == "pair" && argc == 5)) {
        cout << "Помилка: режим має бути \"all\" або \"pair i j\"" << endl;
        return 1;
    }
    if (!readMatrix(argv[1])) return 1;

    int a = 0, b = 0;
    if (mode == "pair") {
        if (!readVertex(argv[3], a) || !readVertex(argv[4], b)) {
            cout << "Помилка: номери вершин мають бути від 1 до " << n << endl;
            return 1;
        }
        a--;
        b--;
    }

    floyd();

    cout << "Кількість вершин: " << n << endl << endl;
    if (mode == "all") printMatrices();
    else printPair(a, b);
    return 0;
}
