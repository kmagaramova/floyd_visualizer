#include "Graph.h"
#include "error.h"
#include "test.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <clocale>
#include <vector>
#include <set>
#include <map>
#include <queue>
#include <limits>

bool static CheckWInFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) throw errorFile();

    std::string header;
    if (!std::getline(file, header)) throw error("Файл пуст");
    std::stringstream hs(header);
    int d, w;
    if (!(hs >> d >> w)) throw error("Неверный заголовок файла");

    return w;
};

//ЗАДАНИЕ 2 ВАРИАНТ 20
std::vector<std::string> notAdjacent(Graph* g, const std::string& v) {
    std::vector<std::string> all = g->getVertices();

    std::vector<std::string> out = g->getNeighbors(v);
    std::vector<std::string> in = g->getIncoming(v);

    std::set<std::string> related;
    related.insert(out.begin(), out.end());
    related.insert(in.begin(), in.end());

    std::vector<std::string> result;
    for (size_t i = 0; i < all.size(); ++i) {
        if (all[i] == v) continue;
        if (related.find(all[i]) != related.end()) continue;
        result.push_back(all[i]);
    }
    return result;
}

//ЗАДАНИЕ 3 ВАРИАНТ 10
std::vector<std::string> getVerticesWithLowerInDegree(Graph* g, const std::string& v) {
    auto inDegWithLoop = [g](const std::string& w) -> size_t {
        size_t indeg = g->getIncoming(w).size();
        std::vector<std::string> nb = g->getNeighbors(w);
        for (const std::string& u : nb)
            if (u == w) { indeg++; break; }
        return indeg;
        };

    size_t n = inDegWithLoop(v);

    std::vector<std::string> all = g->getVertices();
    std::vector<std::string> result;
    for (const std::string& w : all) {
        if (inDegWithLoop(w) < n) result.push_back(w);
    }
    return result;
}
//  ЗАДАНИЕ 4 ВАРИАНТ 13
Graph* buildGraphWithoutEdgesToPendantVertices(Graph* g) {
    Graph* copy;
    WeightedGraph* wg = dynamic_cast<WeightedGraph*>(g);
    if (wg) copy = new WeightedGraph(*wg);
    else    copy = new UnweightedGraph(*dynamic_cast<UnweightedGraph*>(g));

    std::vector<std::string> all = copy->getVertices();
    std::vector<std::string> pendant;
    for (const std::string& v : all) {
        std::vector<std::string> nb = copy->getNeighbors(v);
        size_t out = 0;
        for (const std::string& u : nb)
            if (u != v) out++;

        size_t deg;
        if (copy->getDir())
            deg = out + copy->getIncoming(v).size();
        else
            deg = out;

        if (deg == 1) pendant.push_back(v);
    }

    for (const std::string& v : pendant) {
        std::vector<std::string> nb = copy->getNeighbors(v);
        for (const std::string& u : nb) {
            try { copy->removeEdge(v, u); }
            catch (...) {}
        }
        if (copy->getDir()) {
            std::vector<std::string> inc = copy->getIncoming(v);
            for (const std::string& u : inc) {
                try { copy->removeEdge(u, v); }
                catch (...) {}
            }
        }
    }

    return copy;
}

//ОБХОДЫ ОБЫЧНЫЕ
void dfs_recursive(Graph* g, const std::string& v, std::set<std::string>& visited) {
    visited.insert(v);
    std::cout << v << " ";

    std::vector<std::string> neighbors = g->getNeighbors(v);

    for (const std::string& u : neighbors) {
        if (visited.find(u) == visited.end()) {
            dfs_recursive(g, u, visited);
        }
    }
}

