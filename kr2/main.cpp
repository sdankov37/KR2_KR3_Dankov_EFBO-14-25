#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

const long long INF = 4000000000000000LL;

struct Edge
{
    int from, to;
    long long w;
};
struct EdgeSpec
{
    string from, to;
    long long w;
};

struct Graph
{
    string title;
    bool directed = true;
    vector<string> names;
    vector<Edge> edges;
    vector<vector<int>> adj;
    int s = -1, t = -1;
    long long expected = 0;

    int n() const { return (int)names.size(); }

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

Graph makeGraph(const string &title, bool directed, const vector<EdgeSpec> &edges,
                const string &source, const string &target, long long expected)
{
    Graph g;
    g.title = title;
    g.directed = directed;
    g.expected = expected;

    for (const EdgeSpec &e : edges)
    {
        int u = g.vertex(e.from), v = g.vertex(e.to);
        g.adj[u].push_back((int)g.edges.size());
        g.edges.push_back({u, v, e.w});
        if (!directed)
        {
            g.adj[v].push_back((int)g.edges.size());
            g.edges.push_back({v, u, e.w});
        }
    }

    g.s = g.find(source);
    g.t = g.find(target);
    return g;
}

struct DijkstraResult
{
    vector<long long> dist;
    vector<int> parent;
    vector<int> order;
};

DijkstraResult dijkstra(const Graph &g)
{
    int n = g.n();
    DijkstraResult r;
    r.dist.assign(n, INF);
    r.parent.assign(n, -1);

    vector<bool> fixed(n, false);
    r.dist[g.s] = 0;

    for (int step = 0; step < n; step++)
    {
        int v = -1;
        for (int u = 0; u < n; u++)
            if (!fixed[u] && (v == -1 || r.dist[u] < r.dist[v]))
                v = u;

        if (r.dist[v] == INF)
            break;

        fixed[v] = true;
        r.order.push_back(v);

        for (int k : g.adj[v])
        {
            const Edge &e = g.edges[k];
            if (!fixed[e.to] && r.dist[v] + e.w < r.dist[e.to])
            {
                r.dist[e.to] = r.dist[v] + e.w;
                r.parent[e.to] = v;
            }
        }
    }

    return r;
}

struct FloydResult
{
    vector<vector<long long>> d;
    vector<vector<int>> next;
};

FloydResult floydWarshall(const Graph &g)
{
    int n = g.n();
    FloydResult r;
    r.d.assign(n, vector<long long>(n, INF));
    r.next.assign(n, vector<int>(n, -1));

    for (int i = 0; i < n; i++)
        r.d[i][i] = 0;

    for (const Edge &e : g.edges)
    {
        if (e.w < r.d[e.from][e.to])
        {
            r.d[e.from][e.to] = e.w;
            r.next[e.from][e.to] = e.to;
        }
    }

    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++)
        {
            if (r.d[i][k] == INF)
                continue;
            for (int j = 0; j < n; j++)
                if (r.d[k][j] != INF && r.d[i][k] + r.d[k][j] < r.d[i][j])
                {
                    r.d[i][j] = r.d[i][k] + r.d[k][j];
                    r.next[i][j] = r.next[i][k];
                }
        }

    return r;
}

string pathByParent(const Graph &g, const vector<int> &parent, int v)
{
    vector<int> rev;
    for (; v != -1; v = parent[v])
        rev.push_back(v);

    string s;
    for (int i = (int)rev.size() - 1; i >= 0; i--)
        s += g.names[rev[i]] + (i ? " -> " : "");
    return s;
}

string pathByNext(const Graph &g, const FloydResult &f, int u, int v)
{
    string s = g.names[u];
    while (u != v)
    {
        u = f.next[u][v];
        s += " -> " + g.names[u];
    }
    return s;
}

string num(long long x)
{
    return x >= INF ? "-" : to_string(x);
}

void solve(const Graph &g)
{
    cout << g.title << "\n";
    cout << "Вершин: " << g.n()
         << ", рёбер: " << (g.directed ? g.edges.size() : g.edges.size() / 2)
         << (g.directed ? ", орграф" : ", неориентированный")
         << ". Ищем путь " << g.names[g.s] << " -> " << g.names[g.t]
         << ", ожидаемый ответ: " << (g.expected < 0 ? "пути нет" : to_string(g.expected)) << "\n";

    DijkstraResult r = dijkstra(g);
    long long dAnswer = r.dist[g.t] >= INF ? -1 : r.dist[g.t];

    cout << "Дейкстра: ";
    if (dAnswer < 0)
    {
        cout << "пути нет\n";
    }
    else
    {
        cout << dAnswer << "   путь: " << pathByParent(g, r.parent, g.t) << "\n";
    }

    cout << "Порядок фиксации меток: ";
    for (size_t i = 0; i < r.order.size(); i++)
        cout << (i ? ", " : "") << g.names[r.order[i]] << "(" << r.dist[r.order[i]] << ")";
    cout << "\n";

    FloydResult f = floydWarshall(g);
    long long fAnswer = f.d[g.s][g.t] >= INF ? -1 : f.d[g.s][g.t];

    cout << "Флойд — Уоршелл: ";
    if (fAnswer < 0)
    {
        cout << "Пути нет\n";
    }
    else
    {
        cout << fAnswer << "путь: " << pathByNext(g, f, g.s, g.t) << "\n";
    }

    if (g.n() <= 8)
    {
        cout << "Матрица расстояний:\n     ";
        for (int j = 0; j < g.n(); j++)
            cout << "\t" << g.names[j];
        cout << "\n";

        for (int i = 0; i < g.n(); i++)
        {
            cout << "     " << g.names[i];
            for (int j = 0; j < g.n(); j++)
                cout << "\t" << num(f.d[i][j]);
            cout << "\n";
        }
    }
}

Graph setupExample1()
{
    return makeGraph("Пример 1", true,
                     {{"v1", "v2", 2}, {"v1", "v3", 5}, {"v2", "v4", 3}, {"v3", "v2", 1}, {"v3", "v4", 1}, {"v3", "v5", 1}, {"v4", "v6", 5}, {"v5", "v4", 1}, {"v5", "v6", 2}},
                     "v1", "v6", 8);
}

Graph setupTask1()
{
    return makeGraph("Задание 1 (орграф)", true,
                     {{"1", "2", 1}, {"1", "4", 7}, {"2", "3", 4}, {"3", "1", 2}, {"3", "4", 13}, {"4", "5", 1}, {"5", "3", 12}, {"5", "6", 5}, {"6", "3", 2}},
                     "1", "6", 13);
}

Graph setupTask2()
{
    return makeGraph("Задание 2 (рёбра без стрелок)", false,
                     {{"1", "2", 3}, {"1", "4", 7}, {"1", "5", 8}, {"2", "3", 1}, {"2", "4", 4}, {"3", "4", 2}, {"3", "6", 3}, {"4", "5", 3}, {"4", "6", 4}, {"5", "6", 9}},
                     "1", "6", 7);
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    Graph (*setups[])() = {setupExample1, setupTask1, setupTask2};

    for (auto setup : setups)
    {
        solve(setup());
    }
}