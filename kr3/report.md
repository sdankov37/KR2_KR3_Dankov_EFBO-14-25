# Контрольная работа № 3

| | |
|---|---|
| **Дисциплина** | Алгоритмы и структуры данных |
| **Работа** | КР-3 |
| **Тема** | Максимальный поток и минимальный разрез: алгоритмы Форда — Фалкерсона и Эдмондса — Карпа. Сравнение ручной реализации и библиотечного решения |
| **Исполнитель** | Данков Степан |
| **Группа** | ЭФБО-14-25 |
| **Год** | 2026 |

---

## 1. Цель работы и что сравниваем

**Цель:** решить задачи рабочей тетради 3 о максимальном потоке и минимальном разрезе двумя способами и показать, чем библиотечное решение хуже ручного для учебной задачи. Речь о скрытой подмене алгоритма, неявных допущениях о ёмкостях, неожиданном поведении на граничных данных и невозможности показать ход решения.

**Алгоритмы:**
- **Форд — Фалкерсон:** увеличивающий путь ищется обходом в глубину (DFS).
- **Эдмондс — Карп:** тот же метод, но путь ищется обходом в ширину (BFS).

Минимальный разрез в обоих случаях строится по остаточной сети после завершения алгоритма.

**Подходы:**

| | Подход A — «ванильный» | Подход B — «библиотечный» |
|---|---|---|
| Язык | C++17 | Python 3.11 |
| Что можно | только `vector`, `string` | networkx; numpy и scipy — для демонстрации ловушек |
| Что нельзя | `<algorithm>`, `queue`, `stack`, `map` | — |
| Файл | `vanilla/main.cpp` | `libs/main.py` |

Важная оговорка: **в networkx нет алгоритма Форда — Фалкерсона с DFS.** `nx.maximum_flow` по умолчанию запускает другой алгоритм, preflow_push. Поэтому в подходе B вместо Форда — Фалкерсона стоит «то, что библиотека делает по умолчанию», и это само по себе первое слабое место.

## 2. Постановка задач

Все сети взяты из рабочей тетради 3. Рёбра, данные только рисунком, переписаны вручную.

| № | Задача | Найти | Поток (A и B совпали) | Итерации FF / EK (только A) | Минимальный разрез (A) |
|---|---|---|---|---|---|
| 1 | Задание 1 | поток 1 → 6 | **7** | 3 / 3 | {2→3, 4→5} |
| 2 | Задание 2 | поток S → T | **10** | 3 / 2 | {F→T} |
| 3 | Задание 3* | поток S → T | **7** | 2 / 2 | {F→T} |
| 4 | Повышенная 1 | поток 1 → 9 | **28** | 3 / 3 | {1→2} |
| 5 | Повышенная 2 | поток S → T | **7** | 2 / 2 | {E→F} |
| 6 | Повышенная 3 | поток S → T | **22** | 4 / 5 | {I→T, J→T, K→T} |
| 7 | Повышенная 4 (Эдмондс — Карп, остаточная сеть по шагам) | поток S → T | **14** | 3 / 3 | {S→B, A→C} |

\* В тексте задания сказано «из 1 в 6», но на рисунке вершины подписаны S, A…F, T. Поток посчитан из S в T.

**Повышенная 4, решение Эдмондсом — Карпом.** Программа `vanilla/main.cpp` печатает остаточную сеть после каждого шага.
1. S → A → C → T, прирост +9, поток 9.
2. S → B → C → T, прирост +1, поток 10.
3. S → B → D → T, прирост +4, поток 14.

Итог: поток 14 за 3 итерации, разрез S' = {S, A}, рёбра разреза S→B (5) + A→C (9) = 14.

Граничные случаи:

| Случай | Ожидается | A (C++) | B (networkx) |
|---|---|---|---|
| Параллельные рёбра S→A 3 и 4 | 7 | 7 | 7, но только с ручным суммированием; без него 4 (слабое место 5) |
| Сток недостижим | 0 | 0, пустой разрез | 0 |
| Неориентированная сеть | 5 | 5, S' = {S} | 5, S' = {S, A, B} (слабое место 7) |
| Поток 3·10⁹ | 3 000 000 000 | верно (`long long`) | networkx верно; scipy на ёмкости 3·10⁹ даёт 0 (слабое место 10) |
| Сгенерированная сеть, 300 вершин | FF = EK = разрез | 2614; FF — **236** итераций, EK — **15** | итерации недоступны |
| Отрицательная ёмкость | ошибка в данных | сообщение | сообщение (ручная проверка; сама библиотека выдала бы 0, слабое место 4) |

## 3. Листинги

### 3.1. Подход A — `vanilla/main.cpp`

