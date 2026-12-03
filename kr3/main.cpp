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
