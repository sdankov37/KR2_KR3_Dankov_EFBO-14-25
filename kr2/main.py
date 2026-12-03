import sys
import networkx as nx
import numpy as np

# Базовые графы тетради 2
GRAPHS = [
    dict(
        title="Пример 1",
        directed=True,
        s="v1",
        t="v6",
        expected=8,
        edges=[
            ("v1", "v2", 2), ("v1", "v3", 5), ("v2", "v4", 3),
            ("v3", "v2", 1), ("v3", "v4", 1), ("v3", "v5", 1),
            ("v4", "v6", 5), ("v5", "v4", 1), ("v5", "v6", 2),
        ],
    ),
    dict(
        title="Задание 1 (орграф)",
        directed=True,
        s="1",
        t="6",
        expected=13,
        edges=[
            ("1", "2", 1), ("1", "4", 7), ("2", "3", 4),
            ("3", "1", 2), ("3", "4", 13), ("4", "5", 1),
            ("5", "3", 12), ("5", "6", 5), ("6", "3", 2),
        ],
    ),
    dict(
        title="Задание 2 (рёбра без стрелок)",
        directed=False,
        s="1",
        t="6",
        expected=7,
        edges=[
            ("1", "2", 3), ("1", "4", 7), ("1", "5", 8),
            ("2", "3", 1), ("2", "4", 4), ("3", "4", 2),
            ("3", "6", 3), ("4", "5", 3), ("4", "6", 4), ("5", "6", 9),
        ],
    ),
]


def build_graph(spec):
    """Собирает граф с защитой от перезаписи параллельных рёбер и проверкой вершин."""
    G = nx.DiGraph() if spec["directed"] else nx.Graph()
    for u, v, w in spec["edges"]:
        if G.has_edge(u, v) and G[u][v]["weight"] <= w:
            continue
        G.add_edge(u, v, weight=w)

    for name in (spec["s"], spec["t"]):
        if name not in G:
            raise ValueError(f"Вершины '{name}' нет в графе")
    return G


def solve(spec):
    print(f"\n{spec['title']}")
    G = build_graph(spec)
    s, t = spec["s"], spec["t"]
    exp = spec["expected"]

    # 1. Алгоритм Дейкстры
    if min(w for _, _, w in G.edges(data="weight")) < 0:
        print("Дейкстра: отказ (есть отрицательный вес)")
    else:
        try:
            path = nx.dijkstra_path(G, s, t, weight="weight")
            length = nx.dijkstra_path_length(G, s, t, weight="weight")
            print(f"Дейкстра:        {length} | путь: {' -> '.join(path)}")
        except nx.NetworkXNoPath:
            print("Дейкстра: пути нет")

    # 2. Алгоритм Флойда — Уоршелла
    nodes = list(G.nodes())
    try:
        M = nx.floyd_warshall_numpy(G, nodelist=nodes, weight="weight")
        d = M[nodes.index(s), nodes.index(t)]

        if np.isinf(d):
            print("Флойд — Уоршелл: пути нет")
        else:
            pred, _ = nx.floyd_warshall_predecessor_and_distance(G, weight="weight")
            path = nx.reconstruct_path(s, t, pred)
            print(f"Флойд — Уоршелл: {int(d)} | путь: {' -> '.join(path)}")

        print("Матрица расстояний:")
        print("   \t" + "\t".join(nodes))
        for name, row in zip(nodes, M):
            vals = "\t".join("-" if np.isinf(x) else str(int(x)) for x in row)
            print(f"   {name}\t{vals}")

    except nx.NetworkXUnbounded:
        print("Флойд — Уоршелл: обнаружен отрицательный цикл")

    print(f"Ожидаемый ответ: {exp}")


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")

    for spec in GRAPHS:
        try:
            solve(spec)
        except ValueError as e:
            print(f"Ошибка в данных: {e}")


if __name__ == "__main__":
    main()
