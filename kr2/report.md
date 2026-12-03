# Контрольная работа № 2

| | |
|---|---|
| **Дисциплина** | Алгоритмы и структуры данных |
| **Работа** | КР-2 |
| **Тема** | Кратчайшие пути в графе: алгоритм Дейкстры и алгоритм Флойда — Уоршелла. Сравнение ручной реализации и библиотечного решения |
| **Исполнитель** | Данков Степан |
| **Группа** | ЭФБО-14-25 |
| **Год** | 2026 |

---

## 1. Цель работы и что сравниваем

**Цель:** решить задачи рабочей тетради 2 о кратчайших путях двумя способами и показать, чем библиотечное решение хуже ручного для учебной задачи. Речь о неявных допущениях, скрытых алгоритмах, неожиданном поведении на граничных данных и потере контроля над вычислением.

**Алгоритмы:**
- **Алгоритм Дейкстры «по тетради»:** кратчайшие пути от одной вершины, ручной выбор вершины с минимальной временной меткой, без priority_queue.
- **Алгоритм Флойда — Уоршелла:** кратчайшие пути между всеми парами вершин.

**Подходы:**

| | Подход A — «ванильный» | Подход B — «библиотечный» |
|---|---|---|
| Язык | C++17 | Python 3.11 |
| Что можно | только контейнеры `vector`, `string` | networkx; numpy и scipy — для демонстрации ловушек |
| Что нельзя | `<algorithm>`, `priority_queue`, `map`, `set` | — |
| Файл | `vanilla/main.cpp` | `libs/main.py` |

Графы заданы прямо в коде: функции `setup...()` в C++ и список `GRAPHS` в Python. Обе программы решают одни и те же графы и сверяют ответ с ожидаемым.

## 2. Постановка задач

Все графы взяты из рабочей тетради 2. Рёбра графов, данных только рисунком, переписаны вручную.

| № | Задача | Граф | Найти | Ответ (A и B совпали) |
|---|---|---|---|---|
| 1 | Пример 1 тетради | орграф, 6 вершин | путь v1 → v6 | **8**: v1 → v3 → v5 → v6 |
| 2 | Задание 1 | орграф, 6 вершин | путь 1 → 6 | **13**: 1 → 4 → 5 → 6 |
| 3 | Задание 2 | неориентированный* | путь 1 → 6 | **7**: 1 → 2 → 3 → 6 |
| 4 | Задание 3 (склад → ТЦ) | орграф, 5 вершин | время S → T | **12 мин**: S → A → C → T |
| 5 | Повышенная 1 («ЛогистикПро») | орграф, 8 вершин | от S до всех, до G | **30**: S → B → E → G |
| 6 | Повышенная 2 | неориентированный | путь 1 → 8 | **12**: два равных пути** |

\* В тексте задания сказано «орграф», но на рисунке нет стрелок, поэтому граф считается неориентированным.
\*\* Пути 1-3-7-8 и 1-2-5-8 равны по длине. Дейкстра выдаёт первый, Флойд — второй: какой путь выбрать при равенстве, зависит от порядка обхода.

Граничные случаи, добавленные специально, чтобы показать разницу подходов:

| Случай | Ожидается | A (C++) | B (networkx) |
|---|---|---|---|
| Параллельные рёбра 7 и 5 плюс ребро веса 0 | 5 | 5 | 5, но только благодаря ручному обходу; без него 7 (слабое место 6) |
| Цель недостижима | пути нет | пути нет | пути нет |
| Отрицательное ребро | 0; Дейкстра должна отказаться | Дейкстра отказывается, Флойд даёт 0 | без ручной проверки Дейкстра молча выдаёт 1 (слабое место 1) |
| Отрицательный цикл | кратчайшего пути нет | оба отказываются, Флойд называет вершину цикла | исключение без указания места |
| Ошибка в данных (нет вершины X) | сообщение об ошибке | сообщение | сообщение (ручная проверка; сама библиотека говорит «No path», слабое место 4) |

## 3. Листинги

### 3.1. Подход A — `vanilla/main.cpp`

