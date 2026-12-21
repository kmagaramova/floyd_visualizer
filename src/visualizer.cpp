#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <cmath>
#include <limits>
#include <algorithm>
#include <cstdio>
#include <tuple>
#include <set>

#include <windows.h>
#include <commdlg.h>

#include "Graph.h"
#include "error.h"

//ТЕМА
void SetupLilacTheme() {
    ImGui::StyleColorsLight();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabRounding = 4.0f;

    ImVec4* colors = style.Colors;
    ImVec4 lilac = ImVec4(0.55f, 0.35f, 0.75f, 1.00f);
    ImVec4 lilacHover = ImVec4(0.65f, 0.45f, 0.85f, 1.00f);
    ImVec4 lilacActive = ImVec4(0.45f, 0.25f, 0.65f, 1.00f);

    colors[ImGuiCol_Text] = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.96f, 0.95f, 0.98f, 1.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.90f, 0.88f, 0.95f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.85f, 0.80f, 0.92f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.80f, 0.75f, 0.90f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.85f, 0.80f, 0.90f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = lilac;
    colors[ImGuiCol_Button] = lilac;
    colors[ImGuiCol_ButtonHovered] = lilacHover;
    colors[ImGuiCol_ButtonActive] = lilacActive;
    colors[ImGuiCol_Header] = lilac;
    colors[ImGuiCol_HeaderHovered] = lilacHover;
    colors[ImGuiCol_HeaderActive] = lilacActive;
    colors[ImGuiCol_SliderGrab] = lilac;
    colors[ImGuiCol_SliderGrabActive] = lilacActive;

    style.FramePadding = ImVec2(8, 6);
    style.ItemSpacing = ImVec2(10, 8);
    style.WindowPadding = ImVec2(12, 12);
}

//ДИАЛОГ ФАЙЛА
std::string OpenFileDialog() {
    OPENFILENAMEA ofn;
    char szFile[260] = { 0 };
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "Text Files\0*.txt\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    if (GetOpenFileNameA(&ofn) == TRUE) return std::string(ofn.lpstrFile);
    return "";
}

//РАСКЛАДКА ВЕРШИН
std::map<std::string, ImVec2> layoutNodes(const std::vector<std::string>& V, float cx, float cy, float R) {
    std::map<std::string, ImVec2> pos;
    int n = (int)V.size();
    if (n == 0) return pos;
    for (int i = 0; i < n; ++i) {
        float angle = 2.f * 3.14159265f * i / n - 3.14159265f / 2.f;
        pos[V[i]] = ImVec2(cx + R * cosf(angle), cy + R * sinf(angle));
    }
    return pos;
}

//СТРЕЛКА
void drawArrow(ImDrawList* dl, ImVec2 from, ImVec2 to, float nodeRadius, ImU32 color, float thickness, bool twoHeads = false) {
    ImVec2 dir(to.x - from.x, to.y - from.y);
    float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
    if (len < 1e-3f) return;
    dir.x /= len; dir.y /= len;

    ImVec2 start(from.x + dir.x * nodeRadius, from.y + dir.y * nodeRadius);
    ImVec2 end(to.x - dir.x * (nodeRadius + 6.f), to.y - dir.y * (nodeRadius + 6.f));

    dl->AddLine(start, end, color, thickness);

    ImVec2 perp(-dir.y, dir.x);
    float headSize = 6.0f;
    ImVec2 p1 = end;
    ImVec2 p2(end.x - dir.x * (headSize * 1.5f) + perp.x * headSize, end.y - dir.y * (headSize * 1.5f) + perp.y * headSize);
    ImVec2 p3(end.x - dir.x * (headSize * 1.5f) - perp.x * headSize, end.y - dir.y * (headSize * 1.5f) - perp.y * headSize);
    dl->AddTriangleFilled(p1, p2, p3, color);

    if (twoHeads) {
        ImVec2 q1 = start;
        ImVec2 q2(start.x + dir.x * (headSize * 1.5f) + perp.x * headSize, start.y + dir.y * (headSize * 1.5f) + perp.y * headSize);
        ImVec2 q3(start.x + dir.x * (headSize * 1.5f) - perp.x * headSize, start.y + dir.y * (headSize * 1.5f) - perp.y * headSize);
        dl->AddTriangleFilled(q1, q2, q3, color);
    }
}

//ВИЗУАЛИЗАТОР
struct FloydVisualizer {
    WeightedGraph* graph = nullptr;
    std::vector<std::string> V;
    std::map<std::string, ImVec2> nodePos;

    float zoom = 1.0f;
    ImVec2 panOffset = ImVec2(0, 0);

    const int INF = 1000000;
    std::map<std::string, std::map<std::string, int>> dist;
    std::map<std::string, std::map<std::string, std::string>> next;