```cpp
// ============================================================================
// КР-3. Максимальный поток и минимальный разрез. Подход A — «ванильный»:
// C++17, всё с нуля. Разрешены только vector и string, без <algorithm>,
// queue, stack, map.
//
// 1) Форд — Фалкерсон (увеличивающий путь ищется обходом в ГЛУБИНУ, DFS)
//    Время O(E * |f|), где |f| — величина максимального потока (при целых
//    ёмкостях каждая итерация добавляет хотя бы 1). Память O(V + E).
//    Идея: пока в остаточной сети есть путь s -> t, проталкиваем по нему
//    поток, равный минимальному остатку на пути (узкому месту).
//    Ограничения: время зависит от величины ёмкостей; при дробных ёмкостях
//    алгоритм может не завершиться. Поэтому ёмкости здесь целые.
//
// 2) Эдмондс — Карп (тот же метод, но путь ищется обходом в ШИРИНУ, BFS)
//    Время O(V * E^2), не зависит от ёмкостей. Память O(V + E).
//    Идея: BFS находит кратчайший по числу рёбер путь. Расстояния до вершин
//    в остаточной сети не убывают, поэтому итераций не больше O(V * E).
//
// Минимальный разрез (для обоих): после завершения S' — вершины, достижимые
// из s по дугам с остатком > 0. Рёбра S' -> T' насыщены, и их сумма равна
// максимальному потоку (теорема Форда — Фалкерсона).
//
// Сети заданы прямо в коде: функции setup...() в конце файла.
// ============================================================================
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

const long long MAX_C = 1000000000;  // ёмкость <= 1e9: сумма потока помещается в long long

// Почему дуги хранятся ПАРАМИ (i и i^1): у каждой дуги есть обратная.
// Проталкивая x по дуге i, мы уменьшаем остаток i и увеличиваем остаток i^1.
// Обратная дуга позволяет «отменить» ранее пущенный поток. Без неё жадный
// выбор путей может застрять на неоптимальном потоке.
struct Arc { int from, to; long long cap, flow; };
struct EdgeSpec { string from, to; long long cap; };

struct Network {
    string title;
    bool directed = true;
    bool showResidual = false;  // печатать остаточную сеть после каждого шага (задание 4)
    vector<string> names;
    vector<Arc> arcs;          // arcs[2k] — ребро k из условия, arcs[2k+1] — обратная к нему
    vector<vector<int>> adj;   // adj[v] — номера дуг, выходящих из v (прямых и обратных)
    int s = -1, t = -1;
    long long expected = 0;

    int n() const { return (int)names.size(); }
    long long residual(int a) const { return arcs[a].cap - arcs[a].flow; }
    int find(const string& name) const {
        for (int i = 0; i < n(); i++)
            if (names[i] == name) return i;
        return -1;
    }
    int vertex(const string& name) {
        int i = find(name);
        if (i >= 0) return i;
        names.push_back(name);
        adj.push_back({});
        return n() - 1;
    }
};

Network makeNetwork(const string& title, bool directed, const vector<EdgeSpec>& edges, const string& source,
                    const string& sink, long long expected, bool showResidual = false) {
    Network g;
    g.title = title;
    g.directed = directed;
    g.expected = expected;
    g.showResidual = showResidual;
    if (edges.empty()) throw invalid_argument("в сети нет рёбер");
    for (const EdgeSpec& e : edges) {
        if (e.from.empty() || e.to.empty()) throw invalid_argument("пустое имя вершины");
        if (e.from == e.to) throw invalid_argument("петля " + e.from + " -> " + e.to + " в сети не имеет смысла");
        if (e.cap < 0) throw invalid_argument("отрицательная ёмкость у ребра " + e.from + " -> " + e.to);
        if (e.cap > MAX_C) throw invalid_argument("ёмкость ребра " + e.from + " -> " + e.to + " больше 1e9");
        int u = g.vertex(e.from), v = g.vertex(e.to);
        // Обратная дуга орграфа имеет ёмкость 0: «вернуть» можно только то,
        // что уже пустили. У неориентированного ребра ёмкость c в обе стороны.
        g.adj[u].push_back((int)g.arcs.size());
        g.arcs.push_back({u, v, e.cap, 0});
        g.adj[v].push_back((int)g.arcs.size());
        g.arcs.push_back({v, u, directed ? 0 : e.cap, 0});
    }
    g.s = g.find(source);
    g.t = g.find(sink);
    if (g.s < 0) throw invalid_argument("истока '" + source + "' нет в сети");
    if (g.t < 0) throw invalid_argument("стока '" + sink + "' нет в сети");
    if (g.s == g.t) throw invalid_argument("исток и сток совпадают");
    return g;
}

// ---------------------------------------------------------------------------
// Поиск увеличивающего пути. Результат — parentArc[v]: дуга, по которой пришли в v.
// ---------------------------------------------------------------------------

// DFS (Форд — Фалкерсон). Рекурсия: глубина не больше числа вершин.
// Идём по первой подходящей дуге как можно дальше; путь может быть длинным
// и извилистым, с маленьким узким местом. Поэтому итераций бывает много.
bool findPathDFS(const Network& g, int v, vector<bool>& seen, vector<int>& parentArc) {
    if (v == g.t) return true;
    seen[v] = true;
    for (int a : g.adj[v]) {
        int u = g.arcs[a].to;
        if (!seen[u] && g.residual(a) > 0) {  // ходим только по дугам с остатком
            parentArc[u] = a;
            if (findPathDFS(g, u, seen, parentArc)) return true;
        }
    }
    return false;
}

// BFS (Эдмондс — Карп). Очередь — vector + индекс головы (std::queue не берём).
// Первый найденный путь — кратчайший по числу рёбер.
bool findPathBFS(const Network& g, vector<int>& parentArc) {
    vector<bool> seen(g.n(), false);
    vector<int> queue{g.s};
    seen[g.s] = true;
    for (size_t head = 0; head < queue.size(); head++) {
        int v = queue[head];
        for (int a : g.adj[v]) {
            int u = g.arcs[a].to;
            if (!seen[u] && g.residual(a) > 0) {
                seen[u] = true;
                parentArc[u] = a;
                if (u == g.t) return true;
                queue.push_back(u);
            }
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// Общий цикл метода Форда — Фалкерсона. Сеть передаётся ПО ЗНАЧЕНИЮ:
// каждый алгоритм работает со своей копией и не портит поток другому.
// ---------------------------------------------------------------------------
struct FlowResult {
    Network net;  // сеть с итоговым потоком (из неё строится разрез)
    long long value = 0;
    int iterations = 0;
    string log;
};

string pathStr(const Network& g, const vector<int>& parentArc) {
    string s = g.names[g.t];
    for (int v = g.t; v != g.s; v = g.arcs[parentArc[v]].from) s = g.names[g.arcs[parentArc[v]].from] + " -> " + s;
    return s;
}

string flowTable(const Network& g) {
    string r;
    for (size_t a = 0; a < g.arcs.size(); a += 2) {
        int k = (int)a;
        if (!g.directed && g.arcs[k].flow < 0) k ^= 1;  // неориентированное: по направлению потока
        const Arc& A = g.arcs[k];
        r += "    " + g.names[A.from] + " -> " + g.names[A.to] + "\t" + to_string(A.flow) + " / " + to_string(A.cap) +
             "\tостаток вперёд " + to_string(g.residual(k)) + ", назад " + to_string(g.residual(k ^ 1)) + "\n";
    }
    return r;
}

FlowResult maxFlow(Network g, bool useBFS, bool writeLog) {
    FlowResult r;
    vector<int> parentArc(g.n(), -1);
    while (true) {
        bool found;
        if (useBFS) {
            found = findPathBFS(g, parentArc);
        } else {
            vector<bool> seen(g.n(), false);
            found = findPathDFS(g, g.s, seen, parentArc);
        }
        if (!found) break;  // пути нет — поток максимален

        // Узкое место: минимальный остаток на пути (ручной минимум вместо std::min)
        long long x = -1;
        for (int v = g.t; v != g.s; v = g.arcs[parentArc[v]].from)
            if (x < 0 || g.residual(parentArc[v]) < x) x = g.residual(parentArc[v]);
        // Проталкивание: по прямой дуге +x, по парной ей (a ^ 1) -x
        for (int v = g.t; v != g.s; v = g.arcs[parentArc[v]].from) {
            g.arcs[parentArc[v]].flow += x;
            g.arcs[parentArc[v] ^ 1].flow -= x;
        }
        r.value += x;
        r.iterations++;
        if (writeLog) {
            r.log += "  " + to_string(r.iterations) + ") " + pathStr(g, parentArc) + "   +" + to_string(x) +
                     "   (поток = " + to_string(r.value) + ")\n";
            if (g.showResidual) r.log += "   остаточная сеть после шага " + to_string(r.iterations) + ":\n" + flowTable(g);
        }
    }
    r.net = g;
    return r;
}

// Минимальный разрез: S' — вершины, достижимые из s по дугам с остатком > 0
string minCut(const Network& g, long long& capacity) {
    vector<bool> inS(g.n(), false);
    vector<int> queue{g.s};
    inS[g.s] = true;
    for (size_t h = 0; h < queue.size(); h++)
        for (int a : g.adj[queue[h]])
            if (g.residual(a) > 0 && !inS[g.arcs[a].to]) {
                inS[g.arcs[a].to] = true;
                queue.push_back(g.arcs[a].to);
            }
    string S, T, cut;
    for (int v = 0; v < g.n(); v++) {
        string& part = inS[v] ? S : T;
        part += (part.empty() ? "" : ", ") + g.names[v];
    }
    capacity = 0;
    // Перебираем только дуги из условия (у орграфа — чётные; у неориентированного — обе)
    for (size_t a = 0; a < g.arcs.size(); a++) {
        const Arc& A = g.arcs[a];
        if ((a % 2 == 0 || !g.directed) && inS[A.from] && !inS[A.to]) {
            capacity += A.cap;
            cut += "  " + g.names[A.from] + " -> " + g.names[A.to] + " (" + to_string(A.cap) + ")";
        }
    }
    return "S' = {" + S + "}, T' = {" + T + "}; рёбра разреза:" + (cut.empty() ? " нет" : cut);
}

void solve(const Network& g) {
    cout << "\n=== " << g.title << " ===\n";
    cout << "Вершин: " << g.n() << ", рёбер: " << g.arcs.size() / 2 << (g.directed ? ", орграф" : ", неориентированная")
         << ". Поток " << g.names[g.s] << " -> " << g.names[g.t] << ", ожидаемый ответ: " << g.expected << "\n";
    bool small = g.n() <= 20;  // журнал печатаем только для сетей из тетради
    FlowResult ff = maxFlow(g, false, small);
    FlowResult ek = maxFlow(g, true, small);
    if (small) {
        cout << "Форд — Фалкерсон (DFS), увеличивающие пути:\n" << ff.log;
        cout << "Эдмондс — Карп (BFS), увеличивающие пути:\n" << ek.log;
        cout << "Итоговый поток по рёбрам, Форд — Фалкерсон:\n" << flowTable(ff.net);
        cout << "Итоговый поток по рёбрам, Эдмондс — Карп:\n" << flowTable(ek.net);
    }
    long long cutCap;
    string cut = minCut(ek.net, cutCap);
    cout << "Максимальный поток: Форд — Фалкерсон = " << ff.value << " (итераций " << ff.iterations
         << "), Эдмондс — Карп = " << ek.value << " (итераций " << ek.iterations << ")\n";
    cout << "Минимальный разрез: " << cut << "\n";
    cout << "Ёмкость разреза = " << cutCap << (cutCap == ek.value ? " = максимальному потоку" : " — ОШИБКА") << "\n";
    bool ok = ff.value == g.expected && ek.value == g.expected && cutCap == ek.value;
    cout << "Сверка с ожидаемым: " << (ok ? "совпадает" : "НЕ СОВПАДАЕТ") << "\n";
}

// ---------------------------------------------------------------------------
// Сети (рёбра с рисунков рабочей тетради 3 переписаны вручную)
// ---------------------------------------------------------------------------
Network setupTask1() {
    return makeNetwork("Тетрадь 3, задание 1: поток из 1 в 6", true,
                       {{"1", "2", 3}, {"1", "4", 5}, {"4", "2", 4}, {"2", "3", 5}, {"3", "6", 5}, {"3", "5", 6},
                        {"4", "5", 2}, {"5", "6", 7}},
                       "1", "6", 7);
}
Network setupTask2() {
    return makeNetwork("Тетрадь 3, задание 2", true,
                       {{"S", "A", 10}, {"S", "B", 5}, {"A", "C", 8}, {"B", "D", 6}, {"C", "E", 6}, {"C", "D", 3},
                        {"D", "F", 5}, {"E", "F", 8}, {"F", "T", 10}},
                       "S", "T", 10);
}
Network setupTask3() {
    // В тексте «из 1 в 6», на рисунке вершины S..T — считаем из S в T.
    return makeNetwork("Тетрадь 3, задание 3", true,
                       {{"S", "A", 12}, {"S", "B", 7}, {"A", "C", 5}, {"B", "C", 3}, {"C", "E", 6}, {"C", "D", 10},
                        {"D", "E", 5}, {"D", "F", 4}, {"E", "F", 5}, {"F", "T", 7}},
                       "S", "T", 7);
}
Network setupHard1() {
    return makeNetwork("Тетрадь 3, повышенная 1: поток из 1 в 9", true,
                       {{"5", "1", 41}, {"1", "2", 28}, {"2", "3", 23}, {"2", "7", 5}, {"3", "5", 23}, {"3", "4", 19},
                        {"3", "7", 47}, {"4", "5", 46}, {"4", "6", 12}, {"5", "9", 21}, {"6", "9", 17}, {"7", "8", 11},
                        {"8", "9", 43}},
                       "1", "9", 28);
}
Network setupHard2() {
    return makeNetwork("Тетрадь 3, повышенная 2", true,
                       {{"S", "A", 9}, {"S", "B", 7}, {"A", "C", 4}, {"B", "D", 6}, {"C", "E", 8}, {"D", "E", 5},
                        {"E", "F", 7}, {"F", "G", 9}, {"G", "T", 10}},
                       "S", "T", 7);
}
Network setupHard3() {
    return makeNetwork("Тетрадь 3, повышенная 3", true,
                       {{"S", "A", 10}, {"S", "B", 15}, {"A", "C", 10}, {"A", "D", 5}, {"B", "D", 10}, {"B", "E", 10},
                        {"C", "F", 10}, {"D", "F", 10}, {"D", "G", 5}, {"E", "G", 10}, {"E", "H", 5}, {"F", "I", 10},
                        {"G", "I", 10}, {"G", "J", 5}, {"H", "J", 10}, {"I", "K", 15}, {"I", "T", 5}, {"J", "K", 10},
                        {"J", "T", 7}, {"K", "T", 10}},
                       "S", "T", 22);
}
Network setupHard4() {
    // Задание требует Эдмондса — Карпа с остаточной сетью после каждого шага.
    return makeNetwork("Тетрадь 3, повышенная 4 (с остаточной сетью по шагам)", true,
                       {{"S", "A", 10}, {"S", "B", 5}, {"A", "C", 9}, {"B", "C", 4}, {"B", "D", 8}, {"C", "T", 10},
                        {"D", "T", 10}},
                       "S", "T", 14, true);
}
// --- граничные случаи: на них библиотеки ведут себя неожиданно (см. libs/main.py)
Network setupParallel() {
    return makeNetwork("Граничный случай: параллельные рёбра S -> A (3 и 4)", true,
                       {{"S", "A", 3}, {"S", "A", 4}, {"A", "T", 10}}, "S", "T", 7);
}
Network setupDisconnected() {
    return makeNetwork("Граничный случай: сток недостижим", true, {{"S", "A", 5}, {"B", "T", 5}}, "S", "T", 0);
}
Network setupUndirected() {
    return makeNetwork("Граничный случай: неориентированная сеть", false,
                       {{"S", "A", 3}, {"S", "B", 2}, {"A", "B", 1}, {"A", "T", 2}, {"B", "T", 3}}, "S", "T", 5);
}
Network setupBigCapacity() {
    // Три ребра по 1e9: поток 3e9 не помещается в int32 (scipy здесь ошибается, см. libs)
    return makeNetwork("Граничный случай: поток 3·10^9 > int32", true,
                       {{"S", "A", 1000000000}, {"S", "B", 1000000000}, {"S", "C", 1000000000},
                        {"A", "T", 1000000000}, {"B", "T", 1000000000}, {"C", "T", 1000000000}},
                       "S", "T", 3000000000LL);
}
Network setupGenerated() {
    // Случайная сеть (свой генератор: линейный конгруэнтный, <random> не нужен).
    // Нужна, чтобы показать, во сколько раз DFS делает больше итераций, чем BFS.
    // Ответ заранее неизвестен; expected = -1 означает «сверить FF и EK между собой».
    vector<EdgeSpec> edges;
    unsigned long long seed = 12345;
    auto rnd = [&seed](int mod) {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        return (int)((seed >> 33) % (unsigned long long)mod);
    };
    const int n = 300;
    for (int v = 1; v < n; v++) edges.push_back({to_string(v), to_string(v + 1), 500 + rnd(500)});  // «хребет» 1..n
    for (int i = 0; i < 4 * n; i++) {
        int a = 1 + rnd(n), b = 1 + rnd(n);
        if (a != b) edges.push_back({to_string(a), to_string(b), 1 + rnd(1000)});
    }
    return makeNetwork("Сгенерированная сеть: 300 вершин, ~1500 рёбер (только счётчики)", true, edges, "1", "300", -1);
}
Network setupBadData() {
    return makeNetwork("Ошибка в данных: отрицательная ёмкость", true, {{"S", "T", -5}}, "S", "T", 0);
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
    Network (*setups[])() = {setupTask1,    setupTask2,       setupTask3,      setupHard1,
                             setupHard2,    setupHard3,       setupHard4,      setupParallel,
                             setupDisconnected, setupUndirected, setupBigCapacity, setupGenerated,
                             setupBadData};
    for (auto setup : setups) {
        try {
            Network g = setup();
            if (g.expected < 0) {  // сгенерированная сеть: эталона нет, сверяем алгоритмы между собой
                FlowResult ff = maxFlow(g, false, false), ek = maxFlow(g, true, false);
                long long cutCap;
                minCut(ek.net, cutCap);
                cout << "\n=== " << g.title << " ===\n";
                cout << "Форд — Фалкерсон (DFS): поток " << ff.value << ", итераций " << ff.iterations << "\n";
                cout << "Эдмондс — Карп (BFS):   поток " << ek.value << ", итераций " << ek.iterations << "\n";
                cout << "Ёмкость минимального разреза: " << cutCap << "\n";
                cout << "Сверка FF = EK = разрез: "
                     << (ff.value == ek.value && ek.value == cutCap ? "совпадает" : "НЕ СОВПАДАЕТ") << "\n";
            } else {
                solve(g);
            }
        } catch (const exception& e) {
            cout << "\n=== Сеть не собрана ===\nОшибка в данных: " << e.what() << "\n";
        }
    }
}
```

