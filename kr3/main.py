import sys
import networkx as nx
from networkx.algorithms.flow import edmonds_karp

MAX_C = 10**9

NETWORKS = [
    dict(title="Задание 1: поток из 1 в 6", directed=True, s="1", t="6", expected=7,
         edges=[("1", "2", 3), ("1", "4", 5), ("4", "2", 4), ("2", "3", 5), ("3", "6", 5), ("3", "5", 6),
                ("4", "5", 2), ("5", "6", 7)]),
    dict(title="Задание 2", directed=True, s="S", t="T", expected=10,
         edges=[("S", "A", 10), ("S", "B", 5), ("A", "C", 8), ("B", "D", 6), ("C", "E", 6), ("C", "D", 3),
                ("D", "F", 5), ("E", "F", 8), ("F", "T", 10)]),
    dict(title="Задание 3", directed=True, s="S", t="T", expected=7,
         edges=[("S", "A", 12), ("S", "B", 7), ("A", "C", 5), ("B", "C", 3), ("C", "E", 6), ("C", "D", 10),
                ("D", "E", 5), ("D", "F", 4), ("E", "F", 5), ("F", "T", 7)]),
]


def build_network(spec):
    G = nx.DiGraph()
    for u, v, c in spec["edges"]:
        if type(c) is not int or c < 0 or c > MAX_C:
            raise ValueError(f"ёмкость ребра {u} -> {v} должна быть целым числом 0..1e9: {c!r}")
        arcs = [(u, v)] if spec["directed"] else [(u, v), (v, u)]
        for a, b in arcs:
            old = G[a][b]["capacity"] if G.has_edge(a, b) else 0
            G.add_edge(a, b, capacity=old + c)
    return G


def edge_flows(spec, flow):
    rows, seen = [], set()
    for u, v, _ in spec["edges"]:
        if (u, v) in seen:
            continue
        seen.add((u, v))
        f = flow[u][v] if spec["directed"] else flow[u][v] - flow[v][u]
        if not spec["directed"] and f < 0:
            u, v, f = v, u, -f
        rows.append(f"    {u} -> {v}\t{f}")
    return "\n".join(rows)


def solve(spec):
    print(f"\n{spec['title']}")
    G = build_network(spec)
    s, t, exp = spec["s"], spec["t"], spec["expected"]
    print(f"Вершин: {G.number_of_nodes()}, дуг: {G.number_of_edges()}"
          f"{', орграф' if spec['directed'] else ', неориентированная'}. "
          f"Поток {s} -> {t}, ожидаемый ответ: {exp}")

    v_default, f_default = nx.maximum_flow(G, s, t, capacity="capacity")
    v_ek, f_ek = nx.maximum_flow(G, s, t, capacity="capacity", flow_func=edmonds_karp)

    print(f"nx.maximum_flow (по умолчанию — preflow_push, НЕ Форд — Фалкерсон): {v_default}")
    print(f"nx.maximum_flow(flow_func=edmonds_karp): {v_ek}")
    if G.number_of_nodes() <= 20:
        print("Итоговый поток по рёбрам, preflow_push:\n" + edge_flows(spec, f_default))
        print("Итоговый поток по рёбрам, Эдмондс — Карп:\n" + edge_flows(spec, f_ek))

    cut_value, (S, T) = nx.minimum_cut(G, s, t, capacity="capacity", flow_func=edmonds_karp)
    cut_edges = [(u, v) for u, v in G.edges() if u in S and v not in S]
    order = list(G.nodes())
    print(f"Минимальный разрез: S' = {{{', '.join(x for x in order if x in S)}}}, "
          f"T' = {{{', '.join(x for x in order if x in T)}}}; рёбра разреза: "
          + ("  ".join(f"{u} -> {v} ({G[u][v]['capacity']})" for u, v in cut_edges) or "нет"))
    print(f"Ёмкость разреза = {cut_value}"
          + (" = максимальному потоку" if cut_value == v_ek else " — ОШИБКА"))


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    for spec in NETWORKS:
        solve(spec)


if __name__ == "__main__":
    main()