#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

const long long MAX_C = 1000000000;

struct Arc
{
    int from, to;
    long long cap, flow;
};
struct EdgeSpec
{
    string from, to;
    long long cap;
};

struct Network
{
    string title;
    bool directed = true;
    bool showResidual = false;
    vector<string> names;
    vector<Arc> arcs;
    vector<vector<int>> adj;
    int s = -1, t = -1;
    long long expected = 0;

    int n() const { return (int)names.size(); }
    long long residual(int a) const { return arcs[a].cap - arcs[a].flow; }
    int find(const string &name) const
    {
        for (int i = 0; i < n(); i++)
            if (names[i] == name)
                return i;
        return -1;
    }
    int vertex(const string &name)
    {
        int i = find(name);
        if (i >= 0)
            return i;
        names.push_back(name);
        adj.push_back({});
        return n() - 1;
    }
};

Network makeNetwork(const string &title, bool directed, const vector<EdgeSpec> &edges, const string &source,
                    const string &sink, long long expected, bool showResidual = false)
{
    Network g;
    g.title = title;
    g.directed = directed;
    g.expected = expected;
    g.showResidual = showResidual;

    for (const EdgeSpec &e : edges)
    {
        int u = g.vertex(e.from), v = g.vertex(e.to);
        g.adj[u].push_back((int)g.arcs.size());
        g.arcs.push_back({u, v, e.cap, 0});
        g.adj[v].push_back((int)g.arcs.size());
        g.arcs.push_back({v, u, directed ? 0 : e.cap, 0});
    }

    g.s = g.find(source);
    g.t = g.find(sink);
    return g;
}

bool findPathDFS(const Network &g, int v, vector<bool> &seen, vector<int> &parentArc)
{
    if (v == g.t)
        return true;
    seen[v] = true;
    for (int a : g.adj[v])
    {
        int u = g.arcs[a].to;
        if (!seen[u] && g.residual(a) > 0)
        {
            parentArc[u] = a;
            if (findPathDFS(g, u, seen, parentArc))
                return true;
        }
    }
    return false;
}

bool findPathBFS(const Network &g, vector<int> &parentArc)
{
    vector<bool> seen(g.n(), false);
    vector<int> queue{g.s};
    seen[g.s] = true;
    for (size_t head = 0; head < queue.size(); head++)
    {
        int v = queue[head];
        for (int a : g.adj[v])
        {
            int u = g.arcs[a].to;
            if (!seen[u] && g.residual(a) > 0)
            {
                seen[u] = true;
                parentArc[u] = a;
                if (u == g.t)
                    return true;
                queue.push_back(u);
            }
        }
    }
    return false;
}

struct FlowResult
{
    Network net;
    long long value = 0;
    int iterations = 0;
    string log;
};

string pathStr(const Network &g, const vector<int> &parentArc)
{
    string s = g.names[g.t];
    for (int v = g.t; v != g.s; v = g.arcs[parentArc[v]].from)
        s = g.names[g.arcs[parentArc[v]].from] + " -> " + s;
    return s;
}

string flowTable(const Network &g)
{
    string r;
    for (size_t a = 0; a < g.arcs.size(); a += 2)
    {
        int k = (int)a;
        if (!g.directed && g.arcs[k].flow < 0)
            k ^= 1;
        const Arc &A = g.arcs[k];
        r += "    " + g.names[A.from] + " -> " + g.names[A.to] + "\t" + to_string(A.flow) + " / " + to_string(A.cap) +
             "\tостаток вперёд " + to_string(g.residual(k)) + ", назад " + to_string(g.residual(k ^ 1)) + "\n";
    }
    return r;
}

FlowResult maxFlow(Network g, bool useBFS, bool writeLog)
{
    FlowResult r;
    vector<int> parentArc(g.n(), -1);
    while (true)
    {
        bool found;
        if (useBFS)
        {
            found = findPathBFS(g, parentArc);
        }
        else
        {
            vector<bool> seen(g.n(), false);
            found = findPathDFS(g, g.s, seen, parentArc);
        }
        if (!found)
            break;

        long long x = -1;
        for (int v = g.t; v != g.s; v = g.arcs[parentArc[v]].from)
            if (x < 0 || g.residual(parentArc[v]) < x)
                x = g.residual(parentArc[v]);

        for (int v = g.t; v != g.s; v = g.arcs[parentArc[v]].from)
        {
            g.arcs[parentArc[v]].flow += x;
            g.arcs[parentArc[v] ^ 1].flow -= x;
        }

        r.value += x;
        r.iterations++;
        if (writeLog)
        {
            r.log += "  " + to_string(r.iterations) + ") " + pathStr(g, parentArc) + "   +" + to_string(x) +
                     "   (поток = " + to_string(r.value) + ")\n";
            if (g.showResidual)
                r.log += "   остаточная сеть после шага " + to_string(r.iterations) + ":\n" + flowTable(g);
        }
    }
    r.net = g;
    return r;
}

