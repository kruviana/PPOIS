
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <limits>
#include <stdexcept>
#include <clocale>
#include "LibrarySort.h"
#include "Graph.h"

struct Student {
    std::string name;
    int course;
    double gpa;

    bool operator<(const Student& other) const {
        if (course != other.course) return course < other.course;
        if (name != other.name) return name < other.name;
        return gpa < other.gpa;
    }

    bool operator==(const Student& other) const {
        return name == other.name && course == other.course && gpa == other.gpa;
    }
};

std::ostream& operator<<(std::ostream& os, const Student& s) {
    os << s.name << " [курс " << s.course << ", ср. балл " << std::fixed << std::setprecision(2) << s.gpa << "]";
    return os;
}

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool cond, const std::string& msg) {
    if (cond) {
        ++g_passed;
    } else {
        ++g_failed;
        std::cerr << "[FAIL] " << msg << "\n";
    }
}

template <typename Func>
void checkThrows(Func&& fn, const std::string& msg) {
    try {
        fn();
        ++g_failed;
        std::cerr << "[FAIL - expected exception] " << msg << "\n";
    } catch (const std::exception&) {
        ++g_passed;
    }
}

} // namespace

bool runUnitTests() {
    g_passed = 0;
    g_failed = 0;

    {
        int raw_arr[] = {88, 11, 44, 22, 66, 33, 55, 0, -5, 88};
        librarySort(raw_arr);
        check(std::is_sorted(std::begin(raw_arr), std::end(raw_arr)), "librarySort on C-array");

        int raw_arr2[] = {88, 11, 44, 22, 66, 33, 55, 0, -5, 88};
        spreadSort(raw_arr2);
        check(std::is_sorted(std::begin(raw_arr2), std::end(raw_arr2)), "spreadSort on C-array");

        std::vector<int> empty_vec;
        librarySort(empty_vec);
        spreadSort(empty_vec);
        check(empty_vec.empty(), "sorting empty vector");

        std::vector<int> same_vec(25, 42);
        spreadSort(same_vec);
        check(std::is_sorted(same_vec.begin(), same_vec.end()) && same_vec.front() == 42,
              "spreadSort on uniform elements");

        std::vector<int> many_nums;
        for (int i = 60; i >= 1; --i) {
            many_nums.push_back((i * 17) % 97);
        }
        auto vec_for_lib = many_nums;
        auto vec_for_spread = many_nums;
        librarySort(vec_for_lib);
        spreadSort(vec_for_spread);
        check(std::is_sorted(vec_for_lib.begin(), vec_for_lib.end()), "librarySort on 60 ints");
        check(std::is_sorted(vec_for_spread.begin(), vec_for_spread.end()), "spreadSort on 60 ints");

        std::vector<Student> students = {
            {"Анна", 3, 4.5},
            {"Борис", 1, 4.9},
            {"Виктор", 2, 3.8},
            {"Галина", 1, 4.2},
            {"Дмитрий", 3, 4.8}
        };
        auto st_lib = students;
        auto st_spread = students;
        librarySort(st_lib);
        spreadSort(st_spread);
        check(std::is_sorted(st_lib.begin(), st_lib.end()), "librarySort on Student");
        check(std::is_sorted(st_spread.begin(), st_spread.end()), "spreadSort on Student");

        spreadSort(students, [](const Student& a, const Student& b) {
            return a.gpa < b.gpa;
        });
        check(std::is_sorted(students.begin(), students.end(), [](const Student& a, const Student& b) {
            return a.gpa < b.gpa;
        }), "spreadSort on Student with custom comparator");
    }

    {
        OrthogonalGraph<std::string> g;
        check(g.empty(), "new graph is empty");
        check(g.getVertexCount() == 0 && g.getEdgeCount() == 0, "initial counts are zero");

        g.addVertex("A");
        g.addVertex("B");
        g.addVertex("C");
        g.addVertex("D");
        g.addVertex("A");
        check(!g.empty() && g.getVertexCount() == 4, "addVertex and deduplication");
        check(g.hasVertex("B") && !g.hasVertex("Z"), "hasVertex");

        g.addEdge("A", "B");
        g.addEdge("B", "C");
        g.addEdge("B", "D");
        g.addEdge("C", "D");
        check(g.getEdgeCount() == 4, "addEdge count");
        check(g.hasEdge("A", "B") && g.hasEdge("B", "A"), "undirected hasEdge symmetry");
        check(!g.hasEdge("A", "D"), "hasEdge false for non-edge");

        check(g.getVertexDegree("B") == 3, "vertex degree of B");
        check(g.getVertexDegree("A") == 1, "vertex degree of A");
        check(g.getEdgeDegree("B", "C") == 3, "edge degree of B--C");

        OrthogonalGraph<std::string> g_copy(g);
        OrthogonalGraph<std::string> g_assign;
        g_assign = g;
        check(g == g_copy && g == g_assign, "copy ctor and operator=");
        check(!(g != g_copy), "operator!=");

        OrthogonalGraph<std::string> g_smaller;
        g_smaller.addVertex("X");
        check(g_smaller < g && g > g_smaller && g_smaller <= g && g >= g_smaller, "comparison operators");

        g.removeEdge("C", "D");
        check(!g.hasEdge("C", "D") && g.getEdgeCount() == 3, "removeEdge");

        g.removeVertex("B");
        check(!g.hasVertex("B") && g.getVertexCount() == 3 && g.getEdgeCount() == 0, "removeVertex");

        checkThrows([&]() { g.addEdge("A", "MISSING"); }, "addEdge missing vertex throws");
        checkThrows([&]() { g.removeVertex("MISSING"); }, "removeVertex missing throws");
        checkThrows([&]() { g.removeEdge("A", "C"); }, "removeEdge missing throws");
        checkThrows([&]() { g.getVertexDegree("MISSING"); }, "getVertexDegree missing throws");
        checkThrows([&]() { g.getEdgeDegree("A", "C"); }, "getEdgeDegree missing throws");

        g.clear();
        check(g.empty() && g.getVertexCount() == 0 && g.getEdgeCount() == 0, "clear graph");
    }

    {
        OrthogonalGraph<int> g;
        for (int i = 1; i <= 4; ++i) g.addVertex(i);
        g.addEdge(1, 2);
        g.addEdge(1, 3);
        g.addEdge(1, 4);

        std::vector<int> fwd_v;
        for (auto it = g.begin(); it != g.end(); ++it) {
            fwd_v.push_back(*it);
        }
        auto last_it = g.end();
        --last_it;
        check(*last_it == 4 && fwd_v.size() == 4, "vertex iterator forward and --");

        const auto& cg = g;
        std::vector<int> rev_v;
        for (auto rit = cg.rbegin(); rit != cg.rend(); ++rit) {
            rev_v.push_back(*rit);
        }
        check(rev_v.front() == 4 && rev_v.back() == 1, "const reverse vertex iterator");

        std::vector<std::pair<int, int>> edges_fwd;
        for (auto eit = g.edge_begin(); eit != g.edge_end(); ++eit) {
            edges_fwd.push_back(*eit);
        }
        check(edges_fwd.size() == 3 && edges_fwd.front() == std::make_pair(1, 2) &&
                  edges_fwd.back() == std::make_pair(1, 4),
              "edge_iterator");

        std::vector<std::pair<int, int>> inc_list;
        for (auto iit = g.incident_begin(1); iit != g.incident_end(1); ++iit) {
            inc_list.push_back(*iit);
        }
        std::vector<std::pair<int, int>> rinc_list;
        for (auto riit = g.rincident_begin(1); riit != g.rincident_end(1); ++riit) {
            rinc_list.push_back(*riit);
        }
        check(inc_list.size() == 3 && rinc_list.size() == 3, "incident_edge_iterator and rincident_edge_iterator");

        std::vector<int> adj_list;
        for (auto ait = g.adj_begin(1); ait != g.adj_end(1); ++ait) {
            adj_list.push_back(*ait);
        }
        std::vector<int> radj_list;
        for (auto rait = g.radj_begin(1); rait != g.radj_end(1); ++rait) {
            radj_list.push_back(*rait);
        }
        check(adj_list.size() == 3 && radj_list.size() == 3, "adjacent_vertex_iterator and radj");

        auto e_to_del = g.edge_begin();
        g.removeEdge(e_to_del);
        check(g.getEdgeCount() == 2, "removeEdge by iterator");

        auto v_to_del = g.begin();
        g.removeVertex(v_to_del);
        check(g.getVertexCount() == 3 && g.getEdgeCount() == 0, "removeVertex by iterator");
    }

    return g_failed == 0;
}