### 3.2. Подход B — `libs/main.py`

```python
"""
============================================================================
КР-3. Максимальный поток и минимальный разрез. Подход B — «библиотечный»:
Python 3.11 + networkx (основное решение), numpy и scipy (только для
демонстрации ловушек).

1) «Форд — Фалкерсон»: networkx.maximum_flow(G, s, t) без параметров.
   ВНИМАНИЕ: в networkx НЕТ Форда — Фалкерсона с поиском пути в глубину.
   maximum_flow по умолчанию вызывает preflow_push (алгоритм проталкивания
   предпотока Голдберга — Тарьяна), а не метод увеличивающих путей.
   Время preflow_push O(V^2 * sqrt(E)), память O(V + E) плюс остаточная сеть
   из словарей. Идея другая: вершины временно «переполняются» потоком,
   излишек проталкивается дальше или обратно, а путей нет вообще.

2) Эдмондс — Карп: networkx.maximum_flow(..., flow_func=edmonds_karp).
   Время O(V * E^2), память O(V + E). Идея та же, что в C++: увеличивающий
   путь ищется BFS. Но пути, число итераций и остаточную сеть по шагам
   библиотека наружу не отдаёт.

Минимальный разрез: networkx.minimum_cut — возвращает разбиение вершин
(S', T'), но не рёбра разреза и не потоки по рёбрам.
Ограничения: ёмкости в networkx — любые числа, в том числе float и
отрицательные, и это не проверяется (см. слабые места 4–6).

Сети заданы прямо в коде (список NETWORKS). Сначала решаются задачи
тетради, затем запускаются демонстрации слабых мест (demo_1 ... demo_10).

----------------------------------------------------------------------------
СЛАБЫЕ МЕСТА БИБЛИОТЕКИ
(функция -> неявное допущение -> чем плохо на примере -> как обойти вручную)
----------------------------------------------------------------------------
 1. nx.maximum_flow(G, s, t)
    -> flow_func=None означает preflow_push, а не Форд — Фалкерсон.
    -> задание 2: величина 10 у всех, но поток по S->A у C++-Форда — Фалкерсона
       8, у Эдмондса — Карпа 5, у maximum_flow по умолчанию 7. На вопрос
       «каким алгоритмом считали?» ответ «maximum_flow» неверен.
    -> всегда передавать flow_func=edmonds_karp; DFS-версию писать вручную.

 2. Любая функция потока networkx
    -> считает, что нужен только итог: пути, приросты, число итераций и
       остаточная сеть после каждого шага недоступны.
    -> задание повышенной трудности 4 («остаточная сеть после каждого шага»)
       на библиотеке не выполнить.
    -> только своя реализация цикла (vanilla/main.cpp).

 3. Атрибут ёмкости capacity="capacity"
    -> ребро БЕЗ этого атрибута имеет БЕСКОНЕЧНУЮ ёмкость.
    -> опечатка cap=1 вместо capacity=1: на s->a(cap=1), a->t(4), s->t(2)
       ответ 6 вместо 3. Если «бесконечный» путь проходит от s до t целиком,
       выбрасывается NetworkXUnbounded.
    -> проверять, что у каждого ребра есть 'capacity' (build_network).

 4. Отрицательная ёмкость
    -> не проверяется: ребро -2 молча считается ребром с нулевой ёмкостью.
    -> ошибка во входных данных превращается в правдоподобный ответ 0.
    -> проверять c >= 0 самим.

 5. nx.DiGraph.add_edge для существующей пары ПЕРЕЗАПИСЫВАЕТ ёмкость;
    MultiDiGraph потоковые функции не поддерживают вообще.
    -> трубы S->A 3 и 4: останется 4, поток 4 вместо 7. MultiDiGraph даёт
       NetworkXError «not supported (yet)».
    -> складывать ёмкости параллельных рёбер вручную (build_network).

 6. Дробные ёмкости
    -> считаются во float: 0.1 + 0.2 = 0.30000000000000004.
    -> сравнение «поток == разрез» начинает ломаться на погрешности.
    -> целые ёмкости (как в C++) или округление/Fraction.

 7. nx.minimum_cut
    -> возвращает (величина, (S', T')) — множества вершин, без рёбер разреза
       и потоков. Разбиение строится СО СТОРОНЫ СТОКА: T' = вершины, из
       которых t достижим в остаточной сети. В учебнике (и в C++) наоборот:
       S' = вершины, достижимые из s.
    -> повышенная 1 из тетради: C++ даёт разрез {1->2} (28), networkx —
       S' = {1, 2}, разрез {2->3, 2->7} (23 + 5 = 28). Оба верны, но
       «ответы не совпадают», и без знания этой договорённости не объяснить почему.
    -> рёбра разреза считать по S' самим; помнить, что минимальный разрез
       не единственен.

 8. Остаточная сеть R, которую возвращают edmonds_karp / preflow_push
    -> в R есть обратные дуги с capacity=0 и ОТРИЦАТЕЛЬНЫМ flow;
       бесконечные ёмкости заменены числом R.graph['inf'].
    -> «просуммировать flow по всем дугам R» даёт 0 (прямые + обратные),
       а ребро без ёмкости получает «ёмкость» 3 * (сумма остальных ёмкостей) —
       число, которого нет в условии.
    -> брать потоки только по рёбрам исходного графа: R[u][v]['flow'] для (u, v) из G.

 9. Сообщения об ошибках
    -> s == t даёт NetworkXError, но несуществующий узел в G.add_edge
       просто создаётся: опечатка в имени ребра незаметно добавляет вершину.
    -> «A -> Т» (кириллическая Т) создаёт новую вершину, и поток 0.
    -> проверять список вершин сети после сборки.

10. scipy.sparse.csgraph.maximum_flow (если брать scipy вместо networkx)
    -> нужен формат CSR с ЦЕЛЫМИ ёмкостями; вершины — номера 0..n-1 без имён;
       результат — кососимметричная матрица потока F (F[v,u] = -F[u,v]);
       минимального разреза нет.
    -> плотная матрица даёт TypeError; ёмкость 3e9 молча обрезается до
       int32 (-1294967296), и поток получается 0.
    -> проверять ёмкости <= 2^31-1 и брать потоки из F только при F > 0.
============================================================================
"""
import sys

import networkx as nx
from networkx.algorithms.flow import edmonds_karp

MAX_C = 10**9

# Сети тетради 3: те же, что в vanilla/main.cpp
NETWORKS = [
    dict(title="Тетрадь 3, задание 1: поток из 1 в 6", directed=True, s="1", t="6", expected=7,
         edges=[("1", "2", 3), ("1", "4", 5), ("4", "2", 4), ("2", "3", 5), ("3", "6", 5), ("3", "5", 6),
                ("4", "5", 2), ("5", "6", 7)]),
    dict(title="Тетрадь 3, задание 2", directed=True, s="S", t="T", expected=10,
         edges=[("S", "A", 10), ("S", "B", 5), ("A", "C", 8), ("B", "D", 6), ("C", "E", 6), ("C", "D", 3),
                ("D", "F", 5), ("E", "F", 8), ("F", "T", 10)]),
    dict(title="Тетрадь 3, задание 3", directed=True, s="S", t="T", expected=7,
         edges=[("S", "A", 12), ("S", "B", 7), ("A", "C", 5), ("B", "C", 3), ("C", "E", 6), ("C", "D", 10),
                ("D", "E", 5), ("D", "F", 4), ("E", "F", 5), ("F", "T", 7)]),
    dict(title="Тетрадь 3, повышенная 1: поток из 1 в 9", directed=True, s="1", t="9", expected=28,
         edges=[("5", "1", 41), ("1", "2", 28), ("2", "3", 23), ("2", "7", 5), ("3", "5", 23), ("3", "4", 19),
                ("3", "7", 47), ("4", "5", 46), ("4", "6", 12), ("5", "9", 21), ("6", "9", 17), ("7", "8", 11),
                ("8", "9", 43)]),
    dict(title="Тетрадь 3, повышенная 2", directed=True, s="S", t="T", expected=7,
         edges=[("S", "A", 9), ("S", "B", 7), ("A", "C", 4), ("B", "D", 6), ("C", "E", 8), ("D", "E", 5),
                ("E", "F", 7), ("F", "G", 9), ("G", "T", 10)]),
    dict(title="Тетрадь 3, повышенная 3", directed=True, s="S", t="T", expected=22,
         edges=[("S", "A", 10), ("S", "B", 15), ("A", "C", 10), ("A", "D", 5), ("B", "D", 10), ("B", "E", 10),
                ("C", "F", 10), ("D", "F", 10), ("D", "G", 5), ("E", "G", 10), ("E", "H", 5), ("F", "I", 10),
                ("G", "I", 10), ("G", "J", 5), ("H", "J", 10), ("I", "K", 15), ("I", "T", 5), ("J", "K", 10),
                ("J", "T", 7), ("K", "T", 10)]),
    dict(title="Тетрадь 3, повышенная 4 (остаточная сеть по шагам)", directed=True, s="S", t="T", expected=14,
         edges=[("S", "A", 10), ("S", "B", 5), ("A", "C", 9), ("B", "C", 4), ("B", "D", 8), ("C", "T", 10),
                ("D", "T", 10)]),
    dict(title="Граничный случай: параллельные рёбра S -> A (3 и 4)", directed=True, s="S", t="T", expected=7,
         edges=[("S", "A", 3), ("S", "A", 4), ("A", "T", 10)]),
    dict(title="Граничный случай: сток недостижим", directed=True, s="S", t="T", expected=0,
         edges=[("S", "A", 5), ("B", "T", 5)]),
    dict(title="Граничный случай: неориентированная сеть", directed=False, s="S", t="T", expected=5,
         edges=[("S", "A", 3), ("S", "B", 2), ("A", "B", 1), ("A", "T", 2), ("B", "T", 3)]),
    dict(title="Граничный случай: поток 3·10^9 > int32", directed=True, s="S", t="T", expected=3_000_000_000,
         edges=[("S", "A", 10**9), ("S", "B", 10**9), ("S", "C", 10**9),
                ("A", "T", 10**9), ("B", "T", 10**9), ("C", "T", 10**9)]),
    dict(title="Ошибка в данных: отрицательная ёмкость", directed=True, s="S", t="T", expected=0,
         edges=[("S", "T", -5)]),
]


def build_network(spec):
    """nx.DiGraph с проверкой данных. Здесь же стоят обходы слабых мест 3, 4, 5, 9."""
    G = nx.DiGraph()
    if not spec["edges"]:
        raise ValueError("в сети нет рёбер")
    for u, v, c in spec["edges"]:
        if not (isinstance(u, str) and isinstance(v, str)) or not u or not v:
            raise ValueError(f"имя вершины должно быть непустой строкой: {u!r}, {v!r}")
        if u == v:
            raise ValueError(f"петля {u} -> {v} в сети не имеет смысла")
        # Обход №4 и №6: только целые неотрицательные ёмкости (bool исключаем: True == 1)
        if type(c) is not int or c < 0 or c > MAX_C:
            raise ValueError(f"ёмкость ребра {u} -> {v} должна быть целым числом 0..1e9: {c!r}")
        # Обход №5: параллельные рёбра складываем; неориентированное ребро — две дуги.
        arcs = [(u, v)] if spec["directed"] else [(u, v), (v, u)]
        for a, b in arcs:
            old = G[a][b]["capacity"] if G.has_edge(a, b) else 0
            G.add_edge(a, b, capacity=old + c)  # обход №3: атрибут задан ВСЕГДА
    # Обход №9: вершины запроса проверяем по готовому списку, а не надеемся на исключение
    for name in (spec["s"], spec["t"]):
        if name not in G:
            raise ValueError(f"вершины '{name}' нет в сети")
    if spec["s"] == spec["t"]:
        raise ValueError("исток и сток совпадают")
    return G


def edge_flows(spec, flow):
    """Поток по рёбрам из УСЛОВИЯ (обход №8): для неориентированного — чистый поток."""
    rows, seen = [], set()
    for u, v, _ in spec["edges"]:
        if (u, v) in seen:
            continue  # параллельные рёбра библиотека слила в одно — по отдельности их не видно
        seen.add((u, v))
        f = flow[u][v] if spec["directed"] else flow[u][v] - flow[v][u]
        if not spec["directed"] and f < 0:
            u, v, f = v, u, -f
        rows.append(f"    {u} -> {v}\t{f}")
    return "\n".join(rows)


def solve(spec):
    print(f"\n=== {spec['title']} ===")
    G = build_network(spec)
    s, t, exp = spec["s"], spec["t"], spec["expected"]
    print(f"Вершин: {G.number_of_nodes()}, дуг: {G.number_of_edges()}. Поток {s} -> {t}, ожидаемый ответ: {exp}")

    # Слабое место №1: без flow_func вызывается preflow_push
    v_default, f_default = nx.maximum_flow(G, s, t, capacity="capacity")
    # Эдмондс — Карп указываем ЯВНО
    v_ek, f_ek = nx.maximum_flow(G, s, t, capacity="capacity", flow_func=edmonds_karp)
    R = edmonds_karp(G, s, t, capacity="capacity")  # остаточная сеть — только итоговая (слабое место №2)

    print(f"nx.maximum_flow (по умолчанию — preflow_push, НЕ Форд — Фалкерсон): {v_default}")
    print(f"nx.maximum_flow(flow_func=edmonds_karp): {v_ek}   [R.graph['algorithm'] = {R.graph['algorithm']}]")
    print("  увеличивающие пути и число итераций: библиотека их не сообщает")
    if G.number_of_nodes() <= 20:
        print("Итоговый поток по рёбрам, preflow_push:\n" + edge_flows(spec, f_default))
        print("Итоговый поток по рёбрам, Эдмондс — Карп:\n" + edge_flows(spec, f_ek))

    # Слабое место №7: minimum_cut отдаёт только множества — рёбра разреза считаем сами
    cut_value, (S, T) = nx.minimum_cut(G, s, t, capacity="capacity", flow_func=edmonds_karp)
    cut_edges = [(u, v) for u, v in G.edges() if u in S and v not in S]
    order = list(G.nodes())  # печатаем в порядке появления вершин, как в C++
    print(f"Минимальный разрез (networkx строит его со стороны стока, см. №7): S' = {{{', '.join(x for x in order if x in S)}}}, "
          f"T' = {{{', '.join(x for x in order if x in T)}}}; рёбра разреза: "
          + ("  ".join(f"{u} -> {v} ({G[u][v]['capacity']})" for u, v in cut_edges) or "нет"))
    ok = v_default == v_ek == cut_value == exp
    print(f"Сверка с ожидаемым: {'совпадает' if ok else 'НЕ СОВПАДАЕТ'}")


# ---------------------------------------------------------------------------
# Демонстрации слабых мест: «ожидали» против «библиотека выдала»
# ---------------------------------------------------------------------------
def show(num, title, expected, got, fix):
    print(f"\n[{num}] {title}\n    ожидали:           {expected}\n    библиотека выдала: {got}\n    обход:             {fix}")


def attempt(fn):
    try:
        return fn()
    except Exception as e:
        return f"исключение {type(e).__name__}: {e}"


def net(edges, attr="capacity"):
    G = nx.DiGraph()
    for u, v, c in edges:
        if c is None:
            G.add_edge(u, v)
        else:
            G.add_edge(u, v, **{attr: c})
    return G


def demo_1():
    G = build_network(NETWORKS[1])  # задание 2
    _, fd = nx.maximum_flow(G, "S", "T")
    _, fe = nx.maximum_flow(G, "S", "T", flow_func=edmonds_karp)
    from networkx.algorithms.flow import maxflow
    show(1, "maximum_flow без flow_func — какой алгоритм внутри?",
         "Форд — Фалкерсон (как в тетради); у C++-версии поток S->A = 8",
         f"внутри {maxflow.default_flow_func.__name__}; поток S->A: по умолчанию {fd['S']['A']}, "
         f"edmonds_karp {fe['S']['A']} — величина та же (10), распределение разное",
         "flow_func=edmonds_karp явно; Форда — Фалкерсона с DFS в networkx нет — только своя реализация")


def demo_2():
    G = build_network(NETWORKS[6])  # повышенная 4
    R = edmonds_karp(G, "S", "T")
    show(2, "Шаги алгоритма (задание повышенной трудности 4)",
         "пути S-A-C-T +9, S-B-C-T +1, S-B-D-T +4 и остаточная сеть после каждого шага",
         f"только итог: R.graph = {R.graph}",
         "свой цикл «найти путь -> протолкнуть» (vanilla/main.cpp печатает всё)")


def demo_3():
    typo = nx.DiGraph()
    typo.add_edge("s", "a", cap=1)  # опечатка: cap вместо capacity
    typo.add_edge("a", "t", capacity=4)
    typo.add_edge("s", "t", capacity=2)
    show(3, "Ребро без атрибута 'capacity' = бесконечная ёмкость",
         "3 (s->a ограничено 1, плюс s->t 2)",
         f"{nx.maximum_flow_value(typo, 's', 't')}; если весь путь без ёмкости: "
         f"{attempt(lambda: nx.maximum_flow_value(net([('s', 't', None)]), 's', 't'))}",
         "проверять наличие 'capacity' у каждого ребра (build_network задаёт его всегда)")


def demo_4():
    G = net([("s", "a", -2), ("a", "t", 4)])
    show(4, "Отрицательная ёмкость", "ошибка во входных данных",
         f"поток {nx.maximum_flow_value(G, 's', 't')}, без единого предупреждения",
         "проверять c >= 0 до вызова (build_network)")


def demo_5():
    G = nx.DiGraph()
    G.add_edge("S", "A", capacity=3)
    G.add_edge("S", "A", capacity=4)  # вторая труба между теми же узлами
    G.add_edge("A", "T", capacity=10)
    M = nx.MultiDiGraph()
    M.add_edge("S", "A", capacity=3)
    M.add_edge("S", "A", capacity=4)
    M.add_edge("A", "T", capacity=10)
    show(5, "Параллельные рёбра 3 и 4", "7",
         f"DiGraph: {nx.maximum_flow_value(G, 'S', 'T')} (ёмкость перезаписана); "
         f"MultiDiGraph: {attempt(lambda: nx.maximum_flow_value(M, 'S', 'T'))}",
         "складывать ёмкости вручную (build_network)")


def demo_6():
    G = net([("s", "a", 0.1), ("s", "b", 0.2), ("a", "t", 0.1), ("b", "t", 0.2)])
    v = nx.maximum_flow_value(G, "s", "t")
    show(6, "Дробные ёмкости", "0.3", f"{v!r}; проверка v == 0.3 даёт {v == 0.3}",
         "целые ёмкости (как в C++) или fractions.Fraction")


def demo_7():
    G = build_network(NETWORKS[3])  # повышенная 1: поток из 1 в 9
    _, (S_nx, _) = nx.minimum_cut(G, "1", "9", flow_func=edmonds_karp)
    # «Учебный» разрез: S' = достижимые из s по дугам с остатком > 0
    R = edmonds_karp(G, "1", "9")
    residual = nx.DiGraph((u, v) for u, v, d in R.edges(data=True) if d["flow"] < d["capacity"])
    residual.add_node("1")
    S_book = {"1"} | nx.descendants(residual, "1")
    def cut(S):
        return [f"{u}->{v} ({G[u][v]['capacity']})" for u, v in G.edges() if u in S and v not in S]
    show(7, "minimum_cut строит разбиение со стороны стока",
         f"как в C++ и учебнике: S' = {sorted(S_book)}, разрез {cut(S_book)}",
         f"S' = {sorted(S_nx)}, разрез {cut(S_nx)} — тоже минимальный, но другой; "
         f"рёбра разреза библиотека не отдаёт вообще",
         "рёбра разреза считать по S' самим; разрез не единственен — объяснять это на защите")


def demo_8():
    G = build_network(NETWORKS[6])
    R = edmonds_karp(G, "S", "T")
    G2 = net([("s", "a", None), ("a", "t", 4)])
    R2 = edmonds_karp(G2, "s", "t")
    show(8, "Остаточная сеть R: обратные дуги и подменённая бесконечность",
         "сумма потоков по 7 рёбрам условия = 42; ёмкости — только из условия",
         f"сумма flow по всем дугам R = {sum(d['flow'] for _, _, d in R.edges(data=True))}; "
         f"R['C']['A'] = {R['C']['A']}; «бесконечная» ёмкость s->a в R = {R2['s']['a']['capacity']}",
         "брать flow только для рёбер исходного графа G")


def demo_9():
    G = nx.DiGraph()
    G.add_edge("S", "A", capacity=5)
    G.add_edge("A", "Т", capacity=5)  # «Т» — кириллица, а сток — латинская T
    G.add_node("T")
    show(9, "Опечатка в имени вершины создаёт новую вершину",
         "ошибка «вершины Т нет» или поток 5",
         f"поток {nx.maximum_flow_value(G, 'S', 'T')}, вершины: {list(G.nodes())}; s == t: "
         f"{attempt(lambda: nx.maximum_flow_value(G, 'S', 'S'))}",
         "после сборки сравнивать список вершин с ожидаемым")


def demo_10():
    try:
        import numpy as np
        from scipy.sparse import csr_matrix
        from scipy.sparse.csgraph import maximum_flow
    except ImportError:
        print("\n[10] scipy не установлен — демонстрация пропущена (pip install scipy)")
        return
    big = csr_matrix(np.array([[0, 3_000_000_000], [0, 0]], dtype=np.int64))
    r = maximum_flow(csr_matrix(np.array([[0, 3, 0], [0, 0, 2], [0, 0, 0]], dtype=np.int32)), 0, 2)
    show(10, "scipy.maximum_flow: формат матриц и int32",
         "поток 3000000000 по одному ребру; поток 2 по пути 0->1->2",
         f"{maximum_flow(big, 0, 1).flow_value} (3e9 как int32 = {big.astype(np.int32).data[0]}); "
         f"плотная матрица: {attempt(lambda: maximum_flow(np.array([[0, 3], [0, 0]]), 0, 1))}; "
         f"матрица потока кососимметрична: {r.flow.toarray().tolist()}",
         "проверять ёмкости <= 2^31-1, строить CSR, потоки брать только где F > 0")


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    for spec in NETWORKS:
        try:
            solve(spec)
        except ValueError as e:
            print(f"Ошибка в данных: {e}")
    print("\n" + "=" * 76 + "\nДЕМОНСТРАЦИЯ СЛАБЫХ МЕСТ БИБЛИОТЕК (номера — как в шапке файла)\n" + "=" * 76)
    for demo in (demo_1, demo_2, demo_3, demo_4, demo_5, demo_6, demo_7, demo_8, demo_9, demo_10):
        demo()


if __name__ == "__main__":
    main()
```

