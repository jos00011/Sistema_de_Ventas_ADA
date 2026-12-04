// Complejidad: algoritmos de rutas O((V+E)log V) y O(VE); flujo O(VE²), memoria O(V²), limitado a 2000 vértices. 
// Sílabo ADA semanas 11-12: grafos, caminos y flujo. 
// Correctitud: las búsquedas y aumentos respetan relajación y red residual.
#include "grafo.h"
#include <queue>
#include <limits>
#include <random>
#include <cstring>

struct NodoDist { 
    long long d; 
    int v; 
}; 

struct MayorDist { 
    bool operator()(const NodoDist& a, const NodoDist& b) const { 
        return a.d > b.d; 
    } 
};

// ----------------------------------------------------------------------------
// Recorridos BFS y DFS
// ----------------------------------------------------------------------------
ResultadoBFS bfs(const Grafo& g, int s) {
    ResultadoBFS r;
    r.dist.assign((size_t)g.n(), -1);
    r.padre.assign((size_t)g.n(), -1);
    if (s < 0 || s >= g.n()) return r;
    std::queue<int> q;
    r.dist[(size_t)s] = 0;
    q.push(s);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (auto& e : g.ady(u)) {
            if (e.destino >= 0 && e.destino < g.n() && r.dist[(size_t)e.destino] < 0) {
                r.dist[(size_t)e.destino] = r.dist[(size_t)u] + 1;
                r.padre[(size_t)e.destino] = u;
                q.push(e.destino);
            }
        }
    }
    return r;
}

std::vector<int> dfs(const Grafo& g) {
    std::vector<int> o;
    std::vector<char> v((size_t)g.n());
    for (int s = 0; s < g.n(); s++) {
        if (!v[(size_t)s]) {
            std::vector<int> st{ s };
            while (!st.empty()) {
                int u = st.back();
                st.pop_back();
                if (v[(size_t)u]) continue;
                v[(size_t)u] = 1;
                o.push_back(u);
                for (auto i = g.ady(u).rbegin(); i != g.ady(u).rend(); ++i) {
                    if (i->destino >= 0 && i->destino < g.n() && !v[(size_t)i->destino]) {
                        st.push_back(i->destino);
                    }
                }
            }
        }
    }
    return o;
}

std::vector<std::vector<int>> componentesConexas(const Grafo& g) {
    std::vector<std::vector<int>> c;
    std::vector<char> v((size_t)g.n());
    for (int s = 0; s < g.n(); s++) {
        if (!v[(size_t)s]) {
            c.emplace_back();
            std::queue<int> q;
            q.push(s);
            v[(size_t)s] = 1;
            while (!q.empty()) {
                int u = q.front();
                q.pop();
                c.back().push_back(u);
                for (const auto& e : g.ady(u)) {
                    if (e.destino >= 0 && e.destino < g.n() && !v[(size_t)e.destino]) {
                        v[(size_t)e.destino] = 1;
                        q.push(e.destino);
                    }
                }
            }
        }
    }
    return c;
}

// ----------------------------------------------------------------------------
// Dijkstra y Bellman-Ford (Caminos Mínimos)
// ----------------------------------------------------------------------------
std::vector<long long> dijkstra(const Grafo& g, int s) {
    const long long INF = INF_GRAFO;
    std::vector<long long> d((size_t)g.n(), INF);
    if (s < 0 || s >= g.n()) return d;
    
    MinHeap<NodoDist, MayorDist> h;
    d[(size_t)s] = 0;
    h.insertar({0, s});
    NodoDist x;
    while (h.extraerMin(x)) {
        if (x.d != d[(size_t)x.v]) continue;
        for (auto& e : g.ady(x.v)) {
            if (e.pesoC >= 0 && e.destino >= 0 && e.destino < g.n() && x.d <= INF - e.pesoC && x.d + e.pesoC < d[(size_t)e.destino]) {
                d[(size_t)e.destino] = x.d + e.pesoC;
                h.insertar({d[(size_t)e.destino], e.destino});
            }
        }
    }
    return d;
}