void dfs_print(Graph* g) {
    std::set<std::string> visited;
    std::vector<std::string> all = g->getVertices();

    std::cout << "DFS: ";
    for (const std::string& v : all) {
        if (visited.find(v) == visited.end()) {
            dfs_recursive(g, v, visited);
        }
    }
    std::cout << "\n";
}
void bfs_print(Graph* g, const std::string& start) {
    std::set<std::string> visited;
    std::queue<std::string> q;

    visited.insert(start);
    q.push(start);

    std::cout << "BFS: ";

    while (!q.empty()) {
        std::string u = q.front();
        q.pop();

        std::cout << u << " ";

        std::vector<std::string> neighbors = g->getNeighbors(u);
        for (const std::string& w : neighbors) {
            if (visited.find(w) == visited.end()) {
                visited.insert(w);
                q.push(w);
            }
        }
    }
    std::cout << "\n";
}
//ЗАДАНИЕ 5 ВАРИАНТ 13
void dfsRecursive(Graph* g, const std::string& v, std::set<std::string>& visited, std::vector<std::string>& order, bool reverse)
{
    visited.insert(v);
    std::vector<std::string> neighbors = reverse ? g->getIncoming(v) : g->getNeighbors(v);
    for (const std::string& u : neighbors) {
        if (visited.find(u) == visited.end()) {
            dfsRecursive(g, u, visited, order, reverse);
        }
    }
    order.push_back(v);
}

std::vector<std::string> dfsAll(Graph* g, bool reverse = false) {
    std::vector<std::string> all = g->getVertices();
    std::set<std::string> visited;
    std::vector<std::string> order;

    for (const std::string& v : all) {
        if (visited.find(v) == visited.end()) {
            dfsRecursive(g, v, visited, order, reverse);
        }
    }
    return order;
}

int countSCC(Graph* g) {
    std::vector<std::string> order = dfsAll(g, false);
    std::set<std::string> visited;
    int k = 0;

    for (int i = (int)order.size() - 1; i >= 0; --i) {
        if (visited.find(order[i]) == visited.end()) {
            k++;
            std::vector<std::string> dummy;
            dfsRecursive(g, order[i], visited, dummy, true);
        }
    }
    return k;
}
//ЗАДАНИЕ 6 ВАРИАНТ 30
std::map<std::string, int> bfs(Graph* g, const std::string& start) {
    std::map<std::string, int> dist;
    std::queue<std::string> q;

    dist[start] = 0;
    q.push(start);

    while (!q.empty()) {
        std::string u = q.front();
        q.pop();

        std::vector<std::string> neighbors = g->getNeighbors(u);
        for (const std::string& w : neighbors) {
            if (dist.find(w) == dist.end()) {
                dist[w] = dist[u] + 1;
                q.push(w);
            }
        }
    }
    return dist;
}

void comparePaths(Graph* g, const std::string& u1, const std::string& u2, const std::string& v) {
    std::map<std::string, int> d1 = bfs(g, u1);
    std::map<std::string, int> d2 = bfs(g, u2);
    bool reach1 = d1.find(v) != d1.end();
    bool reach2 = d2.find(v) != d2.end();
    if (!reach1 && !reach2) {
        std::cout << "Вершина '" << v << "' недостижима ни из '" << u1 << "', ни из '" << u2 << "'.\n";
        return;
    }
    if (!reach1) {
        std::cout << "Вершина '" << v << "' недостижима из '" << u1 << "'.\n";
        std::cout << "Кратчайший путь из '" << u2 << "': " << d2[v] << " дуг.\n";
        return;
    }
    if (!reach2) {
        std::cout << "Вершина '" << v << "' недостижима из '" << u2 << "'.\n";
        std::cout << "Кратчайший путь из '" << u1 << "': " << d1[v] << " дуг.\n";
        return;
    }
    int len1 = d1[v];
    int len2 = d2[v];
    std::cout << "Путь из '" << u1 << "' до '" << v << "': " << len1 << " дуг.\n";
    std::cout << "Путь из '" << u2 << "' до '" << v << "': " << len2 << " дуг.\n";
    if (len1 < len2) {
        std::cout << "Короче путь из '" << u1 << "'.\n";
    }
    else if (len2 < len1) {
        std::cout << "Короче путь из '" << u2 << "'.\n";
    }
    else {
        std::cout << "Пути одинаковой длины.\n";
    }
}