    int phase_k = -1;
    bool running = false;
    bool done = false;
    float speed = 1.0f;

    std::vector<std::string> negCycle;
    bool hasCycle = false;
    std::map<std::string, std::map<std::string, bool>> changedThisStep;

    std::string stepDescription = "Нажмите «Шаг» или «Пуск», чтобы начать.";

    std::string fmt(int val) {
        if (val >= INF) return "inf";
        return std::to_string(val);
    }

    void setup(WeightedGraph* g) {
        graph = g;
        reloadGraph();
    }

    void reloadGraph() {
        V = graph->getVertices();
        nodePos = layoutNodes(V, 0, 0, 180.f);
        zoom = 1.0f;
        panOffset = ImVec2(0, 0);
        reset();
    }

    void reset() {
        dist.clear();
        next.clear();
        for (auto& a : V) {
            for (auto& b : V) { dist[a][b] = INF; next[a][b] = ""; }
            dist[a][a] = 0;
            next[a][a] = a;
        }
        for (auto& a : V) {
            for (auto& b : graph->getNeighbors(a)) {
                int w = graph->getWeight(a, b);
                if (w < dist[a][b]) {
                    dist[a][b] = w;
                    next[a][b] = b;
                }
            }
        }
        phase_k = -1;
        done = false;
        hasCycle = false;
        negCycle.clear();
        changedThisStep.clear();
        stepDescription = "Инициализация. Матрица заполнена весами прямых рёбер.";
    }

    void step() {
        changedThisStep.clear();

        if (done || phase_k >= (int)V.size()) {
            done = true;
            running = false;
            return;
        }

        phase_k++;

        if (phase_k >= (int)V.size()) {
            done = true;
            running = false;

            for (auto& v : V) {
                if (dist[v][v] < 0) {
                    hasCycle = true;
                    std::string cur = v;
                    size_t limit = V.size() + 2;
                    do {
                        negCycle.push_back(cur);
                        cur = next[cur][v];
                        if (cur.empty() || negCycle.size() > limit) break;
                    } while (cur != v);
                    if (!negCycle.empty() && negCycle.back() != v) negCycle.push_back(v);
                    break;
                }
            }

            if (hasCycle) stepDescription = "Алгоритм завершён.\nНайден отрицательный цикл!";
            else stepDescription = "Алгоритм завершён.\nОтрицательных циклов не найдено.";
            return;
        }

        std::string k = V[phase_k];
        stepDescription = "Шаг " + std::to_string(phase_k + 1) + " из " + std::to_string(V.size()) + ".\n";
        stepDescription += "Посредник k = " + k + ".\n\n";

        bool improvedAny = false;
        int updateCount = 0;

        for (auto& i : V) {
            for (auto& j : V) {
                if (dist[i][k] == INF || dist[k][j] == INF) continue;

                int ik = dist[i][k];
                int kj = dist[k][j];
                int ij = dist[i][j];
                int cand = ik + kj;

                if (cand < ij) {
                    std::string log = "dist[" + i + "][" + j + "] > dist[" + i + "][" + k + "] + dist[" + k + "][" + j + "]\n";
                    log += fmt(ij) + " > " + fmt(ik) + " + " + fmt(kj);
                    log += "  =>  Меняем на " + fmt(cand) + "\n\n";

                    if (updateCount == 0) stepDescription += "Найдены улучшения:\n";
                    stepDescription += log;
                    updateCount++;

                    dist[i][j] = cand;
                    next[i][j] = next[i][k];
                    changedThisStep[i][j] = true;
                    improvedAny = true;
                }
            }
        }

        if (!improvedAny) {
            stepDescription += "Улучшений через вершину " + k + " нет.\n";
            stepDescription += "Для всех пар i, j выполняется:\n";
            stepDescription += "dist[i][j] <= dist[i][" + k + "] + dist[" + k + "][j]";
        }
    }