## 4. Сравнительная таблица

| Алгоритм | Подход | Время O | Память O | Строк кода* | Найдено слабых мест |
|---|---|---|---|---|---|
| Форд — Фалкерсон (DFS) | A, C++ | O(E · \|f\|) | O(V + E) | 12 (DFS) + 30 (общий цикл) | 2 (V1, V3 — см. раздел 6) |
| «Форд — Фалкерсон» | B, `nx.maximum_flow` по умолчанию = **preflow_push** | O(V² · √E)** | O(V + E) + остаточная сеть-словари | 1 вызов + `build_network` (21 строка) | **8** (№ 1–6, 8, 9) |
| Эдмондс — Карп (BFS) | A, C++ | O(V · E²) | O(V + E) | 18 (BFS) + 30 (общий цикл) | 2 (V2, V3) |
| Эдмондс — Карп | B, `flow_func=edmonds_karp` | O(V · E²) | O(V + E) + словари | 1 вызов + тот же `build_network` + 11 строк `edge_flows` | **6** (№ 2–5, 7, 8) |
| Минимальный разрез | A | O(V + E) | O(V) | 25 | — |
| Минимальный разрез | B, `nx.minimum_cut` | ещё один запуск потока | — | 1 вызов + 1 строка на рёбра разреза | № 7 |
| Весь файл | A | — | — | 290 (всего 372 с комментариями) | — |
| Весь файл | B | — | — | 223 (всего 380 с комментариями и блоком слабых мест) | — |