```cpp
// ============================================================================
// КР-2. Кратчайшие пути в графе. Подход A — «ванильный»: C++17, всё с нуля.
// Разрешены только контейнеры vector и string. Не используются <algorithm>
// (sort, min, ...), priority_queue, map, set.
//
// 1) Алгоритм Дейкстры «по тетради»
//    Время O(V^2 + E), память O(V + E).
//    Идея: у каждой вершины есть временная метка (длина лучшего найденного
//    пути). На каждом шаге берём вершину с минимальной временной меткой,
//    делаем метку постоянной и через неё улучшаем метки соседей.
//    Ограничения: только неотрицательные веса (иначе ответ неверен, поэтому
//    программа проверяет веса и отказывается считать).
//
// 2) Алгоритм Флойда — Уоршелла (кратчайшие пути между всеми парами вершин)
//    Время O(V^3), память O(V^2).
//    Идея: d[i][j] улучшаем, разрешая пути через вершину k = 0, 1, ..., V-1.
//    После шага k в d[i][j] лежит лучший путь, промежуточные вершины которого
//    только из {0..k}.
//    Ограничения: допускает отрицательные веса, но не отрицательные циклы
//    (их обнаруживает: d[i][i] < 0). Память V^2, поэтому V <= 3000.
//
// Графы заданы прямо в коде: функции setup...() в конце файла.
// ============================================================================
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

// «Бесконечность» берём в 1000 раз меньше максимума long long:
// тогда INF + вес не переполнится, даже если проверку где-то пропустим.
const long long INF = 4000000000000000LL;
const long long MAX_W = 1000000000;  // |вес| <= 1e9, при V <= 3000 сумма пути <= 3e12
const int MAX_V_FLOYD = 3000;        // матрица 3000 x 3000 long long = 72 МБ

struct Edge { int from, to; long long w; };
struct EdgeSpec { string from, to; long long w; };  // ребро так, как его пишем в setup

struct Graph {
    string title;
    bool directed = true;
    vector<string> names;  // номер вершины -> имя
    vector<Edge> edges;    // неориентированное ребро хранится как две дуги
    vector<vector<int>> adj;  // adj[v] — номера рёбер, выходящих из v (список смежности)
    int s = -1, t = -1;
    long long expected = 0;  // ответ из тетради / посчитанный вручную (-1 = пути нет)

    int n() const { return (int)names.size(); }

    // Поиск номера по имени перебором: map запрещён, а графы маленькие.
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

// Сборка графа с проверкой данных: если в setup допущена ошибка,
// граф не собирается и программа сообщает об ошибке, а не падает.
Graph makeGraph(const string& title, bool directed, const vector<EdgeSpec>& edges,
                const string& source, const string& target, long long expected) {
    Graph g;
    g.title = title;
    g.directed = directed;
    g.expected = expected;
    if (edges.empty()) throw invalid_argument("в графе нет рёбер");
    for (const EdgeSpec& e : edges) {
        if (e.from.empty() || e.to.empty()) throw invalid_argument("пустое имя вершины");
        if (e.w > MAX_W || e.w < -MAX_W)
            throw invalid_argument("вес ребра " + e.from + "-" + e.to + " по модулю больше 1e9");
        int u = g.vertex(e.from), v = g.vertex(e.to);
        g.adj[u].push_back((int)g.edges.size());
        g.edges.push_back({u, v, e.w});
        if (!directed) {
            g.adj[v].push_back((int)g.edges.size());
            g.edges.push_back({v, u, e.w});
        }
    }
    g.s = g.find(source);
    g.t = g.find(target);
    if (g.s < 0) throw invalid_argument("вершины-источника '" + source + "' нет в графе");
    if (g.t < 0) throw invalid_argument("вершины-цели '" + target + "' нет в графе");
    return g;
}

// ---------------------------------------------------------------------------
// Дейкстра
// ---------------------------------------------------------------------------
struct DijkstraResult {
    vector<long long> dist;  // метки
    vector<int> parent;      // предок на кратчайшем пути (для восстановления пути)
    vector<int> order;       // порядок, в котором метки становились постоянными
};

DijkstraResult dijkstra(const Graph& g) {
    // Почему проверяем веса: после фиксации метки Дейкстра к вершине не
    // возвращается. Отрицательное ребро могло бы улучшить уже постоянную
    // метку, и ответ стал бы неверным. Лучше отказаться явно.
    for (const Edge& e : g.edges)
        if (e.w < 0) throw invalid_argument("отрицательный вес (" + g.names[e.from] + " -> " + g.names[e.to] +
                                            "), алгоритм Дейкстры неприменим");
    int n = g.n();
    DijkstraResult r;
    r.dist.assign(n, INF);
    r.parent.assign(n, -1);
    vector<bool> fixed(n, false);  // постоянная ли метка
    r.dist[g.s] = 0;

    for (int step = 0; step < n; step++) {
        // Ручной выбор минимума — шаг «выбираем вершину с наименьшей
        // временной меткой» из тетради. Это O(V) на шаг, всего O(V^2);
        // куча (priority_queue) дала бы O((V+E) log V), но она запрещена.
        int v = -1;
        for (int u = 0; u < n; u++)
            if (!fixed[u] && (v == -1 || r.dist[u] < r.dist[v])) v = u;
        if (r.dist[v] == INF) break;  // оставшиеся вершины недостижимы
        fixed[v] = true;
        r.order.push_back(v);
        // Релаксация: дошли до v, пробуем дойти через v до соседей короче.
        // Почему список смежности adj[v], а не перебор всех рёбер: так каждое
        // ребро просматривается один раз за весь алгоритм, итого O(V^2 + E).
        // Перебор всех рёбер на каждом шаге дал бы O(V * E).
        for (int k : g.adj[v]) {
            const Edge& e = g.edges[k];
            if (!fixed[e.to] && r.dist[v] + e.w < r.dist[e.to]) {
                r.dist[e.to] = r.dist[v] + e.w;
                r.parent[e.to] = v;
            }
        }
    }
    return r;
}

// ---------------------------------------------------------------------------
// Флойд — Уоршелл
// ---------------------------------------------------------------------------
struct FloydResult {
    vector<vector<long long>> d;  // d[i][j] — длина кратчайшего пути i -> j
    vector<vector<int>> next;     // next[i][j] — первая вершина после i на этом пути
};

FloydResult floydWarshall(const Graph& g) {
    int n = g.n();
    if (n > MAX_V_FLOYD) throw invalid_argument("слишком много вершин для матрицы V x V");
    FloydResult r;
    r.d.assign(n, vector<long long>(n, INF));
    r.next.assign(n, vector<int>(n, -1));
    for (int i = 0; i < n; i++) r.d[i][i] = 0;
    // Почему "if (e.w < d)": если между парой вершин несколько рёбер,
    // в матрицу кладём самое лёгкое. Простое присваивание взяло бы последнее.
    for (const Edge& e : g.edges)
        if (e.w < r.d[e.from][e.to]) {
            r.d[e.from][e.to] = e.w;
            r.next[e.from][e.to] = e.to;
        }
    // Почему k — ВНЕШНИЙ цикл: к шагу k все пути через {0..k-1} уже посчитаны.
    // Если поставить k внутрь, d[i][k] и d[k][j] могут быть ещё не готовы,
    // и ответ получится неверным. Это самая частая ошибка реализации.
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++) {
            if (r.d[i][k] == INF) continue;  // из i в k пути нет, нечего улучшать
            for (int j = 0; j < n; j++)
                if (r.d[k][j] != INF && r.d[i][k] + r.d[k][j] < r.d[i][j]) {
                    r.d[i][j] = r.d[i][k] + r.d[k][j];
                    r.next[i][j] = r.next[i][k];  // путь i->j начинается так же, как путь i->k
                }
        }
    // Отрицательный цикл: путь из вершины в саму себя стал короче нуля.
    for (int i = 0; i < n; i++)
        if (r.d[i][i] < 0) throw runtime_error("найден цикл отрицательного веса через вершину " + g.names[i]);
    return r;
}

// ---------------------------------------------------------------------------
// Вывод
// ---------------------------------------------------------------------------
string pathByParent(const Graph& g, const vector<int>& parent, int v) {
    vector<int> rev;
    for (; v != -1; v = parent[v]) rev.push_back(v);
    string s;
    for (int i = (int)rev.size() - 1; i >= 0; i--) s += g.names[rev[i]] + (i ? " -> " : "");
    return s;
}

string pathByNext(const Graph& g, const FloydResult& f, int u, int v) {
    string s = g.names[u];
    while (u != v) {
        u = f.next[u][v];
        s += " -> " + g.names[u];
    }
    return s;
}

string num(long long x) { return x >= INF ? "-" : to_string(x); }

void solve(const Graph& g) {
    cout << "\n=== " << g.title << " ===\n";
    cout << "Вершин: " << g.n() << ", рёбер: " << (g.directed ? g.edges.size() : g.edges.size() / 2)
         << (g.directed ? ", орграф" : ", неориентированный") << ". Ищем путь " << g.names[g.s] << " -> "
         << g.names[g.t] << ", ожидаемый ответ: " << (g.expected < 0 ? "пути нет" : to_string(g.expected)) << "\n";

    long long dAnswer = -2, fAnswer = -2;  // -2 = алгоритм не дал ответа
    try {
        DijkstraResult r = dijkstra(g);
        dAnswer = r.dist[g.t] >= INF ? -1 : r.dist[g.t];
        cout << "Дейкстра:        ";
        if (dAnswer < 0) cout << "пути нет\n";
        else cout << dAnswer << "   путь: " << pathByParent(g, r.parent, g.t) << "\n";
        cout << "  порядок фиксации меток: ";
        for (size_t i = 0; i < r.order.size(); i++)
            cout << (i ? ", " : "") << g.names[r.order[i]] << "(" << r.dist[r.order[i]] << ")";
        cout << "\n";
    } catch (const exception& e) {
        cout << "Дейкстра:        отказ — " << e.what() << "\n";
    }

    try {
        FloydResult f = floydWarshall(g);
        fAnswer = f.d[g.s][g.t] >= INF ? -1 : f.d[g.s][g.t];
        cout << "Флойд — Уоршелл: ";
        if (fAnswer < 0) cout << "пути нет\n";
        else cout << fAnswer << "   путь: " << pathByNext(g, f, g.s, g.t) << "\n";
        if (g.n() <= 8) {  // большую матрицу печатать бессмысленно
            cout << "  матрица расстояний (строка — откуда, столбец — куда, '-' — пути нет):\n     ";
            for (int j = 0; j < g.n(); j++) cout << "\t" << g.names[j];
            cout << "\n";
            for (int i = 0; i < g.n(); i++) {
                cout << "     " << g.names[i];
                for (int j = 0; j < g.n(); j++) cout << "\t" << num(f.d[i][j]);
                cout << "\n";
            }
        }
    } catch (const exception& e) {
        cout << "Флойд — Уоршелл: отказ — " << e.what() << "\n";
    }

    // Сверка: каждый алгоритм, который дал ответ, должен совпасть с ожидаемым
    bool ok = (dAnswer == -2 || dAnswer == g.expected) && (fAnswer == -2 || fAnswer == g.expected);
    cout << "Сверка с ожидаемым: " << (ok ? "совпадает" : "НЕ СОВПАДАЕТ") << "\n";
}

// ---------------------------------------------------------------------------
// Графы (рёбра с рисунков рабочей тетради 2 переписаны вручную)
// ---------------------------------------------------------------------------
Graph setupExample1() {
    return makeGraph("Тетрадь 2, пример 1", true,
                     {{"v1", "v2", 2}, {"v1", "v3", 5}, {"v2", "v4", 3}, {"v3", "v2", 1}, {"v3", "v4", 1},
                      {"v3", "v5", 1}, {"v4", "v6", 5}, {"v5", "v4", 1}, {"v5", "v6", 2}},
                     "v1", "v6", 8);
}
Graph setupTask1() {
    return makeGraph("Тетрадь 2, задание 1 (орграф)", true,
                     {{"1", "2", 1}, {"1", "4", 7}, {"2", "3", 4}, {"3", "1", 2}, {"3", "4", 13},
                      {"4", "5", 1}, {"5", "3", 12}, {"5", "6", 5}, {"6", "3", 2}},
                     "1", "6", 13);
}
Graph setupTask2() {
    // В тексте «орграф», но на рисунке нет стрелок: считаем неориентированным.
    return makeGraph("Тетрадь 2, задание 2 (рёбра без стрелок)", false,
                     {{"1", "2", 3}, {"1", "4", 7}, {"1", "5", 8}, {"2", "3", 1}, {"2", "4", 4},
                      {"3", "4", 2}, {"3", "6", 3}, {"4", "5", 3}, {"4", "6", 4}, {"5", "6", 9}},
                     "1", "6", 7);
}
Graph setupTask3() {
    return makeGraph("Тетрадь 2, задание 3: склад S -> торговый центр T, минуты", true,
                     {{"S", "A", 5}, {"S", "B", 10}, {"A", "C", 3}, {"A", "T", 12}, {"B", "C", 2}, {"C", "T", 4}},
                     "S", "T", 12);
}
Graph setupHard1() {
    return makeGraph("Тетрадь 2, повышенная 1: «ЛогистикПро», S -> G", true,
                     {{"S", "A", 10}, {"S", "B", 15}, {"A", "C", 12}, {"A", "D", 15}, {"B", "E", 10},
                      {"C", "F", 5}, {"D", "F", 10}, {"E", "G", 5}, {"F", "G", 10}, {"D", "G", 20}},
                     "S", "G", 30);
}
Graph setupHard2() {
    // Два равных пути длины 12: 1-3-7-8 и 1-2-5-8. Алгоритмы могут выбрать разные.
    return makeGraph("Тетрадь 2, повышенная 2 (два равных пути)", false,
                     {{"1", "2", 4}, {"1", "3", 3}, {"1", "4", 7}, {"2", "4", 6}, {"2", "5", 4}, {"3", "6", 3},
                      {"3", "7", 4}, {"4", "7", 11}, {"5", "6", 7}, {"5", "8", 4}, {"6", "8", 8}, {"7", "8", 5}},
                     "1", "8", 12);
}
// --- граничные случаи: на них библиотеки ведут себя неожиданно (см. libs/main.py)
Graph setupParallelZero() {
    return makeGraph("Граничный случай: параллельные рёбра 7 и 5 + ребро веса 0", true,
                     {{"1", "2", 7}, {"1", "2", 5}, {"2", "3", 0}}, "1", "3", 5);
}
Graph setupUnreachable() {
    return makeGraph("Граничный случай: цель недостижима", true, {{"1", "2", 1}, {"3", "4", 1}}, "1", "4", -1);
}
Graph setupNegativeEdge() {
    // Верный ответ 0 (s -> b -> a). Дейкстра обязана отказаться, Флойд — посчитать.
    return makeGraph("Граничный случай: отрицательное ребро", true,
                     {{"s", "a", 1}, {"s", "b", 2}, {"b", "a", -2}}, "s", "a", 0);
}
Graph setupNegativeCycle() {
    return makeGraph("Граничный случай: цикл отрицательного веса 2 -> 3 -> 2", true,
                     {{"1", "2", 1}, {"2", "3", 1}, {"3", "2", -2}, {"3", "4", 1}}, "1", "4", -1);
}
Graph setupBadData() {
    // Специально испорченные данные: проверка ловит их ещё до запуска алгоритмов.
    return makeGraph("Ошибка в данных: цели X нет в графе", true, {{"1", "2", 1}}, "1", "X", 0);
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);  // кириллица в консоли Windows
#endif
    Graph (*setups[])() = {setupExample1, setupTask1,        setupTask2,       setupTask3,
                           setupHard1,    setupHard2,        setupParallelZero, setupUnreachable,
                           setupNegativeEdge, setupNegativeCycle, setupBadData};
    for (auto setup : setups) {
        try {
            solve(setup());
        } catch (const exception& e) {
            cout << "\n=== Граф не собран ===\nОшибка в данных: " << e.what() << "\n";
        }
    }
}
```