string minCut(const Network &g, long long &capacity)
{
    vector<bool> inS(g.n(), false);
    vector<int> queue{g.s};
    inS[g.s] = true;
    for (size_t h = 0; h < queue.size(); h++)
        for (int a : g.adj[queue[h]])
            if (g.residual(a) > 0 && !inS[g.arcs[a].to])
            {
                inS[g.arcs[a].to] = true;
                queue.push_back(g.arcs[a].to);
            }
    string S, T, cut;
    for (int v = 0; v < g.n(); v++)
    {
        string &part = inS[v] ? S : T;
        part += (part.empty() ? "" : ", ") + g.names[v];
    }
    capacity = 0;
    for (size_t a = 0; a < g.arcs.size(); a++)
    {
        const Arc &A = g.arcs[a];
        if ((a % 2 == 0 || !g.directed) && inS[A.from] && !inS[A.to])
        {
            capacity += A.cap;
            cut += "  " + g.names[A.from] + " -> " + g.names[A.to] + " (" + to_string(A.cap) + ")";
        }
    }
    return "S' = {" + S + "}, T' = {" + T + "}; рёбра разреза:" + (cut.empty() ? " нет" : cut);
}

void solve(const Network &g)
{
    cout << "\n"
         << g.title << "\n";
    cout << "Вершин: " << g.n() << ", рёбер: " << g.arcs.size() / 2 << (g.directed ? ", орграф" : ", неориентированная")
         << ". Поток " << g.names[g.s] << " -> " << g.names[g.t] << ", ожидаемый ответ: " << g.expected << "\n";
    bool small = g.n() <= 20;
    FlowResult ff = maxFlow(g, false, small);
    FlowResult ek = maxFlow(g, true, small);
    if (small)
    {
        cout << "Форд — Фалкерсон (DFS), увеличивающие пути:\n"
             << ff.log;
        cout << "Эдмондс — Карп (BFS), увеличивающие пути:\n"
             << ek.log;
        cout << "Итоговый поток по рёбрам, Форд — Фалкерсон:\n"
             << flowTable(ff.net);
        cout << "Итоговый поток по рёбрам, Эдмондс — Карп:\n"
             << flowTable(ek.net);
    }
    long long cutCap;
    string cut = minCut(ek.net, cutCap);
    cout << "Максимальный поток: Форд — Фалкерсон = " << ff.value << " (итераций " << ff.iterations
         << "), Эдмондс — Карп = " << ek.value << " (итераций " << ek.iterations << ")\n";
    cout << "Минимальный разрез: " << cut << "\n";
    cout << "Ёмкость разреза = " << cutCap << (cutCap == ek.value ? " = максимальному потоку" : " — ОШИБКА") << "\n";
}

Network setupTask1()
{
    return makeNetwork("Задание 1: поток из 1 в 6", true,
                       {{"1", "2", 3}, {"1", "4", 5}, {"4", "2", 4}, {"2", "3", 5}, {"3", "6", 5}, {"3", "5", 6}, {"4", "5", 2}, {"5", "6", 7}},
                       "1", "6", 7);
}

Network setupTask2()
{
    return makeNetwork("Задание 2", true,
                       {{"S", "A", 10}, {"S", "B", 5}, {"A", "C", 8}, {"B", "D", 6}, {"C", "E", 6}, {"C", "D", 3}, {"D", "F", 5}, {"E", "F", 8}, {"F", "T", 10}},
                       "S", "T", 10);
}

Network setupTask3()
{
    return makeNetwork("Задание 3", true,
                       {{"S", "A", 12}, {"S", "B", 7}, {"A", "C", 5}, {"B", "C", 3}, {"C", "E", 6}, {"C", "D", 10}, {"D", "E", 5}, {"D", "F", 4}, {"E", "F", 5}, {"F", "T", 7}},
                       "S", "T", 7);
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    Network (*setups[])() = {setupTask1, setupTask2, setupTask3};

    for (auto setup : setups)
    {
        solve(setup());
    }
}