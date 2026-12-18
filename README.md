# Паралельні та розподілені обчислення — лабораторні роботи 2–4 (C++)

**Студент:** Окончук Владислав Володимирович  
**Варіант:** 11

## Як завантажити

Зелена кнопка **Code** → **Download ZIP**, потім розпакувати архів.

## Що в репозиторії

| Папка | Тема | Програми | Звіт |
|---|---|---|---|
| [ЛР_2](ЛР_2) | Алгоритм Флойда–Уоршелла | `floyd.cpp` | `ЛР_2_Окончук_варіант_11.docx` |
| [ЛР_3](ЛР_3) | OpenMP: поліном і паралельний Флойд | `poly_openmp.cpp`, `floyd_omp.cpp` | `ЛР_3_Окончук_варіант_11.docx` |
| [ЛР_4](ЛР_4) | MPI: обчислення полінома | `poly_mpi.cpp` | `ЛР_4_Окончук_варіант_11.docx` |

У папках `дані/` лежать тестові матриці (тести 1–10 з методичних вказівок, граф варіанта 11 і два файли з помилками). Детальні команди для кожної роботи — у файлі `Запуск.txt` у її папці.

## Збирання і запуск

Потрібен компілятор з підтримкою C++17. Для ЛР 3 — OpenMP, для ЛР 4 — MPI (MPICH або MS-MPI).

### Linux (g++)

```bash
cd ЛР_2 && g++ -O2 -std=c++17 floyd.cpp -o floyd && ./floyd дані/variant11.txt pair 1 5
cd ЛР_3 && g++ -O2 -std=c++17 -fopenmp poly_openmp.cpp -o poly_openmp && ./poly_openmp 1000000 2 4 8
cd ЛР_3 && g++ -O2 -std=c++17 -fopenmp floyd_omp.cpp -o floyd_omp && ./floyd_omp дані/test2.txt all 4
cd ЛР_4 && mpicxx -O2 -std=c++17 poly_mpi.cpp -o poly_mpi && mpiexec -n 4 ./poly_mpi 1000000
```

### macOS (clang + Homebrew: `brew install libomp mpich`)

```bash
cd ЛР_2 && clang++ -O2 -std=c++17 floyd.cpp -o floyd && ./floyd дані/variant11.txt pair 1 5
cd ЛР_3 && clang++ -O2 -std=c++17 -Xpreprocessor -fopenmp -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp floyd_omp.cpp -o floyd_omp && ./floyd_omp дані/test2.txt all 4
cd ЛР_4 && mpicxx -O2 -std=c++17 poly_mpi.cpp -o poly_mpi && mpiexec -n 4 ./poly_mpi 1000000
```

### Windows (Visual Studio)

Створити консольний проєкт C++ і додати потрібний `.cpp`. Для ЛР 3 увімкнути *C/C++ → Мова → Підтримка OpenMP*. Для ЛР 4 встановити MS-MPI SDK і запускати `mpiexec -n 4 poly_mpi.exe 1000000`.

У ЛР 3 і ЛР 4 програма сама порівнює паралельний результат з послідовним і пише «збігається», якщо вони однакові.
