#pragma once
#include <string>
#include <iostream>
#include <map>
#include <set>
#include <vector>

class Graph {
protected:
    bool directed, weighted;


public:
    Graph(bool dir, bool w) : directed(dir), weighted(w){}
    Graph(const Graph& g) : directed(g.directed), weighted(g.weighted) {}
    virtual ~Graph() {}

    bool getDir() const { return directed; }
    bool getW() const { return weighted; }

    virtual void addEdge(const std::string& a, const std::string& b) = 0;           //добавить ребро
    virtual void removeEdge(const std::string& a, const std::string& b) = 0;        //удалить ребро
    virtual void addVertex(const std::string& v) = 0;                               //добавить вершину
    virtual void removeVertex(const std::string& v) = 0;                            //удалить вершину
    virtual void printGraph() const = 0;                                            //вывод графа в консоль
    virtual void saveToFile(const std::string& filename) const = 0;                 //вывод графа в файл
    virtual void loadFromFile(const std::string& filename) = 0;                     //загрузить граф из файла

    //специфические конструкторы для удобства тестирования
    static Graph* makeChain(int n, bool d, bool w);                                 //цепь из n элементов
    static Graph* makeK(int n, bool d, bool w);                                     //создание полного K_n графа
    static Graph* makeStar(int n, bool d, bool w);                                  //создание звезды из n вершин
    
    //ЗАДАНИЕ 2 ВАРИАНТ 20
    virtual std::vector<std::string> getVertices() const = 0;
    virtual std::vector<std::string> getNeighbors(const std::string& v) const = 0;
    virtual std::vector<std::string> getIncoming(const std::string& v) const = 0;
};

class WeightedGraph : public Graph {
private:
    std::map<std::string, std::map<std::string, int>> adj;

public:
    WeightedGraph() : Graph(0, 1) {}
    WeightedGraph(bool dir) : Graph(dir, 1) {}
    WeightedGraph(const WeightedGraph& g) : Graph(g), adj(g.adj) {}                 //конструктор копирования

    void addEdge(const std::string& a, const std::string& b) override {
        addEdge(a, b, 1);
    }
    void addEdge(const std::string& a, const std::string& b, int w=1);
    void removeEdge(const std::string& a, const std::string& b) override;
    void addVertex(const std::string& v) override;
    void removeVertex(const std::string& v) override;
    void printGraph() const override;
    void saveToFile(const std::string& filename) const override;
    void loadFromFile(const std::string& filename) override;
    int getWeight(const std::string& a, const std::string& b) const;

    //ЗАДАНИЕ 2 ВАРИАНТ 20
    std::vector<std::string> getVertices() const override;
    std::vector<std::string> getNeighbors(const std::string& v) const override;
    std::vector<std::string> getIncoming(const std::string& v) const override;


};

class UnweightedGraph : public Graph {
private:
    std::map<std::string, std::set<std::string>> adj;

public:
    UnweightedGraph() : Graph(0, 0) {}
    UnweightedGraph(bool dir) : Graph(dir, 0) {}
    UnweightedGraph(const UnweightedGraph& g) : Graph(g), adj(g.adj) {}                 //конструктор копирования

    void addEdge(const std::string& a, const std::string& b) override;
    void removeEdge(const std::string& a, const std::string& b) override;
    void addVertex(const std::string& v) override;
    void removeVertex(const std::string& v) override;
    void printGraph() const override;
    void saveToFile(const std::string& filename) const override;
    void loadFromFile(const std::string& filename) override;

    //ЗАДАНИЕ 2 ВАРИАНТ 20
    std::vector<std::string> getVertices() const override;
    std::vector<std::string> getNeighbors(const std::string& v) const override;
    std::vector<std::string> getIncoming(const std::string& v) const override;
};