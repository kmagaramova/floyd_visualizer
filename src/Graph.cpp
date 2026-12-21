#include "Graph.h"
#include "error.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>

static std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

static std::vector<std::string> splitBySpace(const std::string& s) {
    std::vector<std::string> parts;
    std::stringstream ss(s);
    std::string item;
    while (ss >> item) parts.push_back(item);
    return parts;
}

void WeightedGraph::addEdge(const std::string& a, const std::string& b, int w) {
    if (adj.find(a) == adj.end())
        throw error("Вершины '" + a + "' не существует");
    if (adj.find(b) == adj.end())
        throw error("Вершины '" + b + "' не существует");

    if (adj[a].find(b) != adj[a].end())
        throw error("Такое ребро уже существует");

    adj[a][b] = w;
    if (!directed) adj[b][a] = w;
}

void WeightedGraph::removeEdge(const std::string& a, const std::string& b) {
    std::map<std::string, std::map<std::string, int>>::iterator itA = adj.find(a);
    if (itA == adj.end() || itA->second.find(b) == itA->second.end())
        throw error("Такого ребра не существует");

    adj[a].erase(b);
    if (!directed) adj[b].erase(a);
}

void WeightedGraph::addVertex(const std::string& v) {
    if (adj.find(v) != adj.end())
        throw error("Эта вершина уже существует");
    adj[v];
}

void WeightedGraph::removeVertex(const std::string& v) {
    if (adj.find(v) == adj.end())
        throw error("Такой вершины не существует");

    adj.erase(v);
    for (std::map<std::string, std::map<std::string, int>>::iterator it = adj.begin();
        it != adj.end(); ++it)
    {
        it->second.erase(v);
    }
}

void WeightedGraph::printGraph() const {
    std::cout << "Граф: ";
    if (directed) std::cout << "направленный, ";
    else          std::cout << "ненаправленный, ";
    std::cout << "взвешенный.\n";

    for (std::map<std::string, std::map<std::string, int>>::const_iterator it = adj.begin();
        it != adj.end(); ++it)
    {
        std::cout << "  " << it->first << " : ";
        for (std::map<std::string, int>::const_iterator nit = it->second.begin();
            nit != it->second.end(); ++nit)
        {
            std::cout << nit->first << "(" << nit->second << ") ";
        }
        std::cout << "\n";
    }
}

void WeightedGraph::saveToFile(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) throw errorFile();

    file << (directed ? 1 : 0) << " 1\n";

    for (std::map<std::string, std::map<std::string, int>>::const_iterator it = adj.begin();
        it != adj.end(); ++it)
    {
        file << it->first << " : ";
        for (std::map<std::string, int>::const_iterator nit = it->second.begin();
            nit != it->second.end(); ++nit)
        {
            file << nit->first << "(" << nit->second << ") ";
        }
        file << "\n";
    }
}

void WeightedGraph::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) throw errorFile();

    std::string header;
    if (!std::getline(file, header)) throw error("Файл пуст");
    std::stringstream hs(header);
    int d, w;
    if (!(hs >> d >> w)) throw error("Неверная первая строка");
    if (w != 1) throw error("Файл не для взвешенного графа");
    directed = (d != 0);

    adj.clear();

    std::string line;
    int ln = 1;
    while (std::getline(file, line)) {
        ln++;
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        size_t colon = line.find(':');
        if (colon == std::string::npos)
            throw error("Строка " + std::to_string(ln) + ": нет ':'");

        std::string from = trim(line.substr(0, colon));
        std::string rest = trim(line.substr(colon + 1));
        if (from.empty())
            throw error("Строка " + std::to_string(ln) + ": пустое имя вершины");

        if (adj.find(from) == adj.end()) adj[from];
        if (rest.empty()) continue;

        std::vector<std::string> parts = splitBySpace(rest);
        for (size_t i = 0; i < parts.size(); ++i) {
            const std::string& p = parts[i];

            size_t open = p.find('(');
            size_t close = p.find(')');
            std::string nb;
            int weight = 1;

            if (open == std::string::npos) {
                nb = p;
            }
            else {
                if (close == std::string::npos || close < open)
                    throw error("Строка " + std::to_string(ln) + ": плохой формат '" + p + "'");
                nb = trim(p.substr(0, open));
                std::stringstream ws(p.substr(open + 1, close - open - 1));
                if (!(ws >> weight))
                    throw error("Строка " + std::to_string(ln) + ": плохой вес");
            }

            if (nb.empty()) continue;

            if (adj.find(nb) == adj.end()) adj[nb];

            try {
                addEdge(from, nb, weight);
            }
            catch (const error&) {}
        }
    }
}