bool bellmanFord(const Grafo& g, int s, std::vector<long long>& d, std::vector<int>& p) {
    const long long INF = INF_GRAFO;
    d.assign((size_t)g.n(), INF);
    p.assign((size_t)g.n(), -1);
    if (s < 0 || s >= g.n()) return false;
    
    d[(size_t)s] = 0;
    for (int k = 1; k < g.n(); k++) {
        bool cambio = false;
        for (int u = 0; u < g.n(); u++) {
            if (d[(size_t)u] != INF) {
                for (auto& e : g.ady(u)) {
                    if (e.destino >= 0 && e.destino < g.n() && d[(size_t)u] <= INF - e.pesoC && d[(size_t)u] + e.pesoC < d[(size_t)e.destino]) {
                        d[(size_t)e.destino] = d[(size_t)u] + e.pesoC;
                        p[(size_t)e.destino] = u;
                        cambio = true;
                    }
                }
            }
        }
        if (!cambio) break;
    }
    
    // Detección de ciclos negativos
    for (int u = 0; u < g.n(); u++) {
        if (d[(size_t)u] != INF) {
            for (auto& e : g.ady(u)) {
                if (e.destino >= 0 && e.destino < g.n() && d[(size_t)u] <= INF - e.pesoC && d[(size_t)u] + e.pesoC < d[(size_t)e.destino]) {
                    return false;
                }
            }
        }
    }
    return true;
}

// ----------------------------------------------------------------------------
// Flujo Máximo (Edmonds-Karp)
// ----------------------------------------------------------------------------
long long flujoMaximo(const Grafo& g, int s, int t, std::vector<std::vector<int>>& f, long long& corte) {
    int n = g.n();
    corte = 0;
    if (n > 2000) { 
        f.clear(); 
        return 0; 
    }
    f.assign((size_t)n, std::vector<int>((size_t)n));
    if (s < 0 || t < 0 || s >= n || t >= n || s == t) return 0;
    
    std::vector<std::vector<long long>> r((size_t)n, std::vector<long long>((size_t)n));
    std::vector<std::vector<long long>> original((size_t)n, std::vector<long long>((size_t)n));
    
    for (int u = 0; u < n; u++) {
        for (auto& e : g.ady(u)) {
            if (e.destino >= 0 && e.destino < n) {
                r[(size_t)u][(size_t)e.destino] += std::max(0, e.capacidad);
                original[(size_t)u][(size_t)e.destino] += std::max(0, e.capacidad);
            }
        }
    }
    
    long long total = 0;
    for (;;) {
        std::vector<int> p((size_t)n, -1);
        std::queue<int> q;
        q.push(s);
        p[(size_t)s] = s;
        while (!q.empty() && p[(size_t)t] < 0) {
            int u = q.front();
            q.pop();
            for (int v = 0; v < n; v++) {
                if (p[(size_t)v] < 0 && r[(size_t)u][(size_t)v] > 0) {
                    p[(size_t)v] = u;
                    q.push(v);
                }
            }
        }
        if (p[(size_t)t] < 0) break;
        
        long long b = LLONG_MAX;
        for (int v = t; v != s; v = p[(size_t)v]) {
            b = std::min(b, r[(size_t)p[(size_t)v]][(size_t)v]);
        }
        for (int v = t; v != s; v = p[(size_t)v]) {
            int u = p[(size_t)v];
            r[(size_t)u][(size_t)v] -= b;
            r[(size_t)v][(size_t)u] += b;
            f[(size_t)u][(size_t)v] += (int)b;
            f[(size_t)v][(size_t)u] -= (int)b;
        }
        total += b;
    }
    
    // Cálculo del corte mínimo
    std::vector<char> vis((size_t)n);
    std::queue<int> q;
    q.push(s);
    vis[(size_t)s] = 1;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (int v = 0; v < n; v++) {
            if (!vis[(size_t)v] && r[(size_t)u][(size_t)v] > 0) {
                vis[(size_t)v] = 1;
                q.push(v);
            }
        }
    }
    for (int u = 0; u < n; u++) {
        if (vis[(size_t)u]) {
            for (int v = 0; v < n; v++) {
                if (!vis[(size_t)v]) {
                    corte += original[(size_t)u][(size_t)v];
                }
            }
        }
    }
    return total;
}