\* Строки без пустых и комментариев.
\*\* Оценка для варианта с правилом «самой высокой метки». Это совсем другой класс алгоритмов, чем метод увеличивающих путей.

## 5. Слабые места библиотек

Каждый пример выполняется в `libs/main.py` (`demo_1 … demo_10`) и печатается в виде «ожидали / библиотека выдала / обход», так что на защите его можно показать вживую.

### № 1. `nx.maximum_flow` по умолчанию — это preflow_push, а не Форд — Фалкерсон
- **Пример (задание 2).** Величина потока у всех 10, но поток по ребру S→A разный: Форд — Фалкерсон в C++ даёт **8**, Эдмондс — Карп — **5**, `maximum_flow` по умолчанию — **7**.
- **Почему важно на защите.** *Преподаватель спросит: «Каким алгоритмом вы нашли поток? Покажите увеличивающие пути».* С `maximum_flow` честный ответ — «проталкиванием предпотока», а путей там нет вообще. Отсюда и вывод: *«Почему распределение потока не совпадает с моим?»* Максимальный поток единственен по величине, но не по распределению.

### № 2. Нет шагов алгоритма
- `edmonds_karp` возвращает только итоговую остаточную сеть: `R.graph = {'inf': 168, 'flow_value': 14, 'algorithm': 'edmonds_karp'}`. Задание повышенной трудности 4 («остаточная сеть после каждого шага») на библиотеке не выполнить.
- **Почему важно.** *«Сколько итераций сделал алгоритм и какие пути он нашёл?»* С библиотекой ответа нет, а C++-версия печатает каждый шаг.