//ЗАДАНИЕ 7 ПРИМА
int primMST(Graph* g) {
    if (g->getDir()) {
        std::cerr << "Алгоритм Прима требует неориентированный граф!\n";
        return -1;
    }

    WeightedGraph* wg = dynamic_cast<WeightedGraph*>(g);
    if (!wg) {
        std::cerr << "Граф должен быть взвешенным!\n";
        return -1;
    }

    std::vector<std::string> all = g->getVertices();
    if (all.empty()) return 0;

    std::set<std::string> visited;
    visited.insert(all[0]);

    int totalWeight = 0;

    std::cout << "Построение каркаса минимального веса (алгоритм Прима):\n";

    for (size_t step = 0; step < all.size() - 1; ++step) {
        int minWeight = -1;
        std::string fromVertex = "";
        std::string toVertex = "";

        for (const std::string& u : visited) {
            std::vector<std::string> neighbors = wg->getNeighbors(u);

            for (const std::string& v : neighbors) {
                if (visited.find(v) == visited.end()) {
                    int w = wg->getWeight(u, v);

                    if (minWeight == -1 || w < minWeight) {
                        minWeight = w;
                        fromVertex = u;
                        toVertex = v;
                    }
                }
            }
        }

        if (minWeight == -1) {
            std::cout << "\nГраф несвязный, каркас построить невозможно.\n";
            return -1;
        }

        visited.insert(toVertex);
        totalWeight += minWeight;

        std::cout << "  " << fromVertex << " - " << toVertex
            << "  (вес: " << minWeight << ")\n";
    }

    return totalWeight;
}

//ЗАДАНИЕ 8 ВАРИАНТ 14 Вывести кратчайшие пути из вершины u во все остальные вершины.
void dijkstra(Graph* g, const std::string& start) {
    WeightedGraph* wg = dynamic_cast<WeightedGraph*>(g);
    if (!wg) {
        std::cout << "Ошибка: алгоритм Дейкстры требует взвешенный граф!\n";
        return;
    }
    const int INF = std::numeric_limits<int>::max();

    std::map<std::string, int> dist;
    std::map<std::string, std::string> pred;
    std::set<std::string> visited;

    std::vector<std::string> all = g->getVertices();

    for (const std::string& v : all) {
        dist[v] = INF;
        pred[v] = "";
    }
    dist[start] = 0;

    for (size_t i = 0; i < all.size(); ++i) {
        std::string u = "";
        int minDist = INF;
        for (const std::string& v : all) {
            if (visited.find(v) == visited.end() && dist[v] < minDist) {
                minDist = dist[v];
                u = v;
            }
        }

        if (u == "" || dist[u] == INF) break;

        visited.insert(u);

        std::vector<std::string> neighbors = wg->getNeighbors(u);
        for (const std::string& v : neighbors) {
            if (visited.find(v) == visited.end()) {
                int weight = wg->getWeight(u, v);

                if (dist[u] != INF && dist[u] + weight < dist[v]) {
                    dist[v] = dist[u] + weight;
                    pred[v] = u;
                }
            }
        }
    }

    std::cout << "\nКратчайшие пути из вершины '" << start << "':\n";
    for (const std::string& v : all) {
        if (v == start) continue;

        if (dist[v] == INF) {
            std::cout << "  -> " << v << ": пути нет\n";
        }
        else {
            std::cout << "  -> " << v << " (длина " << dist[v] << "): ";

            std::vector<std::string> path;
            std::string cur = v;
            while (cur != "") {
                path.push_back(cur);
                cur = pred[cur];
            }

            for (int i = (int)path.size() - 1; i >= 0; --i) {
                std::cout << path[i];
                if (i > 0) std::cout << " -> ";
            }
            std::cout << "\n";
        }
    }
}