void clearCin() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void demoSortingMenu() {
    std::cout << "\n--- Демонстрация сортировки (Вариант 9) ---\n";
    std::cout << "1. Ввести массив целых чисел вручную (Library Sort & Spreadsort)\n";
    std::cout << "2. Демонстрация сортировки объектов Student\n";
    std::cout << "Выбор: ";
    int mode = 0;
    if (!(std::cin >> mode)) {
        clearCin();
        return;
    }

    if (mode == 1) {
        std::size_t n = 0;
        std::cout << "Введите количество элементов: ";
        if (!(std::cin >> n) || n == 0) {
            clearCin();
            std::cout << "Некорректный размер.\n";
            return;
        }
        std::vector<int> src(n);
        std::cout << "Введите " << n << " целых чисел: ";
        for (std::size_t i = 0; i < n; ++i) {
            std::cin >> src[i];
        }

        auto v1 = src;
        auto v2 = src;
        librarySort(v1);
        spreadSort(v2);

        std::cout << "Library Sort: ";
        for (int x : v1) std::cout << x << " ";
        std::cout << "\nSpreadsort:   ";
        for (int x : v2) std::cout << x << " ";
        std::cout << "\n\n";
    } else if (mode == 2) {
        std::vector<Student> group = {
            {"Алексей", 2, 4.1},
            {"Мария", 1, 4.9},
            {"Илья", 2, 4.6},
            {"Елена", 1, 4.4}
        };
        auto by_default = group;
        auto by_gpa = group;
        librarySort(by_default);
        spreadSort(by_gpa, [](const Student& a, const Student& b) {
            return a.gpa < b.gpa;
        });

        std::cout << "По умолчанию (курс -> имя -> балл):\n";
        for (const auto& s : by_default) std::cout << "  " << s << "\n";

        std::cout << "Spreadsort по среднему баллу:\n";
        for (const auto& s : by_gpa) std::cout << "  " << s << "\n";
        std::cout << "\n";
    }
}