### № 3. Ребро без `capacity` имеет бесконечную ёмкость
- **Пример.** Опечатка `cap=1` вместо `capacity=1` на ребре s→a, плюс рёбра a→t 4 и s→t 2. Ответ **6** вместо 3. Если весь путь без ёмкостей, выбрасывается `NetworkXUnbounded`.
- **Почему важно.** *«Что будет, если забыть указать пропускную способность?»* В C++ это невозможно: ёмкость — обязательное поле `EdgeSpec`. В networkx «забыл» означает «бесконечность», причём молча.

### № 4. Отрицательная ёмкость не проверяется
- **Пример.** Ребро s→a с ёмкостью −2 даёт поток **0** без единого предупреждения.
- **Почему важно.** Ошибка во входных данных выглядит как правдоподобный ответ «сеть ничего не пропускает».

### № 5. Параллельные рёбра
- **Пример.** Трубы S→A 3 и 4. `DiGraph` оставляет одну трубу ёмкостью **4** (последнюю записанную), а `MultiDiGraph` функции потока не поддерживают совсем (`NetworkXError: not supported (yet)`).
- **Почему важно.** *«Как учесть две трубы между узлами?»* В C++ каждая труба — отдельная пара дуг, и алгоритм работает без изменений. В networkx ёмкости нужно складывать вручную.

