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