### 3.2. Подход B — `libs/main.py`

```python
"""
============================================================================
КР-2. Кратчайшие пути в графе. Подход B — «библиотечный»: Python 3.11 +
networkx (основное решение), numpy и scipy (только для демонстрации ловушек).

1) Дейкстра: networkx.dijkstra_path / dijkstra_path_length.
   Время O((V + E) log V), память O(V + E).
   Идея: внутри networkx — Дейкстра на двоичной куче (heapq), то есть НЕ
   алгоритм «по тетради» (O(V^2), ручной выбор минимума). Библиотека подменяет
   реализацию, а порядок фиксации меток наружу не отдаёт.
   Ограничения: только неотрицательные веса, но networkx это НЕ проверяет
   (см. слабое место №1).

2) Флойд — Уоршелл: networkx.floyd_warshall_numpy (матрица расстояний) +
   networkx.floyd_warshall_predecessor_and_distance (для восстановления пути).
   Время O(V^3) на каждый вызов, то есть два прохода. Память O(V^2): матрица
   numpy float64 плюс словари словарей.
   Идея та же, что в C++: разрешаем промежуточные вершины k = 0..V-1.
   Ограничения: отрицательный цикл даёт исключение NetworkXUnbounded без
   указания, где этот цикл находится.

Графы заданы прямо в коде (список GRAPHS). Сначала решаются задачи тетради,
затем запускаются демонстрации слабых мест (функции demo_1 ... demo_10).

----------------------------------------------------------------------------
СЛАБЫЕ МЕСТА БИБЛИОТЕКИ
(функция -> неявное допущение -> чем плохо на примере -> как обойти вручную)
----------------------------------------------------------------------------
 1. nx.dijkstra_path / dijkstra_path_length
    -> считает, что все веса >= 0, но не проверяет этого.
    -> s->a 1, s->b 2, b->a -2: вернёт 1 (путь s->a), а верно 0 (s->b->a).
       На другом графе тот же вызов падает с ValueError «Contradictory paths
       found». Результат непредсказуем: то тихо неверно, то исключение.
    -> перед вызовом проверить min(вес) >= 0, иначе брать bellman_ford_path.

 2. nx.dijkstra_path на неориентированном nx.Graph с отрицательным ребром
    -> неявно считает, что отрицательное ребро — это просто «короткое» ребро.
    -> s-a 3, a-t -1: вернёт 2. Но по ребру a-t можно ходить туда-обратно,
       это цикл отрицательного веса, и кратчайшего пути не существует.
    -> та же проверка весов; Флойд в networkx этот цикл находит.

 3. Узлы networkx — ключи словаря, то есть должны быть hashable.
    -> узел-список [1] даёт TypeError; узлы 1, 1.0 и True Python считает
       одним ключом (1 == 1.0 == True, хэши равны).
    -> рёбра 1->x, True->y, 1.0->z дают граф с 4 вершинами вместо 6,
       и никакого предупреждения нет.
    -> имена вершин всегда приводить к str и проверять их число.

 4. nx.dijkstra_path(G, s, t) при t, которого нет в графе
    -> NetworkXNoPath «No path to zzz»: «нет вершины» выдаётся за «нет пути».
    -> опечатка в имени вершины выглядит как правильный ответ «пути нет».
    -> до вызова проверить `t in G` (так сделано в build_graph).

 5. Атрибут веса: weight="weight" по умолчанию; ребро без этого атрибута
    имеет вес 1. Плюс nx.shortest_path без weight= запускает BFS, а не
    Дейкстру (скрытый выбор алгоритма).
    -> ребро s->t с атрибутом w=100 считается ребром веса 1, и «кратчайшим»
       оказывается путь через него. shortest_path(G, 'a', 'c') вернёт путь
       с минимумом рёбер, а не с минимумом веса.
    -> всегда передавать weight= явно и проверять, что атрибут есть у каждого ребра.

 6. nx.DiGraph.add_edge для пары, которая уже есть, ПЕРЕЗАПИСЫВАЕТ вес.
    -> дороги 1->2 длиной 5 и 7: останется 7 (последняя), ответ 7 вместо 5.
    -> оставлять минимум вручную (сделано в build_graph) или брать MultiDiGraph.

 7. nx.floyd_warshall_numpy
    -> строки и столбцы идут в порядке G.nodes(), то есть в порядке ВСТАВКИ
       вершин, а не по алфавиту или номерам. Результат — numpy.ndarray
       float64, без имён вершин, «нет пути» = inf (не -1 и не None).
    -> граф из рёбер C->A, A->B: строка 0 — это C. Если читать M[0] как
       «расстояния от A», ответ неверный. nodelist без всех вершин даёт
       NetworkXError.
    -> всегда передавать nodelist= явно, переводить индексы в имена, а
       float в int (с проверкой на inf).

 8. floyd_warshall_numpy не возвращает пути
    -> для пути нужен ещё floyd_warshall_predecessor_and_distance: второй
       проход O(V^3) и словари словарей.
    -> в C++ матрица next заполняется в том же тройном цикле, бесплатно.

 9. scipy.sparse.csgraph.floyd_warshall / dijkstra и плотная матрица
    -> в ПЛОТНОЙ матрице 0 означает «ребра нет». nx.to_numpy_array тоже
       заполняет отсутствующие рёбра нулями.
    -> ребро a->b веса 0 исчезает: scipy выдаёт для c inf вместо 2.
       Предки в scipy возвращаются как -9999, а «нет пути» — как inf.
       «-1 вместо inf» нет ни там, ни там, это частое заблуждение.
    -> csgraph_from_dense(A, null_value=np.inf) после
       to_numpy_array(nonedge=np.inf), или разреженная матрица с явными нулями.

10. Всё, что идёт через numpy (floyd_warshall_numpy, scipy), — это float64
    -> целые больше 2^53 округляются.
    -> ребро веса 2^53+1 = 9007199254740993: Флойд вернёт ...992, а Дейкстра
       (на int Python) — ...993. Две функции одной библиотеки расходятся.
    -> ограничить веса (как в C++: |w| <= 1e9) или считать на int.
============================================================================
"""
import sys

import networkx as nx
import numpy as np

MAX_W = 10**9

# Графы тетради 2: те же, что в vanilla/main.cpp. expected=None — пути нет.
GRAPHS = [
    dict(title="Тетрадь 2, пример 1", directed=True, s="v1", t="v6", expected=8,
         edges=[("v1", "v2", 2), ("v1", "v3", 5), ("v2", "v4", 3), ("v3", "v2", 1), ("v3", "v4", 1),
                ("v3", "v5", 1), ("v4", "v6", 5), ("v5", "v4", 1), ("v5", "v6", 2)]),
    dict(title="Тетрадь 2, задание 1 (орграф)", directed=True, s="1", t="6", expected=13,
         edges=[("1", "2", 1), ("1", "4", 7), ("2", "3", 4), ("3", "1", 2), ("3", "4", 13),
                ("4", "5", 1), ("5", "3", 12), ("5", "6", 5), ("6", "3", 2)]),
    dict(title="Тетрадь 2, задание 2 (рёбра без стрелок)", directed=False, s="1", t="6", expected=7,
         edges=[("1", "2", 3), ("1", "4", 7), ("1", "5", 8), ("2", "3", 1), ("2", "4", 4),
                ("3", "4", 2), ("3", "6", 3), ("4", "5", 3), ("4", "6", 4), ("5", "6", 9)]),
    dict(title="Тетрадь 2, задание 3: склад S -> торговый центр T, минуты", directed=True, s="S", t="T",
         expected=12,
         edges=[("S", "A", 5), ("S", "B", 10), ("A", "C", 3), ("A", "T", 12), ("B", "C", 2), ("C", "T", 4)]),
    dict(title="Тетрадь 2, повышенная 1: «ЛогистикПро», S -> G", directed=True, s="S", t="G", expected=30,
         edges=[("S", "A", 10), ("S", "B", 15), ("A", "C", 12), ("A", "D", 15), ("B", "E", 10),
                ("C", "F", 5), ("D", "F", 10), ("E", "G", 5), ("F", "G", 10), ("D", "G", 20)]),
    dict(title="Тетрадь 2, повышенная 2 (два равных пути)", directed=False, s="1", t="8", expected=12,
         edges=[("1", "2", 4), ("1", "3", 3), ("1", "4", 7), ("2", "4", 6), ("2", "5", 4), ("3", "6", 3),
                ("3", "7", 4), ("4", "7", 11), ("5", "6", 7), ("5", "8", 4), ("6", "8", 8), ("7", "8", 5)]),
    dict(title="Граничный случай: параллельные рёбра 7 и 5 + ребро веса 0", directed=True, s="1", t="3",
         expected=5, edges=[("1", "2", 7), ("1", "2", 5), ("2", "3", 0)]),
    dict(title="Граничный случай: цель недостижима", directed=True, s="1", t="4", expected=None,
         edges=[("1", "2", 1), ("3", "4", 1)]),
    dict(title="Граничный случай: отрицательное ребро", directed=True, s="s", t="a", expected=0,
         edges=[("s", "a", 1), ("s", "b", 2), ("b", "a", -2)]),
    dict(title="Граничный случай: цикл отрицательного веса 2 -> 3 -> 2", directed=True, s="1", t="4",
         expected=None, edges=[("1", "2", 1), ("2", "3", 1), ("3", "2", -2), ("3", "4", 1)]),
    dict(title="Ошибка в данных: цели X нет в графе", directed=True, s="1", t="X", expected=0,
         edges=[("1", "2", 1)]),
]


def build_graph(spec):
    """Собирает nx-граф с проверкой данных. Здесь же стоят обходы слабых мест 3, 4, 6."""
    G = nx.DiGraph() if spec["directed"] else nx.Graph()
    if not spec["edges"]:
        raise ValueError("в графе нет рёбер")
    for u, v, w in spec["edges"]:
        # Обход №3: имена только строки, иначе 1, 1.0 и True станут одной вершиной.
        if not (isinstance(u, str) and isinstance(v, str)) or not u or not v:
            raise ValueError(f"имя вершины должно быть непустой строкой: {u!r}, {v!r}")
        # bool — подкласс int в Python (True == 1), поэтому исключаем его явно.
        if type(w) is not int or abs(w) > MAX_W:
            raise ValueError(f"вес ребра {u}-{v} должен быть целым, |w| <= 1e9: {w!r}")
        # Обход №6: DiGraph перезаписал бы вес, а нам нужен минимальный.
        if G.has_edge(u, v) and G[u][v]["weight"] <= w:
            continue
        G.add_edge(u, v, weight=w)
    # Обход №4: проверяем, что вершины есть, ДО вызова библиотеки.
    for name in (spec["s"], spec["t"]):
        if name not in G:
            raise ValueError(f"вершины '{name}' нет в графе")
    return G


def solve(spec):
    print(f"\n=== {spec['title']} ===")
    G = build_graph(spec)
    s, t = spec["s"], spec["t"]
    exp = spec["expected"]
    print(f"Вершин: {G.number_of_nodes()}, рёбер: {G.number_of_edges()}, "
          f"{'орграф' if G.is_directed() else 'неориентированный'}. Ищем путь {s} -> {t}, "
          f"ожидаемый ответ: {'пути нет' if exp is None else exp}")
    answers = []

    # --- Дейкстра ---
    # Обход №1/№2: networkx не проверяет отрицательные веса, проверяем сами.
    if min(w for _, _, w in G.edges(data="weight")) < 0:
        print("Дейкстра:        отказ — есть отрицательный вес, алгоритм Дейкстры неприменим")
    else:
        try:
            path = nx.dijkstra_path(G, s, t, weight="weight")  # weight= явно: обход №5
            length = nx.dijkstra_path_length(G, s, t, weight="weight")
            print(f"Дейкстра:        {length}   путь: {' -> '.join(path)}")
            answers.append(length)
        except nx.NetworkXNoPath:
            print("Дейкстра:        пути нет")
            answers.append(None)
        print("  порядок фиксации меток: networkx его не сообщает (скрытая куча heapq)")

    # --- Флойд — Уоршелл ---
    nodes = list(G.nodes())  # обход №7: порядок задаём сами и знаем его
    try:
        M = nx.floyd_warshall_numpy(G, nodelist=nodes, weight="weight")
        d = M[nodes.index(s), nodes.index(t)]  # индексы — позиции в nodelist, а не имена
        if np.isinf(d):
            print("Флойд — Уоршелл: пути нет")
            answers.append(None)
        else:
            # Обход №8: путь — отдельной функцией (второй проход O(V^3)).
            pred, _ = nx.floyd_warshall_predecessor_and_distance(G, weight="weight")
            print(f"Флойд — Уоршелл: {int(d)}   путь: {' -> '.join(nx.reconstruct_path(s, t, pred))}")
            answers.append(int(d))
        if len(nodes) <= 8:
            print("  матрица расстояний (строка — откуда, столбец — куда, '-' — пути нет):")
            print("     \t" + "\t".join(nodes))
            for name, row in zip(nodes, M):
                print(f"     {name}\t" + "\t".join("-" if np.isinf(x) else str(int(x)) for x in row))
    except nx.NetworkXUnbounded:
        print("Флойд — Уоршелл: отказ — networkx: «Negative cycle detected» (где именно — не сообщает)")

    ok = all(a == exp for a in answers)
    print(f"Сверка с ожидаемым: {'совпадает' if ok else 'НЕ СОВПАДАЕТ'}")


# ---------------------------------------------------------------------------
# Демонстрации слабых мест: каждая печатает «ожидали» и «библиотека выдала»
# ---------------------------------------------------------------------------
def show(num, title, expected, got, fix):
    print(f"\n[{num}] {title}\n    ожидали:           {expected}\n    библиотека выдала: {got}\n    обход:             {fix}")


def attempt(fn):
    """Выполняет вызов библиотеки и возвращает результат или текст исключения."""
    try:
        return fn()
    except Exception as e:
        return f"исключение {type(e).__name__}: {e}"


def demo_1():
    G = nx.DiGraph()
    G.add_weighted_edges_from([("s", "a", 1), ("s", "b", 2), ("b", "a", -2)])
    G2 = nx.DiGraph()
    G2.add_weighted_edges_from([("s", "a", 2), ("s", "b", 3), ("b", "a", -2), ("a", "t", 1)])
    show(1, "dijkstra_path_length с отрицательным ребром",
         "0 (s -> b -> a), или явный отказ",
         f"{nx.dijkstra_path_length(G, 's', 'a')} — молча неверно; на соседнем графе: "
         f"{attempt(lambda: nx.dijkstra_path_length(G2, 's', 't'))}",
         "проверить веса заранее, при отрицательных — nx.bellman_ford_path_length "
         f"(= {nx.bellman_ford_path_length(G, 's', 'a')})")


def demo_2():
    G = nx.Graph()
    G.add_weighted_edges_from([("s", "a", 3), ("a", "t", -1)])
    show(2, "Неориентированный граф с отрицательным ребром",
         "кратчайшего пути нет: a-t-a — цикл веса -2",
         f"dijkstra_path_length = {nx.dijkstra_path_length(G, 's', 't')}; "
         f"floyd_warshall_numpy: {attempt(lambda: nx.floyd_warshall_numpy(G))}",
         "проверять веса до вызова; две функции одной библиотеки отвечают по-разному")


def demo_3():
    G = nx.DiGraph()
    G.add_edge(1, "x", weight=5)
    G.add_edge(True, "y", weight=1)
    G.add_edge(1.0, "z", weight=1)
    show(3, "Hashable-узлы: 1, True и 1.0",
         "6 вершин: 1, True, 1.0, x, y, z",
         f"{G.number_of_nodes()} вершины: {list(G.nodes())}; узел-список: "
         f"{attempt(lambda: nx.DiGraph().add_edge([1], [2]))}",
         "имена вершин — только str (проверка в build_graph)")


def demo_4():
    G = nx.DiGraph()
    G.add_edge("s", "a", weight=1)
    show(4, "dijkstra_path к вершине, которой нет (опечатка 'zzz')",
         "ошибка «вершины zzz нет в графе»",
         attempt(lambda: nx.dijkstra_path(G, "s", "zzz")),
         "до вызова проверить `t in G`")


def demo_5():
    G = nx.DiGraph()
    G.add_edge("s", "t", w=100)  # атрибут назван 'w', а не 'weight'
    G.add_edge("s", "a", w=1)
    G.add_edge("a", "t", w=1)
    H = nx.DiGraph()
    H.add_weighted_edges_from([("a", "b", 1), ("b", "c", 1), ("a", "c", 10)])
    show(5, "Атрибут веса и скрытый выбор алгоритма",
         "s -> a -> t длины 2; a -> b -> c",
         f"dijkstra_path = {nx.dijkstra_path(G, 's', 't')}, длина {nx.dijkstra_path_length(G, 's', 't')} "
         f"(ребро без 'weight' = 1); shortest_path без weight= = {nx.shortest_path(H, 'a', 'c')} (это BFS)",
         "всегда weight='weight' явно и проверка, что атрибут есть у всех рёбер")


def demo_6():
    G = nx.DiGraph()
    G.add_edge("1", "2", weight=5)
    G.add_edge("1", "2", weight=7)  # вторая дорога между теми же городами
    show(6, "DiGraph и параллельные рёбра 5 и 7",
         "5 (берём лучшую дорогу)",
         f"{nx.dijkstra_path_length(G, '1', '2')} — вес перезаписан последним add_edge",
         "оставлять минимум вручную (build_graph) или nx.MultiDiGraph")


def demo_7():
    G = nx.DiGraph()
    G.add_edge("C", "A", weight=1)
    G.add_edge("A", "B", weight=2)
    M = nx.floyd_warshall_numpy(G)
    show(7, "floyd_warshall_numpy: порядок индексов и тип результата",
         "строка «от A»: A=0, B=2, C=inf",
         f"M[0] = {M[0]} — это строка вершины C (порядок G.nodes() = {list(G.nodes())}); "
         f"тип {type(M).__name__} {M.dtype}; nodelist без C: "
         f"{attempt(lambda: nx.floyd_warshall_numpy(G, nodelist=['A', 'B']))}",
         "nodelist= явно, индексы переводить в имена, float -> int")


def demo_8():
    G = nx.DiGraph()
    G.add_weighted_edges_from([("a", "b", 1), ("b", "c", 1)])
    show(8, "floyd_warshall_numpy не возвращает пути",
         "расстояния и сам путь a -> b -> c",
         f"только матрица {nx.floyd_warshall_numpy(G)[0]}; путь — отдельным вызовом "
         f"floyd_warshall_predecessor_and_distance + reconstruct_path = "
         f"{nx.reconstruct_path('a', 'c', nx.floyd_warshall_predecessor_and_distance(G)[0])}",
         "в C++ матрица next считается в том же тройном цикле")


def demo_9():
    try:
        from scipy.sparse.csgraph import csgraph_from_dense, dijkstra, floyd_warshall
    except ImportError:
        print("\n[9] scipy не установлен — демонстрация пропущена (pip install scipy)")
        return
    G = nx.DiGraph()
    G.add_edge("a", "b", weight=0)
    G.add_edge("b", "c", weight=2)
    A = nx.to_numpy_array(G, nodelist=["a", "b", "c"])  # отсутствующее ребро = 0
    _, pred = dijkstra(np.array([[0.0, 1, 0], [0, 0, 0], [0, 0, 0]]), indices=0, return_predecessors=True)
    fixed = floyd_warshall(csgraph_from_dense(nx.to_numpy_array(G, nonedge=np.inf), null_value=np.inf))[0]
    show(9, "scipy: плотная матрица, где 0 = «ребра нет»",
         "от a: [0, 0, 2]",
         f"{floyd_warshall(A)[0]} — ребро веса 0 пропало; предки для недостижимых = {pred.tolist()} "
         f"(-9999, а не -1), расстояние до недостижимых = inf",
         f"to_numpy_array(nonedge=inf) + csgraph_from_dense(null_value=inf) -> {fixed}")


def demo_10():
    big = 2**53 + 1
    G = nx.DiGraph()
    G.add_edge("a", "b", weight=big)
    show(10, "float64 внутри numpy-функций",
         f"{big}",
         f"floyd_warshall_numpy: {int(nx.floyd_warshall_numpy(G)[0][1])}, "
         f"dijkstra_path_length: {nx.dijkstra_path_length(G, 'a', 'b')} — одна библиотека, два ответа",
         "ограничивать веса (|w| <= 1e9, как в C++) или не смешивать int- и numpy-функции")


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")  # кириллица в консоли Windows
    for spec in GRAPHS:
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
| Дейкстра | A, C++ | O(V² + E) | O(V + E) | 27 | 2 (V1, V2 — см. раздел 6) |
| Дейкстра | B, networkx | O((V + E) log V)** | O(V + E) | 2 вызова + 1 строка проверки весов + `build_graph` (16 строк) | **6** (№ 1–6) |
| Флойд — Уоршелл | A, C++ | O(V³) | O(V²) | 25 | 2 (V3, V4) |
| Флойд — Уоршелл | B, networkx + numpy | O(V³) × 2 вызова*** | O(V²) матрица float64 + O(V²) словари | 3 вызова + 3 строки на `nodelist`/индексы + тот же `build_graph` | **6** (№ 3, 6–10) |
| Весь файл | A | — | — | 237 (всего 328 с комментариями) | — |
| Весь файл | B | — | — | 213 (всего 361 с комментариями и блоком слабых мест) | — |

\* Строки без пустых и комментариев. Для A считается тело функции алгоритма, для B — вызовы библиотеки и строки, которые пришлось написать, чтобы обойти её слабые места (`build_graph`, проверка весов, `nodelist`).
\*\* В networkx Дейкстра работает на двоичной куче. Это другой алгоритм, чем O(V²) из тетради, и подмена скрыта от пользователя.
\*\*\* `floyd_warshall_numpy` не возвращает пути, поэтому для пути нужен второй проход `floyd_warshall_predecessor_and_distance`.

Главное в таблице — последний столбец. Сам вызов библиотеки занимает 2–3 строки, но ещё около 20 строк пришлось написать, чтобы защититься от самой библиотеки. Без них граничные данные дают неверный ответ.

## 5. Слабые места библиотек

Все примеры ниже не выдуманы: `libs/main.py` выполняет каждый в функциях `demo_1 … demo_10` и печатает «ожидали / библиотека выдала / обход». На защите эти примеры можно показать вживую.

### № 1. `nx.dijkstra_path` не проверяет отрицательные веса
- **Пример.** Рёбра s→a 1, s→b 2, b→a −2. Верный ответ 0 (путь s → b → a), библиотека молча возвращает **1**. На соседнем графе тот же вызов падает с `ValueError: Contradictory paths found`.
- **Почему это важно на защите.** *Преподаватель спросит: «Почему Дейкстра не работает с отрицательными весами?»* Ответ: после фиксации метки алгоритм к вершине больше не возвращается. Вершина a фиксируется с меткой 1 раньше, чем станет известно ребро b→a. В моём C++ это проверяется до запуска (`dijkstra()`, первые строки), а networkx ведёт себя непредсказуемо: в одном случае выдаёт неверное число, в другом — исключение.

### № 2. Неориентированный граф с отрицательным ребром
- **Пример.** Рёбра s–a 3, a–t −1. `dijkstra_path_length` возвращает **2**. Но по ребру a–t можно ходить туда и обратно, это цикл веса −2, и кратчайшего пути не существует. `floyd_warshall_numpy` на том же графе выбрасывает `NetworkXUnbounded`.
- **Почему важно.** *«Бывает ли отрицательный цикл в неориентированном графе?»* Да: любое отрицательное ребро само по себе образует такой цикл. Здесь две функции одной библиотеки дают противоречивые ответы.

### № 3. Узлы должны быть hashable, и равные ключи сливаются
- **Пример.** Рёбра 1→x, True→y, 1.0→z дают граф из **4** вершин вместо 6, потому что для Python 1 == 1.0 == True. Узел-список вызывает `TypeError: unhashable type`.
- **Почему важно.** *«Как networkx хранит граф?»* Как словарь словарей: вершина — это ключ словаря. Поэтому в C++ вершины — строки в `vector<string>`, а в Python `build_graph` требует только str.

### № 4. Нет вершины — библиотека говорит «нет пути»
- **Пример.** `dijkstra_path(G, 's', 'zzz')` выдаёт `NetworkXNoPath: No path to zzz.`
- **Почему важно.** Опечатка в имени вершины выглядит как правильный ответ «пути нет». В обоих подходах вершины проверяются при сборке графа (`makeGraph` / `build_graph`).

### № 5. Атрибут веса и скрытый выбор алгоритма
- **Пример 1.** Вес записан в атрибут `w=100` вместо `weight`. networkx считает вес каждого ребра равным 1 и выбирает путь s → t «длиной 1».
- **Пример 2.** `nx.shortest_path(G, 'a', 'c')` без `weight=` запускает **BFS** и возвращает путь с минимумом рёбер (a → c, вес 10), а не с минимумом веса (a → b → c, вес 2).
- **Почему важно.** *«Каким алгоритмом вы считали?»* С библиотекой честный ответ — «зависит от аргументов». Одно забытое `weight=` меняет алгоритм без всякого предупреждения.

### № 6. `DiGraph` перезаписывает параллельные рёбра
- **Пример.** Две дороги 1→2 длиной 5 и 7. `add_edge` дважды, ответ **7** (последнее записанное ребро).
- **Почему важно.** *«Что будет, если между городами две дороги?»* В C++ в матрицу Флойда кладётся минимум (`if (e.w < d)`), а Дейкстра сама выбирает лучшее ребро при релаксации. В networkx минимум приходится выбирать вручную или переходить на `MultiDiGraph`.

### № 7. `floyd_warshall_numpy`: порядок индексов и тип результата
- **Пример.** Граф из рёбер C→A, A→B. `M[0] = [0, 1, 3]` — это строка вершины **C**, потому что порядок строк равен `G.nodes()`, то есть порядку вставки. Результат имеет тип `numpy.ndarray` float64, имён вершин в нём нет, «пути нет» обозначается `inf`. Неполный `nodelist` вызывает `NetworkXError`.
- **Почему важно.** *«Как прочитать строку для вершины A?»* Только через явный `nodelist` и `nodelist.index('A')`. Иначе студент уверенно назовёт чужую строку.

### № 8. Флойд в networkx не возвращает пути
- Матрица `floyd_warshall_numpy` содержит только расстояния. Для пути нужен второй вызов `floyd_warshall_predecessor_and_distance`, то есть ещё O(V³) и словари словарей. В C++ матрица `next` заполняется в том же тройном цикле.
- **Почему важно.** *«Как восстановить путь во Флойде?»* Матрица next: `next[i][j] = next[i][k]` при улучшении. Это одна строка, которую библиотека прячет.

### № 9. scipy: в плотной матрице 0 значит «ребра нет»
- **Пример.** Рёбра a→b веса 0 и b→c веса 2. `nx.to_numpy_array` заполняет отсутствующие рёбра нулями, а scipy в плотной матрице считает 0 отсутствием ребра. Ответ от a: `[0, inf, inf]` вместо `[0, 0, 2]`. Предки недостижимых вершин в scipy равны **−9999**, расстояние до них — **inf**.
- **Почему важно.** *«Как в матрице смежности отличить ребро веса 0 от отсутствия ребра?»* Никак, если не договориться: в C++ «нет ребра» — это `INF`, а 0 — обычный вес. Частое заблуждение «scipy возвращает −1 вместо inf» неверно: −1 там нет, есть inf и −9999. Обход: `to_numpy_array(nonedge=np.inf)` плюс `csgraph_from_dense(..., null_value=np.inf)`.

### № 10. float64 в numpy-функциях
- **Пример.** Ребро веса 2⁵³ + 1. `floyd_warshall_numpy` возвращает …992, `dijkstra_path_length` (на int Python) возвращает …993. Одна библиотека — два разных ответа.
- **Почему важно.** *«Почему в C++ ограничение |w| ≤ 10⁹?»* Чтобы сумма весов пути гарантированно помещалась в `long long`, а `INF + w` не переполнялся.

## 6. Слабые места vanilla-подхода

| № | Слабое место | Чем грозит | Как закрыто в коде |
|---|---|---|---|
| V1 | Дейкстра за O(V²) без кучи | на разреженном графе с 10⁵ вершин — 10¹⁰ операций | по условию куча запрещена; для графов тетради это мгновенно |
| V2 | Всё написано вручную: легко ошибиться (знак, порядок циклов, переполнение) | неверный ответ без сообщения | сверка с ожидаемым ответом для каждого графа; два алгоритма проверяют друг друга |
| V3 | Матрица Флойда V × V | при V = 30 000 нужно 7,2 ГБ | ограничение `MAX_V_FLOYD = 3000` с понятной ошибкой |
| V4 | Поиск вершины по имени перебором (map запрещён) | O(V) на каждую вершину при сборке | для учебных графов незаметно |

## 7. Выводы

1. **Скрытые алгоритмы.** `dijkstra_path` — это не Дейкстра из тетради, а версия на куче. `shortest_path` без `weight=` вообще BFS. Для Флойда пути считаются вторым отдельным проходом. На вопрос «каким алгоритмом вы решали?» с библиотекой нет точного ответа.
2. **Неявные допущения.** Неотрицательные веса не проверяются, отсутствующий вес равен 1, параллельные рёбра перезаписываются, 0 в плотной матрице означает «нет ребра», вычисления идут во float64. Ни одно из этих допущений не видно в вызове функции.
3. **Непредсказуемость на граничных данных.** Один и тот же класс ошибки (отрицательный вес) даёт то неверное число, то исключение. Две функции одной библиотеки противоречат друг другу (№ 2, № 10).
4. **Потеря контроля.** Порядок фиксации меток (шаги тетради), место отрицательного цикла и путь без второго прохода получить нельзя.
5. **Короче — не значит проще.** Около 20 строк Python-кода (`build_graph`, проверка весов, явный `nodelist`) защищают от самой библиотеки. Без них параллельные рёбра, отрицательный вес и опечатка в имени вершины дали бы неверный ответ или вводящую в заблуждение ошибку.

Для учебной задачи, где нужно объяснить каждый шаг, ручная реализация лучше. Библиотека подходит для быстрой проверки ответа, если знать все её допущения, перечисленные выше.