### № 6. Дробные ёмкости
- **Пример.** Ёмкости 0.1 и 0.2 дают поток **0.30000000000000004**, и проверка `== 0.3` даёт False.
- **Почему важно.** *«Почему в C++ ёмкости целые?»* При целых ёмкостях каждая итерация Форда — Фалкерсона добавляет хотя бы 1, поэтому алгоритм гарантированно завершается. При иррациональных ёмкостях он может не завершиться вообще.

### № 7. `nx.minimum_cut` строит разбиение со стороны стока
- **Пример (повышенная 1 из тетради).** C++ находит S' = {1} и разрез {1→2} ёмкостью 28. networkx находит S' = {1, 2} и разрез {2→3, 2→7} (23 + 5 = 28). На неориентированной сети то же самое: S' = {S} против S' = {S, A, B}. Рёбер разреза библиотека не возвращает, только множества вершин.
- **Почему важно.** *«У вас разрез не совпадает с библиотекой — значит, ошибка?»* Нет. Минимальный разрез может быть не единственным. Учебное правило строит S' как вершины, достижимые из s в остаточной сети. networkx (это видно в исходнике `minimum_cut`) наоборот строит T' как вершины, из которых достижим t. Ёмкость обоих разрезов равна потоку.

### № 8. Остаточная сеть R
- **Пример (повышенная 4).** Сумма `flow` по всем дугам R равна **0**, потому что у каждой обратной дуги `capacity = 0` и `flow` с минусом (`R['C']['A'] = {'capacity': 0, 'flow': -9}`). Бесконечная ёмкость заменена числом `R.graph['inf']` = 3 × (сумма остальных ёмкостей), которого нет в условии.
- **Почему важно.** *«Что такое обратная дуга и зачем она нужна?»* Обратная дуга позволяет отменить ранее пущенный поток. В C++ обратная дуга — `arcs[a ^ 1]`, всё на виду. В networkx её легко принять за ребро условия.