//ЗАДАНИЕ 9 ВАРИАНТ 1 Определить, существует ли путь длиной не более L между двумя заданными вершинами графа.
void checkPathBellmanFord(Graph* g, const std::string& start, const std::string& finish, int L) {
    WeightedGraph* wg = dynamic_cast<WeightedGraph*>(g);
    if (!wg) {
        std::cout << "Ошибка: алгоритм требует взвешенный граф!\n";
        return;
    }
    const int INF = std::numeric_limits<int>::max();
    std::vector<std::string> all = g->getVertices();
    std::map<std::string, int> dist;
    std::vector<std::pair<std::string, std::string>> edges;
    for (const std::string& u : all) {
        for (const std::string& v : wg->getNeighbors(u)) {
            if (!g->getDir() && u > v) continue;
            edges.push_back(std::make_pair(u, v));
        }
    }

    for (const std::string& v : all) {
        dist[v] = INF;
    }
    dist[start] = 0;

    for (size_t i = 0; i < all.size() - 1; ++i) {
        bool updated = false;

        for (size_t j = 0; j < edges.size(); ++j) {
            std::string u = edges[j].first;
            std::string v = edges[j].second;
            int weight = wg->getWeight(u, v);
            if (!g->getDir() && weight < 0) throw error("В неорграфе отрицательное ребро создает отрицательный цикл!");

            if (dist[u] != INF && dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                updated = true;
            }

            if (!g->getDir()) {
                if (dist[v] != INF && dist[v] + weight < dist[u]) {
                    dist[u] = dist[v] + weight;
                    updated = true;
                }
            }
        }
        if (!updated) break;
    }
    if (dist[finish] == INF) {
        std::cout << "Пути между '" << start << "' и '" << finish << "' не существует.\n";
    }
    else if (dist[finish] <= L) {
        std::cout << "Да, путь существует. Кратчайшая длина: " << dist[finish]
            << " (не более " << L << ").\n";
    }
    else {
        std::cout << "Нет, пути длиной не более " << L << " не существует. "
            << "Кратчайший путь: " << dist[finish] << ".\n";
    }
}