    void drawGraph(ImDrawList* dl, ImVec2 origin, float canvasW, float canvasH) {
        if (V.empty()) {
            dl->AddText(ImVec2(origin.x + 20, origin.y + 20), IM_COL32(100, 100, 100, 255), "Граф пуст. Добавьте вершины или ребра!");
            return;
        }

        bool isDir = graph->getDir();
        ImU32 cycleColor = IM_COL32(255, 105, 180, 255);
        ImU32 negWeightColor = IM_COL32(200, 80, 150, 255);
        ImU32 normalEdgeColor = IM_COL32(120, 90, 160, 255);

        dl->PushClipRect(origin, ImVec2(origin.x + canvasW, origin.y + canvasH), true);

        auto getScreenPos = [&](const std::string& node) {
            ImVec2 p = nodePos[node];
            return ImVec2(origin.x + canvasW * 0.5f + (p.x + panOffset.x) * zoom,
                origin.y + canvasH * 0.5f + (p.y + panOffset.y) * zoom);
            };

        auto nodeHalfW = [&](const std::string& name) {
            float tw = ImGui::CalcTextSize(name.c_str()).x;
            float w = tw + 28.0f * zoom;
            if (w < 50.0f * zoom) w = 50.0f * zoom;
            return w * 0.5f;
            };

        for (auto& u : V) {
            for (auto& v : graph->getNeighbors(u)) {
                if (!isDir && u > v) continue;

                bool inCycle = false;
                for (size_t i = 0; i + 1 < negCycle.size(); ++i)
                    if (negCycle[i] == u && negCycle[i + 1] == v) inCycle = true;

                ImVec2 pu = getScreenPos(u);
                ImVec2 pv = getScreenPos(v);

                int w = graph->getWeight(u, v);
                ImU32 edgeCol = inCycle ? cycleColor : (w < 0 ? negWeightColor : normalEdgeColor);
                float thick = 2.0f * zoom;

                if (u == v) {
                    float loopR = 25.f * zoom;
                    ImVec2 loopCenter(pu.x, pu.y - loopR - 35.f * zoom);
                    dl->AddCircle(loopCenter, loopR, edgeCol, 0, thick);
                    ImVec2 tip(pu.x, pu.y - 30.f * zoom);
                    dl->AddTriangleFilled(tip, ImVec2(tip.x - 6 * zoom, tip.y - 8 * zoom),
                        ImVec2(tip.x + 6 * zoom, tip.y - 8 * zoom), edgeCol);
                    char buf[16]; snprintf(buf, sizeof(buf), "%d", w);
                    dl->AddText(ImVec2(loopCenter.x + 30 * zoom, loopCenter.y - 10 * zoom), edgeCol, buf);
                }
                else {
                    float avgRadius = (nodeHalfW(u) + nodeHalfW(v)) * 0.5f;
                    drawArrow(dl, pu, pv, avgRadius, edgeCol, thick, !isDir);

                    ImVec2 mid((pu.x + pv.x) * 0.5f, (pu.y + pv.y) * 0.5f);
                    char buf[16]; snprintf(buf, sizeof(buf), "%d", w);
                    ImVec2 tsize = ImGui::CalcTextSize(buf);
                    ImVec2 tpos(mid.x - tsize.x * 0.5f, mid.y - tsize.y * 0.5f - 10 * zoom);
                    dl->AddRectFilled(ImVec2(tpos.x - 4, tpos.y - 2),
                        ImVec2(tpos.x + tsize.x + 4, tpos.y + tsize.y + 2),
                        IM_COL32(255, 255, 255, 230), 4.f);
                    dl->AddText(tpos, edgeCol, buf);
                }
            }
        }

        for (auto& v : V) {
            ImVec2 p = getScreenPos(v);
            bool inCycle = false;
            for (auto& c : negCycle) if (c == v) inCycle = true;

            ImU32 fill = inCycle ? cycleColor : IM_COL32(130, 80, 200, 255);

            float fontSize = 20.0f * zoom;
            ImVec2 baseTs = ImGui::CalcTextSize(v.c_str());
            ImVec2 ts(baseTs.x * (fontSize / 20.0f), baseTs.y * (fontSize / 20.0f));

            float w = ts.x + 28.0f * zoom;
            float h = ts.y + 20.0f * zoom;
            if (w < 50.0f * zoom) w = 50.0f * zoom;
            if (h < 44.0f * zoom) h = 44.0f * zoom;

            ImVec2 a(p.x - w * 0.5f, p.y - h * 0.5f);
            ImVec2 b(p.x + w * 0.5f, p.y + h * 0.5f);
            float r = h * 0.5f;

            dl->AddRectFilled(a, b, fill, r);
            dl->AddRect(a, b, IM_COL32(255, 255, 255, 255), r, 0, 2.0f * zoom);
            dl->AddText(nullptr, fontSize, ImVec2(p.x - ts.x * 0.5f, p.y - ts.y * 0.5f), IM_COL32(255, 255, 255, 255), v.c_str());
        }

        dl->PopClipRect();
    }