### № 9. Опечатка в имени вершины создаёт новую вершину
- **Пример.** Ребро A→«Т», где Т — кириллическая буква, а сток — латинская T. Поток **0**, и в сети появляются вершины `['S', 'A', 'Т', 'T']`. При этом s == t библиотека ловит (`NetworkXError`).
- **Почему важно.** Тот же класс ошибки, что в КР-2: networkx создаёт вершины «на лету». В C++ имена тоже создаются при сборке, но исток и сток проверяются явно, а в Python после сборки проверяется список вершин.

### № 10. scipy `maximum_flow`: формат матриц и int32
- **Пример.** Ёмкость 3·10⁹ в матрице int64 молча обрезается до int32 (−1294967296), и поток получается **0**. Плотная матрица вызывает `TypeError: graph must be in CSR format`. Результат — кососимметричная матрица потока (`[[0, 2, 0], [-2, 0, 2], [0, -2, 0]]`): вершины в ней — номера без имён, а минимального разреза нет совсем.
- **Почему важно.** *«Почему поток хранится в long long?»* Сумма потока по многим рёбрам может превысить 2³¹. C++-версия на сети «3 трубы по 10⁹» честно выдаёт 3 000 000 000.

## 6. Слабые места vanilla-подхода

| № | Слабое место | Чем грозит | Как закрыто в коде |
|---|---|---|---|
| V1 | Форд — Фалкерсон (DFS) зависит от величины ёмкостей | на сгенерированной сети 236 итераций против 15 у Эдмондса — Карпа | Эдмондс — Карп реализован рядом, сравнение итераций печатается |
| V2 | Эдмондс — Карп O(V · E²) медленнее Диница и preflow_push на больших сетях | на сетях из 10⁵+ рёбер заметно медленнее промышленных алгоритмов | для учебных сетей — доли миллисекунды |
| V3 | Рекурсивный DFS | глубина рекурсии до V, стек может переполниться на сетях из 10⁵ вершин | для учебных сетей глубина ≤ 300; при необходимости заменяется стеком на vector |
| V4 | Ручная работа с парами дуг (`a ^ 1`) | ошибка в индексе сломает весь поток | разрез считается независимо и сверяется с потоком: «ёмкость разреза = максимальному потоку» |

## 7. Выводы

1. **Скрытый алгоритм.** `nx.maximum_flow` без параметров — это не Форд — Фалкерсон, а preflow_push. Форда — Фалкерсона с DFS в networkx нет вообще. Студент, вызвавший `maximum_flow`, решил задачу не тем алгоритмом, который спрашивают.
2. **Нет хода решения.** Увеличивающие пути, приросты, число итераций и остаточная сеть по шагам недоступны, поэтому задание 4 тетради библиотекой не выполняется.
3. **Неявные допущения.** Отсутствующая ёмкость считается бесконечной, отрицательная — допустимой, параллельные рёбра перезаписываются, дробные ёмкости считаются во float, у scipy ёмкости обрезаются до int32. Ни одно из этих допущений не видно в вызове.
4. **Непредсказуемость на граничных данных.** Минимальный разрез отличается от учебного (сторона стока). Опечатка в имени вершины даёт правдоподобный ответ 0, а scipy на больших ёмкостях выдаёт 0 вместо 3·10⁹.
5. **Сравнение алгоритмов возможно только вручную.** Главный учебный вывод — «BFS делает намного меньше итераций, чем DFS» (15 против 236) — получается только в собственной реализации.

Для контрольной работы ручная реализация не просто лучше, а необходима: тетрадь требует показать ход решения. Библиотека пригодна лишь для проверки итогового числа, и только с ручной защитой от её допущений (`build_network`).
