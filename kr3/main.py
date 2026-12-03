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
