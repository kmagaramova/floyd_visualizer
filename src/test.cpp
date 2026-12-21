#include "test.h"
#include "Graph.h"
#include "error.h"

#include <iostream>
#include <string>

static void header(const std::string& title) {
    std::cout << "\n===== " << title << " =====\n";
}

static void ok(const std::string& msg) {
    std::cout << "  Работает: " << msg << "\n";
}

static void expectError(const std::string& msg) {
    std::cout << "  Работает, как надо, появилась ошибка: " << msg << "\n";
}

static void testUnweighted() {
    header("UnweightedGraph: конструкторы, добавление, удаление");

    UnweightedGraph g;
    ok("создан невзвешенный неориентированный (по умолчанию)");

    g.addVertex("A");
    g.addVertex("B");
    g.addVertex("C");
    g.addVertex("D");
    ok("добавлены A, B, C, D");

    try { g.addVertex("A"); }
    catch (const error& e) { expectError(e.msg); }

    g.addEdge("A", "B");
    g.addEdge("B", "C");
    g.addEdge("C", "A");
    g.addEdge("A", "A");
    ok("добавлены A-B, B-C, C-A, петля A-A");

    try { g.addEdge("A", "B"); }
    catch (const error& e) { expectError(e.msg); }

    try { g.addEdge("A", "Z"); }
    catch (const error& e) { expectError(e.msg); }

    g.printGraph();

    UnweightedGraph copy(g);
    ok("создана копия через конструктор копирования");

    copy.addVertex("E");
    copy.addEdge("D", "E");
    std::cout << "\n-- оригинал (без E):\n";
    g.printGraph();
    std::cout << "-- копия (с E):\n";
    copy.printGraph();

    g.removeEdge("B", "C");
    ok("удалено ребро B-C");
    try { g.removeEdge("B", "C"); }
    catch (const error& e) { expectError(e.msg); }

    g.removeVertex("A");
    ok("удалена вершина A (и все её рёбра)");
    try { g.removeVertex("A"); }
    catch (const error& e) { expectError(e.msg); }

    std::cout << "\n-- после удалений:\n";
    g.printGraph();
}

static void testWeighted() {
    header("WeightedGraph: конструкторы, добавление, удаление");

    WeightedGraph g(true);
    ok("создан взвешенный ориентированный");

    g.addVertex("X");
    g.addVertex("Y");
    g.addVertex("Z");
    ok("добавлены X, Y, Z");

    g.addEdge("X", "Y", 5);
    g.addEdge("Y", "Z", 3);
    g.addEdge("Z", "X", 7);
    g.addEdge("X", "X", 1);
    ok("добавлены X->Y(5), Y->Z(3), Z->X(7), петля X->X(1)");

    try { g.addEdge("X", "Y", 9); }
    catch (const error& e) { expectError(e.msg); }

    try { g.addEdge("X", "W", 2); }
    catch (const error& e) { expectError(e.msg); }

    try { g.addEdge("X", "Y", -3); }
    catch (const error& e) { expectError(e.msg); }

    g.printGraph();

    WeightedGraph copy(g);
    ok("создана копия");

    copy.addEdge("Y", "X", 99);
    std::cout << "\n-- оригинал:\n";
    g.printGraph();
    std::cout << "-- копия (с Y->X(99)):\n";
    copy.printGraph();

    g.removeEdge("X", "Y");
    ok("удалено X->Y");
    g.removeVertex("Z");
    ok("удалена вершина Z");

    std::cout << "\n-- после удалений:\n";
    g.printGraph();
}

static void testSpecials() {
    header("Специфические конструкторы (makeChain / makeStar / makeK)");

    Graph* chain = Graph::makeChain(5, false, false);
    std::cout << "\n-- makeChain(5) неориентированный невзвешенный:\n";
    chain->printGraph();
    delete chain;

    Graph* star = Graph::makeStar(4, true, true);
    std::cout << "\n-- makeStar(4) ориентированный взвешенный:\n";
    star->printGraph();
    delete star;

    Graph* k = Graph::makeK(4, false, false);
    std::cout << "\n-- makeK(4) неориентированный невзвешенный:\n";
    k->printGraph();
    delete k;

    ok("все специфические конструкторы отработали");
}

static void testFiles() {
    header("Сохранение и загрузка через файл");

    UnweightedGraph g(false);
    g.addVertex("A");
    g.addVertex("B");
    g.addVertex("C");
    g.addVertex("X");
    g.addEdge("A", "B");
    g.addEdge("B", "C");
    g.addEdge("A", "A");

    g.saveToFile("_test_save.txt");
    ok("сохранён в _test_save.txt");

    UnweightedGraph loaded(false);
    loaded.loadFromFile("_test_save.txt");
    ok("загружен из _test_save.txt");

    std::cout << "\n-- загруженный граф:\n";
    loaded.printGraph();
}


void testAll() {
    testUnweighted();
    testWeighted();
    testSpecials();
    testFiles();
}