# TSP Benchmark Suite

System do automatycznego testowania i porównywania różnych algorytmów rozwiązywania problemu komiwojażera (TSP/ATSP).

## 🎯 Cel programu

Program służy do przeprowadzania szeroko zakrojonych eksperymentów porównawczych algorytmów TSP. Umożliwia:
- Testowanie 13 wariantów algorytmów (brute-force, branch & bound, nearest neighbor, Monte Carlo)
- Automatyczne uruchamianie serii testów na wielu instancjach
- Pomiar czasu wykonania i jakości rozwiązań
- Eksport wyników do plików CSV

## 📋 Wymagania funkcjonalne

### 1. **Plik konfiguracyjny**

Program czyta wszystkie parametry z pliku `config.yaml`:

```yaml
mode: experiment              # Tryb pracy
output_dir: results           # Katalog wynikowy
random_seed: 42               # Ziarno dla algorytmów losowych
show_progress: false          # Wyświetlanie postępu na ekranie

snapshot_times:               # Czasy snapshot (sekundy)
  - 30
  - 60
  - 120

datasets:                     # Definicje instancji
  - name: br17
    path: data/br17.atsp
    type: atsp
    optimal: 39
    count: 1                  # Liczba powtórzeń

tests:                        # Definicje testów
  - name: bab_lowest_cost_bounds
    solver: branch-and-bound
    variant: lowest_cost_bounds
    datasets: [br17]          # lub "all"
    timeout: 1800
    initial_upper: nearest_neighbor
    lower_bound: assignment
```

### 2. **Dane wejściowe**

Pliki w formacie **TSPLIB** (`.tsp`, `.atsp`) zawierają:
- Nazwę instancji (pole `NAME`)
- Wymiar problemu (pole `DIMENSION`)
- Format macierzy (np. `FULL_MATRIX`, `LOWER_DIAG_ROW`)
- Macierz odległości w sekcji `EDGE_WEIGHT_SECTION`
- Opcjonalnie: optymalną trasę w sekcji `TOUR_SECTION`

### 3. **Wyniki na ekranie**

Program może wyświetlać postęp i wyniki w czasie rzeczywistym (kontrolowane przez `show_progress`):

```
📊 Results for: br17
──────────────────────────────────────────────────
Instance:       data/br17.atsp
Method:         branch-and-bound::lowest_cost_bounds
Optimal:        39.00
Found:          39.00 [0-1-2-...]
Time:           15.234 ms
Error:          0.00 (0.00%)
Parameters:     nodes_explored=1234, nodes_pruned=5678
```

Dla instancji < 16 miast wyświetlana jest pełna trasa.

### 4. **Zapis wyników**

Wyniki zapisywane są automatycznie do plików CSV w katalogu `output_dir`:

**Format CSV:**
```
Instance,Method,Optimal_value,Optimal_tour,Found_value,Found_tour,
Execution_time[ms],Absolute_error,Relative_error,Relative_error[%],
[parametry_algorytmu],Average_time[ms]
```

Nazewnictwo: `{nazwa_testu}_{nazwa_datasetu}.csv`

### 5. **Bez interakcji użytkownika**

Program działa **w pełni autonomicznie**:
- Brak menu interaktywnego
- Brak wprowadzania danych z klawiatury
- Wszystkie parametry z pliku konfiguracyjnego
- Automatyczne generowanie wyników

## 🏗️ Struktura kodu

```
pea-tsp-2/
├── main.cpp                          # Punkt wejścia
├── config.yaml                       # Konfiguracja
├── CMakeLists.txt                    # Build system
├── src/
│   ├── config.h/cpp                  # Parser YAML
│   ├── tsp_instance.h/cpp            # Wczytywanie TSPLIB
│   ├── result_writer.h/cpp           # Eksport CSV
│   ├── tester.h/cpp                  # Orkiestrator testów
│   └── algorithms/
│       ├── brute_force_solver.h/cpp           # 3 warianty
│       ├── branch_and_bound_solver.h/cpp      # 6 wariantów
│       ├── nearest_neighbor_solver.h/cpp      # 4 warianty
│       └── monte_carlo_solver.h/cpp           # 1 wariant
└── data/                             # Instancje TSPLIB
```

## 🔬 Zaimplementowane algorytmy

### Brute Force (3 warianty)
- `dfs` - przeszukiwanie w głąb (**rekurencja**)
- `bfs` - przeszukiwanie wszerz (**kolejka** `std::queue`)
- `next_permutation` - generowanie permutacji (iteracyjnie)

### Branch & Bound (6 wariantów)
- `dfs_upper` - DFS z ograniczeniem górnym (**rekurencja**)
- `dfs_bounds` - DFS z dolnym i górnym ograniczeniem (**rekurencja**)
- `bfs_upper` - BFS z ograniczeniem górnym (**kolejka** `std::queue`)
- `bfs_bounds` - BFS z oboma ograniczeniami (**kolejka** `std::queue`)
- `lowest_cost_upper` - kolejka priorytetowa z ograniczeniem górnym (**priority queue**)
- `lowest_cost_bounds` - kolejka priorytetowa z oboma ograniczeniami (**priority queue**)

### Nearest Neighbor (4 warianty)
- `default` - zachłanny od miasta 0 (iteracyjnie)
- `branching` - rozgałęzienia (top-k) (iteracyjnie)
- `multi_start` - start ze wszystkich miast (iteracyjnie)
- `multi_start_branching` - kombinacja obu (iteracyjnie)

### Monte Carlo (1 wariant)
- `monte_carlo` - losowe próbkowanie tras (iteracyjnie)

## 🧠 Szczegóły implementacji algorytmów

### Brute Force