void demoGraphMenu() {
    OrthogonalGraph<std::string> g;
    g.addVertex("A");
    g.addVertex("B");
    g.addVertex("C");
    g.addEdge("A", "B");
    g.addEdge("B", "C");

    int sub = -1;
    while (sub != 0) {
        std::cout << "\n--- Граф (ортогональный список смежности) ---\n";
        std::cout << g;
        std::cout << "1. Добавить вершину\n";
        std::cout << "2. Добавить ребро\n";
        std::cout << "3. Удалить вершину\n";
        std::cout << "4. Удалить ребро\n";
        std::cout << "5. Показать степени вершины и ребра\n";
        std::cout << "6. Показать смежные вершины и инцидентные рёбра (прямой и обратный обход)\n";
        std::cout << "0. Назад в главное меню\n";
        std::cout << "Выбор: ";

        if (!(std::cin >> sub)) {
            clearCin();
            continue;
        }

        try {
            if (sub == 1) {
                std::string v;
                std::cout << "Имя вершины: ";
                std::cin >> v;
                g.addVertex(v);
            } else if (sub == 2) {
                std::string u, v;
                std::cout << "Вершины u и v: ";
                std::cin >> u >> v;
                g.addEdge(u, v);
            } else if (sub == 3) {
                std::string v;
                std::cout << "Удаляемая вершина: ";
                std::cin >> v;
                g.removeVertex(v);
            } else if (sub == 4) {
                std::string u, v;
                std::cout << "Удаляемое ребро (u v): ";
                std::cin >> u >> v;
                g.removeEdge(u, v);
            } else if (sub == 5) {
                std::string v, u1, u2;
                std::cout << "Вершина для вычисления степени: ";
                std::cin >> v;
                std::cout << "Степень вершины " << v << ": " << g.getVertexDegree(v) << "\n";
                std::cout << "Ребро (u1 u2) для вычисления степени ребра: ";
                std::cin >> u1 >> u2;
                std::cout << "Степень ребра (" << u1 << " -- " << u2 << "): " << g.getEdgeDegree(u1, u2) << "\n";
            } else if (sub == 6) {
                std::string v;
                std::cout << "Вершина: ";
                std::cin >> v;
                std::cout << "Смежные (прямо): ";
                for (auto it = g.adj_begin(v); it != g.adj_end(v); ++it) std::cout << *it << " ";
                std::cout << "\nСмежные (обратно): ";
                for (auto it = g.radj_begin(v); it != g.radj_end(v); ++it) std::cout << *it << " ";
                std::cout << "\nИнцидентные рёбра (прямо): ";
                for (auto it = g.incident_begin(v); it != g.incident_end(v); ++it) {
                    std::cout << "(" << it->first << "--" << it->second << ") ";
                }
                std::cout << "\nИнцидентные рёбра (обратно): ";
                for (auto it = g.rincident_begin(v); it != g.rincident_end(v); ++it) {
                    std::cout << "(" << it->first << "--" << it->second << ") ";
                }
                std::cout << "\n";
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << "\n";
        }
    }
}

int main() {
    std::setlocale(LC_ALL, "");

    if (!runUnitTests()) {
        std::cerr << "Некоторые unit-тесты не прошли! Проверок пройдено: "
                  << g_passed << ", ошибок: " << g_failed << "\n";
    }

    int choice = -1;
    while (choice != 0) {
        std::cout << "\n=== ЛАБОРАТОРНАЯ РАБОТА №4 (Вариант 9) ===\n";
        std::cout << "1. Сортировка (Library Sort и Spreadsort)\n";
        std::cout << "2. Граф (ортогональный список смежности)\n";
        std::cout << "3. Запустить unit-тесты\n";
        std::cout << "0. Выход\n";
        std::cout << "Выберите пункт: ";

        if (!(std::cin >> choice)) {
            clearCin();
            continue;
        }

        switch (choice) {
        case 1:
            demoSortingMenu();
            break;
        case 2:
            demoGraphMenu();
            break;
        case 3:
            if (runUnitTests()) {
                std::cout << "Все unit-тесты пройдены успешно (" << g_passed << " проверок)!\n";
            } else {
                std::cout << "Провалено тестов: " << g_failed << "\n";
            }
            break;
        case 0:
            std::cout << "Выход.\n";
            break;
        default:
            std::cout << "Неверный выбор.\n";
        }
    }

    return 0;
}