    void drawMatrix() {
        int n = (int)V.size();
        if (n == 0) return;

        ImVec4 changedBg = ImVec4(0.7f, 0.85f, 0.95f, 0.6f);
        ImVec4 cycleBg = ImVec4(1.0f, 0.6f, 0.8f, 0.6f);

        if (ImGui::BeginTable("dist_table", n + 1, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 50.f);
            for (auto& v : V) ImGui::TableSetupColumn(v.c_str(), ImGuiTableColumnFlags_WidthFixed, 60.f);
            ImGui::TableHeadersRow();

            for (int i = 0; i < n; ++i) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextColored(ImVec4(0.5f, 0.2f, 0.8f, 1), "%s", V[i].c_str());

                for (int j = 0; j < n; ++j) {
                    ImGui::TableSetColumnIndex(j + 1);
                    std::string vi = V[i], vj = V[j];
                    bool isChanged = changedThisStep[vi][vj];
                    bool isNegDiag = (i == j && dist[vi][vj] < 0);
                    bool isK = (phase_k >= 0 && phase_k < n && (i == phase_k || j == phase_k));

                    ImVec4 bg = ImVec4(0, 0, 0, 0);
                    if (isNegDiag)      bg = cycleBg;
                    else if (isChanged) bg = changedBg;
                    else if (isK)       bg = ImVec4(0.85f, 0.75f, 0.95f, 0.6f);

                    if (bg.w > 0) ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(bg));

                    if (dist[vi][vj] == INF) ImGui::TextDisabled("∞");
                    else ImGui::Text("%d", dist[vi][vj]);
                }
            }
            ImGui::EndTable();
        }
    }
};

//ТЕСТОВЫЕ ГРАФЫ
void LoadTestGraph_Cities(WeightedGraph& g, FloydVisualizer& viz, bool& isDirected) {
    g = WeightedGraph(false);
    isDirected = false;

    std::vector<std::string> v = { "Саратов", "Москва", "Казань", "Воронеж", "Волгоград", "Оренбург" };
    for (auto& name : v) g.addVertex(name);


    g.addEdge("Москва", "Воронеж", 515);
    g.addEdge("Москва", "Саратов", 850);
    g.addEdge("Москва", "Казань", 820);
    g.addEdge("Воронеж", "Саратов", 560);
    g.addEdge("Воронеж", "Волгоград", 630);
    g.addEdge("Саратов", "Волгоград", 390);
    g.addEdge("Саратов", "Казань", 430);
    g.addEdge("Саратов", "Оренбург", 880);
    g.addEdge("Казань", "Оренбург", 720);

    viz.setup(&g);
}

void LoadTestGraph_Educational(WeightedGraph& g, FloydVisualizer& viz, bool& isDirected) {
    g = WeightedGraph(true);
    isDirected = true;

    std::vector<std::string> v = { "A", "B", "C", "D", "E" };
    for (auto& name : v) g.addVertex(name);

    g.addEdge("A", "B", 4);
    g.addEdge("A", "C", 2);
    g.addEdge("B", "C", -15);
    g.addEdge("C", "D", 3);
    g.addEdge("D", "E", 2);
    g.addEdge("E", "A", 1);
    g.addEdge("B", "E", 5);

    viz.setup(&g);
}

