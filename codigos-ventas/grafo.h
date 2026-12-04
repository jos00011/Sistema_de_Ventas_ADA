// Complejidad: BFS/DFS O(V+E), Dijkstra O((V+E)log V), Bellman-Ford O(VE), Edmonds-Karp O(VE²); espacio O(V+E). Sílabo ADA, semanas 11-12: grafos y flujo. Correctitud: recorridos y relajaciones conservan sus invariantes.
#pragma once
#include "algoritmos.h"
#include <climits>
constexpr long long INF_GRAFO = LLONG_MAX/4;
struct AristaGrafo { int destino; long long pesoC; int capacidad; };
class Grafo {
 std::vector<std::vector<AristaGrafo>> a; std::vector<std::string> nombres; int m_=0;
public:
 void agregarNodo(const std::string& s){ nombres.push_back(s); a.emplace_back(); }
 void agregarArista(int u,int v,long long p,int c,bool dirigida=false){if(u<0||v<0||(size_t)u>=a.size()||(size_t)v>=a.size())return; a[(size_t)u].push_back({v,p,c}); ++m_; if(!dirigida)a[(size_t)v].push_back({u,p,c});}
 int n()const{return (int)a.size();} int m()const{return m_;}
 const std::vector<AristaGrafo>& ady(int u)const{static const std::vector<AristaGrafo> vacia;return u>=0&&(size_t)u<a.size()?a[(size_t)u]:vacia;}
 const std::string& nombre(int u)const{static const std::string vacio;return u>=0&&(size_t)u<nombres.size()?nombres[(size_t)u]:vacio;}
};
struct ResultadoBFS {std::vector<int> dist,padre;};
ResultadoBFS bfs(const Grafo&,int);
std::vector<int> dfs(const Grafo&);
std::vector<std::vector<int>> componentesConexas(const Grafo&);
std::vector<long long> dijkstra(const Grafo&,int);
bool bellmanFord(const Grafo&,int,std::vector<long long>&,std::vector<int>&);
long long flujoMaximo(const Grafo&,int,int,std::vector<std::vector<int>>&,long long&);
std::string labGrafos(); std::string labFlujo();
bool guardarLogistica(const Grafo&, const char* ruta = "logistica.dat");
bool cargarLogistica(Grafo&, bool& redCargada, const char* ruta = "logistica.dat");
void sembrarRedEjemplo(Grafo&);
void generarGrafoAleatorio(Grafo&, int V, int E, unsigned semilla);
