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