//MAIN
int main() {
    if (!glfwInit()) { std::cerr << "GLFW init failed\n"; return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);

    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "Floyd-Warshall Visualizer", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }

    glfwMaximizeWindow(window);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    ImFont* font = io.Fonts->AddFontFromFileTTF("font.ttf", 20.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
    if (!font) font = io.Fonts->AddFontFromFileTTF("arial.ttf", 20.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
    if (font) io.FontDefault = font;

    SetupLilacTheme();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    WeightedGraph g(true);
    FloydVisualizer viz;
    viz.setup(&g);

    char srcBuf[20] = "A";
    char dstBuf[20] = "B";
    int weightInput = 1;
    std::string statusMsg = "Граф пуст. Добавьте ребра.";

    char fileBuf[260] = "";
    std::string errorMsg = "";
    double lastStep = glfwGetTime();

    bool showTheory = false;
    bool showNegWarn = false;
    std::string pendingU, pendingV;
    int pendingW = 0;

    bool showAboutProgram = false;
    bool showAboutDev = false;
    bool showTestInfo = false;
    std::string testInfoText = "";

    static bool isDirected = true;

    float leftW = 420.0f;
    float rightW = 550.0f;
    float centerW = mode->width - leftW - rightW - 80.0f;
    float matrixH = mode->height * 0.30f;
    float algoH = mode->height * 0.70f - 60.0f;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        if (viz.running && !viz.done) {
            double now = glfwGetTime();
            if (now - lastStep > viz.speed) {
                viz.step();
                lastStep = now;
            }
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // ОКНО РЕДАКТОРА
        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(leftW, mode->height - 40), ImGuiCond_FirstUseEver);
        ImGui::Begin("Редактор графа", nullptr, ImGuiWindowFlags_MenuBar);

        // МЕНЮ
        if (ImGui::BeginMenuBar()) {
            //ПРИМЕРЫ
            if (ImGui::BeginMenu("Примеры")) {
                if (ImGui::MenuItem("Учебный граф (A-E)")) {
                    LoadTestGraph_Educational(g, viz, isDirected);
                    statusMsg = "Загружен учебный граф";
                    testInfoText = "Граф из 5 вершин с отрицательным ребром B->C = -15. Демонстрирует, как алгоритм справляется с отрицательными весами и обнаруживает цикл отрицательного веса A->B->C->D->E->A. Нажмите «Пуск» и следите за подсветкой изменённых ячеек матрицы.";
                    showTestInfo = true;
                }
                if (ImGui::MenuItem("Карта городов")) {
                    LoadTestGraph_Cities(g, viz, isDirected);
                    statusMsg = "Загружен граф городов";
                    testInfoText = "Практическое применение алгоритма - поиск кратчайших маршрутов между городами (веса - расстояние в км). Используется в навигаторах, агрегаторах билетов и логистических системах.";
                    showTestInfo = true;
                }
                ImGui::EndMenu();
            }

            //СПРАВКА
            if (ImGui::BeginMenu("Справка")) {
                if (ImGui::MenuItem("О программе"))   showAboutProgram = true;
                if (ImGui::MenuItem("О разработчике")) showAboutDev = true;
                ImGui::Separator();
                if (ImGui::MenuItem("Теория алгоритма")) showTheory = true;
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }

        if (ImGui::Checkbox("Ориентированный граф", &isDirected)) {
            g = WeightedGraph(isDirected);
            viz.setup(&g);
            statusMsg = isDirected ? "Создан пустой ориентированный граф" : "Создан пустой неориентированный граф";
        }

        ImGui::Separator();
        ImGui::Text("Добавить изолированную вершину:");
        static char vertexBuf[20] = "";
        ImGui::SetNextItemWidth(-100);
        ImGui::InputText("##vertex", vertexBuf, 20);
        ImGui::SameLine();
        if (ImGui::Button("Добавить##v")) {
            try {
                std::string v = vertexBuf;
                if (v.empty()) throw error("Имя не может быть пустым");
                if (v.length() > 20) throw error("Имя вершины длиннее 20 символов");
                if (std::find(viz.V.begin(), viz.V.end(), v) != viz.V.end()) throw error("Такая вершина уже есть!");
                g.addVertex(v);
                viz.reloadGraph();
                statusMsg = "Вершина " + v + " добавлена";
                vertexBuf[0] = '\0';
            }
            catch (const error& e) { errorMsg = e.msg; }
        }

        ImGui::Separator();
        ImGui::Text("Добавить / изменить ребро:");
        ImGui::Text("Откуда (вершина 1):");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##src", srcBuf, 20);
        ImGui::Text("Куда (вершина 2):");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##dst", dstBuf, 20);
        ImGui::Text("Вес ребра:");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputInt("##weight", &weightInput);

        if (ImGui::Button("Добавить/Обновить ребро", ImVec2(-1, 35))) {
            try {
                std::string u = srcBuf, v = dstBuf;
                if (u.empty() || v.empty()) throw error("Имена вершин не могут быть пустыми");
                if (u.length() > 20 || v.length() > 20) throw error("Имя вершины длиннее 20 символов");

                if (!isDirected && weightInput < 0) {
                    showNegWarn = true;
                    pendingU = u; pendingV = v; pendingW = weightInput;
                }
                else {
                    if (std::find(viz.V.begin(), viz.V.end(), u) == viz.V.end()) g.addVertex(u);
                    if (std::find(viz.V.begin(), viz.V.end(), v) == viz.V.end()) g.addVertex(v);
                    try { g.removeEdge(u, v); }
                    catch (...) {}
                    g.addEdge(u, v, weightInput);
                    viz.reloadGraph();
                    statusMsg = "Ребро добавлено";
                }
            }
            catch (const error& e) { errorMsg = e.msg; }
        }

        if (ImGui::Button("Удалить ребро", ImVec2(-1, 35))) {
            try {
                std::string u = srcBuf, v = dstBuf;
                g.removeEdge(u, v);
                viz.reloadGraph();
                statusMsg = "Ребро удалено";
            }
            catch (const error& e) { errorMsg = e.msg; }
        }

        if (ImGui::Button("Сбросить граф", ImVec2(-1, 35))) {
            g = WeightedGraph(isDirected);
            viz.setup(&g);
            statusMsg = "Граф очищен";
        }

       
        ImGui::TextColored(ImVec4(0.6f, 0.2f, 0.8f, 1.0f), "Загрузить из файла:");

        if (ImGui::Button("Выбрать файл...", ImVec2(-1, 35))) {
            std::string path = OpenFileDialog();
            if (!path.empty()) strncpy_s(fileBuf, path.c_str(), sizeof(fileBuf));
        }

        ImGui::SetNextItemWidth(-110);
        ImGui::InputText("##file", fileBuf, 260);
        ImGui::SameLine();
        if (ImGui::Button("Загрузить##file")) {
            try {
                if (strlen(fileBuf) == 0) throw error("Выберите файл!");

                WeightedGraph tempGraph(true);
                tempGraph.loadFromFile(fileBuf);

                isDirected = tempGraph.getDir();
                g = tempGraph;
                viz.setup(&g);
                statusMsg = "Граф загружен из файла (" + std::string(isDirected ? "ориентированный" : "неориентированный") + ")";
            }
            catch (const error& e) { errorMsg = "Ошибка при загрузке:\n" + std::string(e.msg); }
            catch (...) { errorMsg = "Неизвестная ошибка"; }
        }

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.6f, 0.2f, 0.8f, 1.0f), "Список смежности:");
        ImGui::BeginChild("AdjacencyList", ImVec2(0, 150), true);
        for (auto& u : viz.V) {
            std::vector<std::string> neighbors = g.getNeighbors(u);
            if (neighbors.empty()) ImGui::BulletText("%s : (нет связей)", u.c_str());
            else {
                std::string line = u + " : ";
                for (size_t i = 0; i < neighbors.size(); ++i) {
                    line += neighbors[i] + "(" + std::to_string(g.getWeight(u, neighbors[i])) + ") ";
                }
                ImGui::TextWrapped("%s", line.c_str());
            }
        }
        ImGui::EndChild();
        ImGui::Separator();
        ImGui::TextWrapped("%s", statusMsg.c_str());
        ImGui::End();

        // ОКНО ГРАФА
        ImGui::SetNextWindowPos(ImVec2(460, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(centerW, mode->height - 40), ImGuiCond_FirstUseEver);
        ImGui::Begin("Граф", nullptr, ImGuiWindowFlags_NoScrollbar);

        ImGui::SetNextItemWidth(200);
        ImGui::SliderFloat("Зум", &viz.zoom, 0.3f, 3.0f, "x%.1f");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "(Зажми ЛКМ на вершине, чтобы перетащить)");

        ImVec2 canvasSize = ImGui::GetContentRegionAvail();
        if (canvasSize.x > 0.0f && canvasSize.y > 0.0f) {
            ImVec2 canvasPos = ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton("canvas", canvasSize);
            ImDrawList* dl = ImGui::GetWindowDrawList();

            if (ImGui::IsItemHovered() && ImGui::IsMouseDragging(0)) {
                ImVec2 mousePos = ImGui::GetIO().MousePos;
                for (auto& v : viz.V) {
                    ImVec2 p = viz.nodePos[v];
                    ImVec2 nodeScreenPos(canvasPos.x + canvasSize.x * 0.5f + (p.x + viz.panOffset.x) * viz.zoom,
                        canvasPos.y + canvasSize.y * 0.5f + (p.y + viz.panOffset.y) * viz.zoom);
                    float dx = mousePos.x - nodeScreenPos.x;
                    float dy = mousePos.y - nodeScreenPos.y;
                    float d = sqrtf(dx * dx + dy * dy);

                    if (d < 45.0f * viz.zoom) {
                        viz.nodePos[v] = ImVec2((mousePos.x - canvasPos.x - canvasSize.x * 0.5f) / viz.zoom - viz.panOffset.x,
                            (mousePos.y - canvasPos.y - canvasSize.y * 0.5f) / viz.zoom - viz.panOffset.y);
                        break;
                    }
                }
            }

            viz.drawGraph(dl, canvasPos, canvasSize.x, canvasSize.y);
        }
        ImGui::End();

        // ОКНО МАТРИЦЫ
        ImGui::SetNextWindowPos(ImVec2(mode->width - rightW - 20, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(rightW, matrixH), ImGuiCond_FirstUseEver);
        ImGui::Begin("Матрица расстояний");
        viz.drawMatrix();
        ImGui::End();

        // ОКНО АЛГОРИТМА
        ImGui::SetNextWindowPos(ImVec2(mode->width - rightW - 20, matrixH + 40), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(rightW, algoH), ImGuiCond_FirstUseEver);
        ImGui::Begin("Алгоритм Флойда");

        ImGui::BeginDisabled(viz.done);
        if (ImGui::Button("Шаг", ImVec2(100, 35))) viz.step();
        ImGui::EndDisabled();
        ImGui::SameLine();

        if (viz.running) {
            if (ImGui::Button("Пауза", ImVec2(100, 35))) viz.running = false;
        }
        else {
            ImGui::BeginDisabled(viz.done);
            if (ImGui::Button("Пуск", ImVec2(100, 35)) && !viz.done) {
                viz.running = true;
                lastStep = glfwGetTime();
            }
            ImGui::EndDisabled();
        }
        ImGui::SameLine();
        if (ImGui::Button("Сброс", ImVec2(100, 35))) {
            viz.reset();
            viz.running = false;
        }

        ImGui::SliderFloat("Скорость", &viz.speed, 0.1f, 3.0f, "%.1f с/шаг");

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.2f, 0.2f, 0.4f, 1.0f), "Текущий шаг:");

        ImGui::BeginChild("StepLog", ImVec2(0, -50), false);
        ImGui::TextWrapped("%s", viz.stepDescription.c_str());
        ImGui::EndChild();

        ImGui::Separator();

        if (viz.done) {
            if (viz.hasCycle) {
                std::string s = "Найден цикл отрицательного веса: ";
                for (size_t i = 0; i < viz.negCycle.size(); ++i) {
                    s += viz.negCycle[i];
                    if (i + 1 < viz.negCycle.size()) s += " -> ";
                }
                s += "\nСуммарный вес: ";
                int cycleWeight = 0;
                for (size_t i = 0; i + 1 < viz.negCycle.size(); ++i)
                    cycleWeight += g.getWeight(viz.negCycle[i], viz.negCycle[i + 1]);
                s += std::to_string(cycleWeight);
                ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.6f, 1), "%s", s.c_str());
            }
            else {
                ImGui::TextColored(ImVec4(0.1f, 0.6f, 0.1f, 1), "Отрицательных циклов не обнаружено.");
            }
        }
        ImGui::End();

        // ОКНО ТЕОРИИ
        if (showTheory) {
            ImGui::OpenPopup("Теория алгоритма Флойда");
            showTheory = false;
        }
        ImGui::SetNextWindowSize(ImVec2(800, 450), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Теория алгоритма Флойда", NULL, ImGuiWindowFlags_NoResize)) {
            ImGui::TextWrapped("Алгоритм Флойда-Уоршелла - это алгоритм динамического программирования, который находит кратчайшие пути между всеми парами вершин во взвешенном графе.");
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.6f, 0.2f, 0.8f, 1.0f), "Как он работает:");
            ImGui::TextWrapped("Идея: мы по очереди берем каждую вершину (k) и проверяем, не будет ли путь из i в j короче, если проехать через k.");
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.6f, 0.2f, 0.8f, 1.0f), "Условие (релаксация):");
            ImGui::TextWrapped("Если dist[i][k] + dist[k][j] < dist[i][j], то обновляем dist[i][j] на новое (меньшее) значение.");
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.6f, 0.2f, 0.8f, 1.0f), "Поиск отрицательных циклов:");
            ImGui::TextWrapped("После завершения алгоритма мы смотрим на диагональ матрицы (пути из вершины в саму себя). Если найдется dist[v][v] < 0, значит, в графе есть цикл отрицательного веса.");
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.6f, 0.2f, 0.8f, 1.0f), "Сложность:");
            ImGui::TextWrapped("O(V^3), где V - количество вершин в графе.");

            ImGui::Spacing();
            ImGui::Spacing();
            ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 130);
            if (ImGui::Button("Понятно", ImVec2(110, 35))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // ОКНО ПРЕДУПРЕЖДЕНИЯ
        if (showNegWarn) {
            ImGui::OpenPopup("Внимание!");
            showNegWarn = false;
        }
        if (ImGui::BeginPopupModal("Внимание!", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextColored(ImVec4(0.8f, 0.4f, 0.1f, 1), "В неориентированном графе отрицательное ребро образует отрицательный цикл (туда-обратно).\nАлгоритм Флойда его найдет.");
            ImGui::Spacing();
            ImGui::Text("Вы уверены, что хотите его добавить?");
            ImGui::Separator();

            if (ImGui::Button("Да, добавить", ImVec2(120, 30))) {
                try {
                    if (std::find(viz.V.begin(), viz.V.end(), pendingU) == viz.V.end()) g.addVertex(pendingU);
                    if (std::find(viz.V.begin(), viz.V.end(), pendingV) == viz.V.end()) g.addVertex(pendingV);
                    try { g.removeEdge(pendingU, pendingV); }
                    catch (...) {}
                    g.addEdge(pendingU, pendingV, pendingW);
                    viz.reloadGraph();
                    statusMsg = "Отрицательное ребро добавлено";
                }
                catch (const error& e) { errorMsg = e.msg; }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Нет, отмена", ImVec2(120, 30))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // ОКНО ОШИБКИ
        if (!errorMsg.empty()) ImGui::OpenPopup("Ошибка!");
        if (ImGui::BeginPopupModal("Ошибка!", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextColored(ImVec4(0.8f, 0.1f, 0.1f, 1), "%s", errorMsg.c_str());
            ImGui::Separator();
            if (ImGui::Button("OK", ImVec2(120, 30))) {
                errorMsg = "";
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        //ОКНО "О ПРОГРАММЕ"
        if (showAboutProgram) {
            ImGui::OpenPopup("О программе");
            showAboutProgram = false;
        }
        ImGui::SetNextWindowSize(ImVec2(800, 450), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("О программе", NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar)) {
            ImGui::SetNextWindowSize(ImVec2(750, 550), ImGuiCond_Appearing);

            ImGui::TextColored(ImVec4(0.55f, 0.35f, 0.75f, 1.0f), "Визуализатор алгоритма Флойда-Уоршелла");
            ImGui::Text("Версия 1.0 | Декабрь 2026");
            ImGui::Separator();

            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.55f, 0.35f, 0.75f, 1.0f), "О проекте:");
            ImGui::TextWrapped(
                "Данная программа представляет собой интерактивный визуализатор алгоритма Флойда-Уоршелла - "
                "классического алгоритма динамического программирования для нахождения кратчайших путей между "
                "всеми парами вершин во взвешенном графе. Программа позволяет в реальном времени наблюдать за "
                "работой алгоритма: пошагово следить за изменением матрицы расстояний, видеть, как выбираются "
                "вершины-посредники, и как обновляются кратчайшие пути."
            );

            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.55f, 0.35f, 0.75f, 1.0f), "Возможности:");
            ImGui::BulletText("Создание ориентированных и неориентированных взвешенных графов");
            ImGui::BulletText("Добавление и удаление вершин и рёбер с произвольными весами");
            ImGui::BulletText("Визуализация графа в виде интерактивной схемы с перетаскиванием узлов");
            ImGui::BulletText("Пошаговое и автоматическое выполнение алгоритма с регулируемой скоростью");
            ImGui::BulletText("Цветовая подсветка изменений в матрице расстояний на каждом шаге");
            ImGui::BulletText("Обнаружение и визуализация циклов отрицательного веса");
            ImGui::BulletText("Загрузка графов из файлов и использование готовых тестовых примеров");
            ImGui::BulletText("Встроенная справка с теорией алгоритма");

            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.55f, 0.35f, 0.75f, 1.0f), "Области применения:");
            ImGui::TextWrapped(
                "Алгоритм широко применяется в задачах маршрутизации (поиск оптимальных путей в транспортных "
                "сетях, интернете), теории игр, анализе социальных сетей, биоинформатике (сравнение последовательностей), "
                "а также в задачах логистики и составления расписаний. Визуализатор помогает студентам и исследователям "
                "глубже понять принципы работы алгоритма и его поведение на различных типах графов."
            );

            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.55f, 0.35f, 0.75f, 1.0f), "Технологии:");
            ImGui::TextWrapped("C++17 | Dear ImGui | GLFW | OpenGL 3.3 | Windows API");

            ImGui::Spacing();
            ImGui::Spacing();
            ImGui::SetCursorPosX((ImGui::GetWindowWidth() - 130) * 0.5f);
            if (ImGui::Button("Закрыть", ImVec2(130, 35))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        //ОКНО "О РАЗРАБОТЧИКЕ"
        if (showAboutDev) {
            ImGui::OpenPopup("О разработчике");
            showAboutDev = false;
        }
        ImGui::SetNextWindowSize(ImVec2(800, 450), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("О разработчике", NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar)) {
            ImGui::TextColored(ImVec4(0.55f, 0.35f, 0.75f, 1.0f), "Студентка 3 курса");
            ImGui::Text("Магарамова Ксения Тимуровна");
            ImGui::Separator();
            ImGui::TextWrapped("Группа: 311");
            ImGui::TextWrapped("Направление: Фундаментальная информатика и информационные технологии");
            ImGui::Spacing();
            ImGui::TextWrapped("Программа разработана в 2026 году в рамках учебной практики.");
            ImGui::Spacing();
            ImGui::TextWrapped("Почта: kmagaramova2006@gmail.com");
            ImGui::TextWrapped("Tg: @aida_cherry");

            ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 50);
            ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 130);
            if (ImGui::Button("Закрыть", ImVec2(110, 35))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        // ОКНО ИНФОРМАЦИИ О ПРИМЕРЕ
        if (showTestInfo) {
            ImGui::OpenPopup("Тестовый пример");
            showTestInfo = false;
        }
        ImGui::SetNextWindowSize(ImVec2(800, 190), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Тестовый пример", NULL, ImGuiWindowFlags_NoResize)) {
            ImGui::TextWrapped("%s", testInfoText.c_str());
            ImGui::Spacing();
            ImGui::SetCursorPosX((ImGui::GetWindowWidth() - 130) * 0.5f);
            if (ImGui::Button("Понятно", ImVec2(130, 35))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // РЕНДЕР
        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.93f, 0.92f, 0.95f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}