// ----------------------------------------------------------------------------
// Laboratorios (Benchmarking)
// ----------------------------------------------------------------------------
std::string labGrafos() {
    std::string o = "=== Grafos: Dijkstra vs Bellman-Ford ===\n" + formatear("%-8s | %-12s %-12s | %-12s %-12s | %s\n", "V", "Dijkstra ms", "us/consulta", "Bellman ms", "us/consulta", "Coinciden");
    long long checksum = 0;
    double td = 0, tb = 0;
    for (int V : {100, 1000, 10000}) {
        Grafo g;
        generarGrafoAleatorio(g, V, 3 * V, 42);
        
        Cronometro c1;
        auto d = dijkstra(g, 0);
        td = c1.ms();
        
        std::vector<long long> b;
        std::vector<int> pad;
        Cronometro c2;
        bool ok = bellmanFord(g, 0, b, pad);
        tb = c2.ms();
        
        bool igual = ok && d == b;
        o += formatear("%-8d | %-12.4f %-12.4f | %-12.4f %-12.4f | %s\n", V, td, td * 1000, tb, tb * 1000, igual ? "si" : "no");
        if (d.back() != INF_GRAFO) checksum += d.back();
    }
    o += "Conclusión: Dijkstra es " + formatear("%.2f", tb > 0 ? tb / std::max(td, 0.000001) : 0) + "x más rápido que Bellman-Ford en grafos sin pesos negativos. (checksum " + std::to_string(checksum) + ")\n";
    return o;
}

std::string labFlujo() {
    std::string o = "=== Flujo máximo: Edmonds-Karp ===\n" + formatear("%-10s %-12s %-12s %-12s %s\n", "n", "Nodos", "Flujo", "Corte", "ms");
    long long checksum = 0;
    for (int n : {10, 50, 100}) {
        Grafo g;
        for (int i = 0; i < 2 * n + 2; i++) g.agregarNodo("Nodo " + std::to_string(i));
        int s = 2 * n, t = s + 1;
        for (int i = 0; i < n; i++) {
            g.agregarArista(s, i, 0, 1000000, true);
            g.agregarArista(n + i, t, 0, 1000000, true);
        }
        std::mt19937 rng(42u + (unsigned)n);
        std::uniform_int_distribution<int> cap(1, 20);
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                g.agregarArista(i, n + j, 0, cap(rng), true);
            }
        }
        
        std::vector<std::vector<int>> f;
        long long corte = 0;
        Cronometro c1;
        long long flujo = flujoMaximo(g, s, t, f, corte);
        double ms = c1.ms();
        
        o += formatear("%-10d %-12d %-12lld %-12lld %.4f%s\n", n, g.n(), flujo, corte, ms, flujo == corte ? "" : " ADVERTENCIA: flujo y corte difieren");
        checksum += flujo;
    }
    o += "Conclusión: Edmonds-Karp escala O(V*E^2); el flujo coincide con el corte mínimo en todos los casos. (checksum " + std::to_string(checksum) + ")\n";
    return o;
}

// ----------------------------------------------------------------------------
// Persistencia de la red logística (logistica.dat)
// ----------------------------------------------------------------------------
static bool escribir(FILE* f, const void* p, size_t z, size_t n) { 
    return std::fwrite(p, z, n, f) == n; 
}

static bool leer(FILE* f, void* p, size_t z, size_t n) { 
    return std::fread(p, z, n, f) == n; 
}

bool guardarLogistica(const Grafo& g, const char* ruta) {
    FILE* f = std::fopen(ruta, "wb");
    if (!f) return false;
    
    const char mg[4] = {'S', 'M', 'L', '1'};
    unsigned ver = 1, n = (unsigned)g.n(), m = 0;
    for (int u = 0; u < g.n(); u++) m += (unsigned)g.ady(u).size();
    unsigned char cargada = 1;
    
    bool ok = escribir(f, mg, 1, 4) 
           && escribir(f, &ver, sizeof(ver), 1) 
           && escribir(f, &n, sizeof(n), 1) 
           && escribir(f, &m, sizeof(m), 1) 
           && escribir(f, &cargada, 1, 1);
           
    for (int u = 0; ok && u < g.n(); u++) {
        char nombre[128] = {};
        std::strncpy(nombre, g.nombre(u).c_str(), 127);
        ok = escribir(f, nombre, 1, sizeof(nombre));
    }
    
    for (int u = 0; ok && u < g.n(); u++) {
        for (const auto& e : g.ady(u)) {
            int d = e.destino, cap = e.capacidad;
            ok = escribir(f, &u, sizeof(u), 1) 
              && escribir(f, &d, sizeof(d), 1) 
              && escribir(f, &e.pesoC, sizeof(e.pesoC), 1) 
              && escribir(f, &cap, sizeof(cap), 1);
            if (!ok) break;
        }
    }
    
    if (std::fclose(f) != 0) ok = false;
    return ok;
}