**DFS (rekurencja)**
- Przeszukuje drzewo rozwiązań w głąb
- Używa stosu wywołań rekurencyjnych
- Backtracking po odwiedzeniu wszystkich węzłów potomnych
- Timeout sprawdzany przed każdym wywołaniem rekurencyjnym

**BFS (kolejka)**
- Przeszukuje drzewo rozwiązań wszerz
- Używa `std::queue` do przechowywania stanów
- Każdy stan zawiera częściową trasę i zbiór odwiedzonych miast
- Większe zużycie pamięci niż DFS (przechowuje cały poziom)

**Next Permutation (iteracyjne)**
- Generuje wszystkie permutacje miast (oprócz startu = 0)
- Używa `std::next_permutation` z STL
- Najwolniejsze, ale najprostsze w implementacji
- Minimalne zużycie pamięci

### Branch & Bound

**Pruning (przycinanie gałęzi)**:
- **Upper bound**: jeśli koszt częściowej trasy ≥ najlepsze rozwiązanie → **prune**
- **Lower bound**: jeśli dolne ograniczenie ≥ upper bound → **prune**

**Dolne ograniczenie** (lower bound):
- Dla każdego nieodwiedzonego miasta: dodaj najkrótszą krawędź wychodzącą
- Dla ostatniego miasta w trasie: dodaj najkrótszą krawędź do nieodwiedzonego
- Proste, szybkie do obliczenia, słabsze niż assignment problem

**Warianty**:
- **DFS** (upper/bounds): rekurencja, backtracking, niskie zużycie pamięci
- **BFS** (upper/bounds): kolejka, przeszukiwanie poziomami, wysokie zużycie pamięci
- **Lowest cost** (upper/bounds): `std::priority_queue`, zawsze eksploruje najtańszy węzeł, best-first search

**Initial upper bound**:
- Można ustawić początkowe ograniczenie górne (np. z Nearest Neighbor)
- Przyspiesza pruning od samego początku
- W konfiguracji: `initial_upper: nearest_neighbor`

### Nearest Neighbor

**Default**:
- Start z miasta 0
- W każdym kroku: wybierz najbliższe nieodwiedzone miasto
- Zachłanny, szybki, deterministyczny
- Nie gwarantuje optymalności

**Branching** (k=3):
- W każdym kroku: rozważ **top-3** najbliższe miasta
- Tworzy drzewo możliwości (3 gałęzie na poziom)
- Przechowuje częściowe trasy w pamięci
- Zwraca najlepszą kompletną trasę
- Eksponencjalny wzrost pamięci: O(3^n)

**Multi-start**:
- Uruchamia greedy NN z każdego miasta jako startu
- Wykonuje **n** iteracji (n = liczba miast)
- Wybiera najlepszy wynik
- Liniowy wzrost czasu: O(n²)

**Multi-start + Branching**:
- Kombinacja obu: dla każdego startu wykonuje branching
- Najdokładniejszy, ale najwolniejszy wariant NN
- Pamięć: O(n × 3^n), czas: O(n × 3^n)

### Monte Carlo

**Losowe próbkowanie**:
- Generator: `std::mt19937` z seedem z konfiguracji
- W każdej iteracji: `std::shuffle` pozostałych miast (start = 0)
- Seed kontroluje powtarzalność wyników
- Każda trasa jest **unikalna** dzięki shufflowi

**Deduplikacja** (opcjonalna):
- Hash tras: `Σ(city × multiplier^i)` gdzie multiplier = 1000003 (duża liczba pierwsza)
- Przechowuje hasze w `std::set`
- Zlicza unikalne trasy
- Koszt pamięci: O(liczba unikalnych tras)

**Early stopping**:
- Zatrzymuje się, jeśli brak poprawy przez N sekund
- Ustawiane w config: `early_stop_seconds: 30`
- Oszczędza czas dla dużych instancji

**Max unique tours**:
- Limit unikalnych tras do znalezienia
- Config: `max_unique_tours: 50000`
- Gwarantuje zakończenie dla małych instancji

## 📊 Pomiar wydajności

### Czas wykonania
- Precyzja: mikrosekundy (`std::chrono::high_resolution_clock`)
- Wynik w milisekundach (ms)
- Obejmuje cały proces algorytmu (bez wczytywania danych)

### Pamięć (Peak Memory)
- **macOS**: `task_info()` - Resident Set Size
- **Linux**: `/proc/self/status` - VmRSS
- **Windows**: `GetProcessMemoryInfo()` - Working Set Size
- Mierzone: różnica między szczytem a baseline
- Jednostka: kilobajty (KB)
- Uwzględnia wszystkie struktury danych algorytmu

## 🚀 Kompilacja i uruchomienie

```bash
# Budowanie
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=[ścieżka_do_vcpkg]/scripts/buildsystems/vcpkg.cmake
cmake --build build

# Uruchomienie
./build/pea_tsp_2 [config.yaml]
```

## 📦 Wymagania

- **C++23**
- **yaml-cpp** (przez vcpkg)
- **CLion** lub inny IDE z obsługą CMake
- **macOS** / Linux / Windows

## 📊 Przykładowe użycie

```bash
# Uruchom z domyślnym config.yaml
./build/pea_tsp_2

# Uruchom z własną konfiguracją
./build/pea_tsp_2 my_experiments.yaml

# Wyniki w katalogu results/
ls results/
# bab_lowest_cost_bounds_br17.csv
# nn_default_br17.csv
# ...
```

## 📝 Uwagi

- Timeout kontroluje maksymalny czas wykonania pojedynczego testu
- Dla algorytmów B&B można ustawić początkowe ograniczenie górne (np. z nearest neighbor)
- Monte Carlo obsługuje deduplikację tras i wczesne zatrzymanie
- Program automatycznie tworzy katalog `output_dir` jeśli nie istnieje