int WeightedGraph::getWeight(const std::string& a, const std::string& b) const {
    std::map<std::string, std::map<std::string, int>>::const_iterator itA = adj.find(a);
    if (itA == adj.end()) throw error("Вершины '" + a + "' не существует");

    std::map<std::string, int>::const_iterator itB = itA->second.find(b);
    if (itB == itA->second.end()) throw error("Ребра между '" + a + "' и '" + b + "' не существует");

    return itB->second;
}

//ЗАДАНИЕ 2 ВАРИАНТ 20
std::vector<std::string> WeightedGraph::getVertices() const {
    std::vector<std::string> res;
    for (std::map<std::string, std::map<std::string, int>>::const_iterator it = adj.begin();
        it != adj.end(); ++it)
        res.push_back(it->first);
    return res;
}

std::vector<std::string> WeightedGraph::getNeighbors(const std::string& v) const {
    std::map<std::string, std::map<std::string, int>>::const_iterator it = adj.find(v);
    if (it == adj.end()) throw error("Вершины '" + v + "' не существует");

    std::vector<std::string> res;
    for (std::map<std::string, int>::const_iterator nit = it->second.begin();
        nit != it->second.end(); ++nit)
        res.push_back(nit->first);
    return res;
}

std::vector<std::string> WeightedGraph::getIncoming(const std::string& v) const {
    if (adj.find(v) == adj.end())
        throw error("Вершины '" + v + "' не существует");

    std::vector<std::string> res;
    for (std::map<std::string, std::map<std::string, int>>::const_iterator it = adj.begin();
        it != adj.end(); ++it)
    {
        if (it->first == v) continue;
        if (it->second.find(v) != it->second.end())
            res.push_back(it->first);
    }
    return res;
}





void UnweightedGraph::addEdge(const std::string& a, const std::string& b) {
    if (adj.find(a) == adj.end())
        throw error("Вершины '" + a + "' не существует");
    if (adj.find(b) == adj.end())
        throw error("Вершины '" + b + "' не существует");

    if (adj[a].find(b) != adj[a].end())
        throw error("Такое ребро уже существует");

    adj[a].insert(b);
    if (!directed) adj[b].insert(a);
}

void UnweightedGraph::removeEdge(const std::string& a, const std::string& b) {
    std::map<std::string, std::set<std::string>>::iterator itA = adj.find(a);
    if (itA == adj.end() || itA->second.find(b) == itA->second.end())
        throw error("Такого ребра не существует");

    adj[a].erase(b);
    if (!directed) adj[b].erase(a);
}

void UnweightedGraph::addVertex(const std::string& v) {
    if (adj.find(v) != adj.end())
        throw error("Эта вершина уже существует");
    adj[v];
}

void UnweightedGraph::removeVertex(const std::string& v) {
    if (adj.find(v) == adj.end())
        throw error("Такой вершины не существует");

    adj.erase(v);
    for (std::map<std::string, std::set<std::string>>::iterator it = adj.begin();
        it != adj.end(); ++it)
    {
        it->second.erase(v);
    }
}

void UnweightedGraph::printGraph() const {
    std::cout << "Граф: ";
    if (directed) std::cout << "направленный, ";
    else          std::cout << "ненаправленный, ";
    std::cout << "невзвешенный.\n";

    for (std::map<std::string, std::set<std::string>>::const_iterator it = adj.begin();
        it != adj.end(); ++it)
    {
        std::cout << "  " << it->first << " : ";
        for (std::set<std::string>::const_iterator nit = it->second.begin();
            nit != it->second.end(); ++nit)
        {
            std::cout << *nit << " ";
        }
        std::cout << "\n";
    }
}

void UnweightedGraph::saveToFile(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) throw errorFile();

    file << (directed ? 1 : 0) << " 0\n";

    for (std::map<std::string, std::set<std::string>>::const_iterator it = adj.begin();
        it != adj.end(); ++it)
    {
        file << it->first << " : ";
        for (std::set<std::string>::const_iterator nit = it->second.begin();
            nit != it->second.end(); ++nit)
        {
            file << *nit << " ";
        }
        file << "\n";
    }
}