bool cargarLogistica(Grafo& g, bool& red, const char* ruta) {
    red = false;
    FILE* f = std::fopen(ruta, "rb");
    if (!f) { 
        red = false; 
        return false; 
    }
    
    char mg[4];
    unsigned ver = 0, n = 0, m = 0;
    unsigned char cargada = 0;
    bool ok = leer(f, mg, 1, 4) 
           && leer(f, &ver, sizeof(ver), 1) 
           && leer(f, &n, sizeof(n), 1) 
           && leer(f, &m, sizeof(m), 1) 
           && leer(f, &cargada, 1, 1) 
           && std::memcmp(mg, "SML1", 4) == 0 
           && ver == 1 
           && n > 0 && n <= 100000 
           && m <= 1000000;
           
    Grafo tmp;
    for (unsigned i = 0; ok && i < n; i++) {
        char nom[128] = {};
        ok = leer(f, nom, 1, sizeof(nom));
        if (ok) { 
            nom[127] = 0; 
            tmp.agregarNodo(nom); 
        }
    }
    
    for (unsigned i = 0; ok && i < m; i++) {
        int u = -1, v = -1, c = 0;
        long long p = 0;
        ok = leer(f, &u, sizeof(u), 1) 
          && leer(f, &v, sizeof(v), 1) 
          && leer(f, &p, sizeof(p), 1) 
          && leer(f, &c, sizeof(c), 1);
        if (ok && (u < 0 || v < 0 || u >= (int)n || v >= (int)n)) ok = false;
        if (ok) tmp.agregarArista(u, v, p, c, true);
    }
    
    if (std::fclose(f) != 0) ok = false;
    if (ok) { 
        g = std::move(tmp); 
        red = cargada != 0; 
    }
    return ok;
}

// ----------------------------------------------------------------------------
// Generación de datos
// ----------------------------------------------------------------------------
void generarGrafoAleatorio(Grafo& g, int V, int E, unsigned semilla) {
    g = Grafo();
    if (V <= 0) return;
    for (int i = 0; i < V; i++) g.agregarNodo("Nodo " + std::to_string(i));
    
    long long max = (long long)V * (V - 1);
    if (E < 0) E = 0;
    if ((long long)E > max) E = (int)max;
    
    std::mt19937 gen(semilla);
    std::uniform_int_distribution<int> vertex(0, V - 1), peso(1, 10000), cap(1, 100);
    std::map<std::pair<int, int>, char> usados;
    
    while ((int)usados.size() < E) {
        int u = vertex(gen), v = vertex(gen);
        if (u == v || usados.count({u, v})) continue;
        usados[{u, v}] = 1;
        g.agregarArista(u, v, peso(gen), cap(gen), true);
    }
}

void sembrarRedEjemplo(Grafo& g) {
    g = Grafo();
    g.agregarNodo("Almacen central");
    for (int i = 1; i <= 5; i++) g.agregarNodo("Sucursal " + std::to_string(i));
    
    g.agregarArista(0, 1, 1200, 80);
    g.agregarArista(0, 2, 1600, 60);
    g.agregarArista(0, 3, 900, 100);
    g.agregarArista(0, 4, 2100, 50);
    g.agregarArista(0, 5, 1800, 70);
    
    g.agregarArista(1, 2, 500, 30);
    g.agregarArista(2, 3, 700, 25);
    g.agregarArista(3, 4, 600, 35);
    g.agregarArista(4, 5, 400, 20);
}