//ЗАДАНИЕ 10 ВАРИАНТ 18 Вывести цикл отрицательного веса, если он есть.
bool floydNegativeCycle(Graph* g, std::vector<std::string>& cycleOut) {
    WeightedGraph* wg = dynamic_cast<WeightedGraph*>(g);
    if (!wg) {
        std::cout << "Ошибка: алгоритм требует взвешенный граф!\n";
        return false;
    }

    const int INF = std::numeric_limits<int>::max();

    std::vector<std::string> V = g->getVertices();
    if (V.empty()) return false;
    std::map<std::string, std::map<std::string, int>> dist;
    std::map<std::string, std::map<std::string, std::string>> next;

    for (const std::string& a : V) {
        for (const std::string& b : V) {
            dist[a][b] = INF;
            next[a][b] = "";
        }
        dist[a][a] = 0;
        next[a][a] = a;
    }

    for (const std::string& a : V) {
        for (const std::string& b : wg->getNeighbors(a)) {
            int w = wg->getWeight(a, b);
            if (w < dist[a][b]) {
                dist[a][b] = w;
                next[a][b] = b;
            }
            if (!wg->getDir() && w < dist[b][a]) {
                dist[b][a] = w;
                next[b][a] = a;
            }
        }
    }
    for (const std::string& k : V) {
        for (const std::string& i : V) {
            if (dist[i][k] == INF) continue;
            for (const std::string& j : V) {
                if (dist[k][j] == INF) continue;
                int cand = dist[i][k] + dist[k][j];
                if (cand < dist[i][j]) {
                    dist[i][j] = cand;
                    next[i][j] = next[i][k];
                }
            }
        }
    }
    std::string start = "";
    for (const std::string& v : V) {
        if (dist[v][v] < 0) { start = v; break; }
    }
    if (start.empty()) return false;
    cycleOut.clear();
    std::string cur = start;
    size_t limit = V.size() + 1;
    do {
        cycleOut.push_back(cur);
        cur = next[cur][start];
        if (cur.empty()) return false;
    } while (cur != start && cycleOut.size() <= limit);

    if (cur != start) return false;

    cycleOut.push_back(start);
    return true;
}
void printNegativeCycle(Graph* g) {
    std::vector<std::string> cyc;
    if (!floydNegativeCycle(g, cyc)) {
        std::cout << "Цикла отрицательного веса нет.\n";
        return;
    }
    std::cout << "Найден цикл отрицательного веса:\n  ";
    for (size_t i = 0; i < cyc.size(); ++i) {
        std::cout << cyc[i];
        if (i + 1 < cyc.size()) std::cout << " - ";
    }
    std::cout << "\n";
}
// ЗАДАНИЕ 11
int edmondsKarpMaxFlow(Graph* g) {
    WeightedGraph* wg = dynamic_cast<WeightedGraph*>(g);
    if (!wg) {
        std::cout << "Ошибка: алгоритм поиска максимального потока требует взвешенный граф!\n";
        return -1;
    }
    if (!wg->getDir()) {
        std::cout << "Ошибка: алгоритм поиска максимального потока требует ориентированный граф!\n";
        return -1;
    }

    std::vector<std::string> vertices = g->getVertices();
    if (vertices.empty()) return 0;

    std::string source = "", sink = "";
    int sourceCandidates = 0, sinkCandidates = 0;

    for (const std::string& v : vertices) {
        size_t inDeg = g->getIncoming(v).size();
        size_t outDeg = g->getNeighbors(v).size();

        if (inDeg == 0) {
            source = v;
            sourceCandidates++;
        }
        if (outDeg == 0) {
            sink = v;
            sinkCandidates++;
        }
    }

    if (sourceCandidates != 1 || sinkCandidates != 1) {
        std::cout << "Не удалось однозначно определить исток и сток.\n";
        std::cout << "Введите вершину-исток вручную: ";
        std::cin >> source;
        std::cout << "Введите вершину-сток вручную: ";
        std::cin >> sink;
    }
    else {
        std::cout << "\nИсток = '" << source << "', Сток = '" << sink << "'.\n";
    }

    bool hasSource = false, hasSink = false;
    for (const std::string& v : vertices) {
        if (v == source) hasSource = true;
        if (v == sink) hasSink = true;
    }
    if (!hasSource || !hasSink) {
        std::cout << "Ошибка: вершина исток ('" << source << "') или сток ('" << sink << "') не найдена в графе.\n";
        return -1;
    }

    std::map<std::string, std::map<std::string, int>> residual;
    for (const std::string& u : vertices) {
        for (const std::string& v : wg->getNeighbors(u)) {
            residual[u][v] = wg->getWeight(u, v);
            if (residual[v].find(u) == residual[v].end()) {
                residual[v][u] = 0;
            }
        }
    }

    int maxFlow = 0;

    while (true) {
        std::map<std::string, std::string> parent;
        std::map<std::string, int> pathFlow;
        std::queue<std::string> q;

        q.push(source);
        pathFlow[source] = std::numeric_limits<int>::max();
        bool foundPath = false;

        while (!q.empty()) {
            std::string u = q.front();
            q.pop();

            if (u == sink) {
                foundPath = true;
                break;
            }

            for (const auto& edge : residual[u]) {
                std::string v = edge.first;
                int capacity = edge.second;

                if (capacity > 0 && parent.find(v) == parent.end()) {
                    parent[v] = u;
                    pathFlow[v] = std::min(pathFlow[u], capacity);
                    q.push(v);
                }
            }
        }


        if (!foundPath) break;

        int push = pathFlow[sink];
        maxFlow += push;

        std::string curr = sink;
        while (curr != source) {
            std::string p = parent[curr];
            residual[p][curr] -= push;
            residual[curr][p] += push;
            curr = p;
        }

    }
    std::cout << "Максимальный поток из '" << source << "' в '" << sink << "' равен: " << maxFlow << "\n";

    std::cout << "Загрузка рёбер потоком:\n";
    bool hasFlow = false;
    for (const std::string& u : vertices) {
        for (const std::string& v : wg->getNeighbors(u)) {
            int originalCap = wg->getWeight(u, v);
            int residualCap = residual[u][v];
            int flow = originalCap - residualCap;
            if (flow > 0) {
                std::cout << "  " << u << " -> " << v << ": поток " << flow << " / " << originalCap << "\n";
                hasFlow = true;
            }
        }
    }

    if (!hasFlow) {
        std::cout << "  Путь от истока к стоку отсутствует (поток = 0).\n";
    }

    return maxFlow;
}