void UnweightedGraph::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) throw errorFile();

    std::string header;
    if (!std::getline(file, header)) throw error("Файл пуст");
    std::stringstream hs(header);
    int d, w;
    if (!(hs >> d >> w)) throw error("Неверная первая строка");
    if (w != 0) throw error("Файл не для невзвешенного графа");
    directed = (d != 0);

    adj.clear();

    std::string line;
    int ln = 1;
    while (std::getline(file, line)) {
        ln++;
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        size_t colon = line.find(':');
        if (colon == std::string::npos)
            throw error("Строка " + std::to_string(ln) + ": нет ':'");

        std::string from = trim(line.substr(0, colon));
        std::string rest = trim(line.substr(colon + 1));
        if (from.empty())
            throw error("Строка " + std::to_string(ln) + ": пустое имя вершины");

        if (adj.find(from) == adj.end()) adj[from];
        if (rest.empty()) continue;

        std::vector<std::string> parts = splitBySpace(rest);
        for (size_t i = 0; i < parts.size(); ++i) {
            const std::string& nb = parts[i];
            if (nb.empty()) continue;

            if (adj.find(nb) == adj.end()) adj[nb];

            try {
                addEdge(from, nb);
            }
            catch (const error&) {}
        }
    }
}



static std::string letter(int i) {
    std::string res;
    while (true) {
        res = char('A' + i % 26) + res;
        i = i / 26 - 1;
        if (i < 0) break;
    }
    return res;
}

Graph* Graph::makeChain(int n, bool d, bool w) {
    if (n < 1) throw error("makeChain: n >= 1");

    Graph* g = w ? (Graph*)new WeightedGraph(d)
        : (Graph*)new UnweightedGraph(d);

    for (int i = 0; i < n; ++i)
        g->addVertex(letter(i));

    for (int i = 0; i + 1 < n; ++i) {
        WeightedGraph* wg = dynamic_cast<WeightedGraph*>(g);
        if (wg) wg->addEdge(letter(i), letter(i + 1), 1);
        else    g->addEdge(letter(i), letter(i + 1));
    }
    return g;
}

Graph* Graph::makeStar(int n, bool d, bool w) {
    if (n < 1) throw error("makeStar: n >= 1");

    Graph* g = w ? (Graph*)new WeightedGraph(d)
        : (Graph*)new UnweightedGraph(d);

    g->addVertex("C");
    for (int i = 0; i < n; ++i) {
        std::string v = "V" + std::to_string(i + 1);
        g->addVertex(v);
        WeightedGraph* wg = dynamic_cast<WeightedGraph*>(g);
        if (wg) wg->addEdge("C", v, 1);
        else    g->addEdge("C", v);
    }
    return g;
}

Graph* Graph::makeK(int n, bool d, bool w) {
    if (n < 1) throw error("makeK: n >= 1");

    Graph* g = w ? (Graph*)new WeightedGraph(d)
        : (Graph*)new UnweightedGraph(d);

    for (int i = 0; i < n; ++i)
        g->addVertex(letter(i));

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            if (!d && i > j) continue;

            WeightedGraph* wg = dynamic_cast<WeightedGraph*>(g);
            if (wg) wg->addEdge(letter(i), letter(j), 1);
            else    g->addEdge(letter(i), letter(j));
        }
    }
    return g;
}


//ЗАДАНИЕ 2 ВАРИАНТ 20
std::vector<std::string> UnweightedGraph::getVertices() const {
    std::vector<std::string> res;
    for (std::map<std::string, std::set<std::string>>::const_iterator it = adj.begin();
        it != adj.end(); ++it)
        res.push_back(it->first);
    return res;
}

std::vector<std::string> UnweightedGraph::getNeighbors(const std::string& v) const {
    std::map<std::string, std::set<std::string>>::const_iterator it = adj.find(v);
    if (it == adj.end()) throw error("Вершины '" + v + "' не существует");

    std::vector<std::string> res;
    for (std::set<std::string>::const_iterator nit = it->second.begin();
        nit != it->second.end(); ++nit)
        res.push_back(*nit);
    return res;
}

std::vector<std::string> UnweightedGraph::getIncoming(const std::string& v) const {
    if (adj.find(v) == adj.end())
        throw error("Вершины '" + v + "' не существует");

    std::vector<std::string> res;
    for (std::map<std::string, std::set<std::string>>::const_iterator it = adj.begin();
        it != adj.end(); ++it)
    {
        if (it->first == v) continue;
        if (it->second.find(v) != it->second.end())
            res.push_back(it->first);
    }
    return res;
}