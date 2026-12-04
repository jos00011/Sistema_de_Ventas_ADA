// ============================================================================
//  algoritmos.h  -  Implementaciones propias (sin STL de alto nivel) de los
//  algoritmos y estructuras que se evaluan en el curso ADA.
//
//    TablaHash ........ busqueda por codigo de barras      O(1) promedio
//    ArbolAVL ......... busqueda por nombre / prefijo      O(log n)
//    limiteInferior ... busqueda binaria (autocompletado)  O(log n)
//    MaxHeap .......... productos mas vendidos             O(log n) por extraccion
//    mergeSort / quickSort (con metricas) .................. O(n log n)
//    vueltoVoraz / vueltoDP ................................ O(d) / O(n*V)
//    sumaPrefija ...... reportes por rango                 O(n) + O(1) consulta
// ============================================================================
#pragma once
#include <algorithm>
#include <chrono>
#include <cctype>
#include <climits>
#include <cstdarg>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------- utilidades
inline std::string aMinusculas(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
inline bool empiezaCon(const std::string& s, const std::string& pref) {
    return s.size() >= pref.size() && s.compare(0, pref.size(), pref) == 0;
}
inline std::string formatear(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return std::string(buf);
}
// Centimos -> "123.45" (aritmetica entera, sin errores de coma flotante)
inline std::string soles(long long c) {
    std::string signo;
    if (c < 0) { signo = "-"; c = -c; }
    long long cent = c % 100;
    return signo + "S/ " + std::to_string(c / 100) + "." + (cent < 10 ? "0" : "") + std::to_string(cent);
}

struct Metricas {                     // para comparar algoritmos en el informe
    long long comparaciones = 0;
    long long movimientos = 0;
    double ms = 0.0;
};

class Cronometro {
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
public:
    double ms() const {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    }
};

// ---------------------------------------------------------- fechas (YYYYMMDD)
inline int diasDesdeCivil(int ymd) {              // dias desde 1970-01-01
    int y = ymd / 10000, m = (ymd / 100) % 100, d = ymd % 100;
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const int yoe = y - era * 400;
    const int doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
inline int civilDesdeDias(int z) {
    z += 719468;
    const int era = (z >= 0 ? z : z - 146096) / 146097;
    const int doe = z - era * 146097;
    const int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int y = yoe + era * 400;
    const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int mp = (5 * doy + 2) / 153;
    const int d = doy - (153 * mp + 2) / 5 + 1;
    const int m = mp < 10 ? mp + 3 : mp - 9;
    y += (m <= 2);
    return y * 10000 + m * 100 + d;
}
inline int sumarDias(int ymd, int dias) { return civilDesdeDias(diasDesdeCivil(ymd) + dias); }
inline int diferenciaDias(int desde, int hasta) { return diasDesdeCivil(hasta) - diasDesdeCivil(desde); }

// ============================================================================
//  TABLA HASH (encadenamiento separado, factor de carga <= 0.75, rehash x2)
//  insertar / buscar: O(1) promedio, O(n) peor caso.  Espacio O(n).
// ============================================================================
class TablaHash {
    struct Nodo { std::string clave; int valor; Nodo* sig; };
    std::vector<Nodo*> cub;
    size_t n_ = 0;

    static size_t h(const std::string& s) {          // djb2
        size_t x = 5381;
        for (unsigned char c : s) x = ((x << 5) + x) + c;
        return x;
    }
    void crecer() {
        std::vector<Nodo*> nuevo(cub.size() * 2, nullptr);
        for (Nodo* p : cub)
            while (p) {
                Nodo* sig = p->sig;
                size_t i = h(p->clave) % nuevo.size();
                p->sig = nuevo[i];
                nuevo[i] = p;
                p = sig;
            }
        cub.swap(nuevo);
    }
public:
    explicit TablaHash(size_t capacidad = 64) : cub(capacidad < 8 ? 8 : capacidad, nullptr) {}
    TablaHash(const TablaHash&) = delete;
    TablaHash& operator=(const TablaHash&) = delete;
    ~TablaHash() { limpiar(); }

    void limpiar() {
        for (Nodo*& p : cub)
            while (p) { Nodo* s = p->sig; delete p; p = s; }
        n_ = 0;
    }
    void insertar(const std::string& clave, int valor) {
        if (n_ >= cub.size() * 3 / 4) crecer();
        size_t i = h(clave) % cub.size();
        for (Nodo* p = cub[i]; p; p = p->sig)
            if (p->clave == clave) { p->valor = valor; return; }
        cub[i] = new Nodo{clave, valor, cub[i]};
        n_++;
    }
    bool buscar(const std::string& clave, int& valor) const {
        for (Nodo* p = cub[h(clave) % cub.size()]; p; p = p->sig)
            if (p->clave == clave) { valor = p->valor; return true; }
        return false;
    }
    size_t tamano() const { return n_; }
    size_t cubetas() const { return cub.size(); }
    int maxCadena() const {                          // diagnostico de colisiones
        int mx = 0;
        for (Nodo* p : cub) { int c = 0; for (; p; p = p->sig) c++; mx = std::max(mx, c); }
        return mx;
    }
};

// ============================================================================
//  ARBOL AVL (balanceado por rotaciones). insertar / buscar: O(log n)
//  Altura <= 1.44 log2(n+2). porPrefijo: O(log n + k) para k resultados.
// ============================================================================
class ArbolAVL {
    struct Nodo { std::string clave; int valor; int alt; Nodo *izq, *der; };
    Nodo* raiz = nullptr;
    size_t n_ = 0;
    long long rot_ = 0;

    static int alt(const Nodo* n) { return n ? n->alt : 0; }
    static void actualizar(Nodo* n) { n->alt = 1 + std::max(alt(n->izq), alt(n->der)); }
    Nodo* rotDer(Nodo* y) { Nodo* x = y->izq; y->izq = x->der; x->der = y; actualizar(y); actualizar(x); rot_++; return x; }
    Nodo* rotIzq(Nodo* x) { Nodo* y = x->der; x->der = y->izq; y->izq = x; actualizar(x); actualizar(y); rot_++; return y; }

    Nodo* ins(Nodo* n, const std::string& k, int v) {
        if (!n) { n_++; return new Nodo{k, v, 1, nullptr, nullptr}; }
        if (k < n->clave) n->izq = ins(n->izq, k, v);
        else if (k > n->clave) n->der = ins(n->der, k, v);
        else { n->valor = v; return n; }
        actualizar(n);
        const int fb = alt(n->izq) - alt(n->der);       // factor de balance
        if (fb > 1) { if (k > n->izq->clave) n->izq = rotIzq(n->izq); return rotDer(n); }   // LL / LR
        if (fb < -1) { if (k < n->der->clave) n->der = rotDer(n->der); return rotIzq(n); }  // RR / RL
        return n;
    }
    void liberar(Nodo* n) { if (!n) return; liberar(n->izq); liberar(n->der); delete n; }
    void prefijo(const Nodo* n, const std::string& p, std::vector<int>& out, size_t max) const {
        if (!n || out.size() >= max) return;
        const bool coincide = empiezaCon(n->clave, p);
        if (p <= n->clave) prefijo(n->izq, p, out, max);
        if (coincide && out.size() < max) out.push_back(n->valor);
        if (coincide || n->clave < p) prefijo(n->der, p, out, max);
    }
public:
    ArbolAVL() = default;
    ArbolAVL(const ArbolAVL&) = delete;
    ArbolAVL& operator=(const ArbolAVL&) = delete;
    ~ArbolAVL() { limpiar(); }

    void limpiar() { liberar(raiz); raiz = nullptr; n_ = 0; rot_ = 0; }
    void insertar(const std::string& clave, int valor) { raiz = ins(raiz, clave, valor); }
    bool buscar(const std::string& clave, int& valor) const {
        const Nodo* n = raiz;
        while (n) {
            if (clave == n->clave) { valor = n->valor; return true; }
            n = clave < n->clave ? n->izq : n->der;
        }
        return false;
    }
    std::vector<int> porPrefijo(const std::string& p, size_t max = 10) const {
        std::vector<int> out;
        prefijo(raiz, p, out, max);
        return out;
    }
    int altura() const { return alt(raiz); }
    size_t tamano() const { return n_; }
    long long rotaciones() const { return rot_; }
};

// ============================================================================
//  MAX-HEAP (monticulo binario en arreglo)
//  construir: O(n) (heapify de Floyd) | insertar / extraerMax: O(log n)
//  Top-k de n elementos: O(n + k log n)  (mejor que ordenar todo: O(n log n))
// ============================================================================
struct ParConteo { int clave; long long cantidad; };
struct MenorConteo {
    bool operator()(const ParConteo& a, const ParConteo& b) const { return a.cantidad < b.cantidad; }
};

template <class T, class Menor>
class MaxHeap {
    std::vector<T> a;
    Menor lt;
    void subir(size_t i) {
        while (i > 0) {
            size_t p = (i - 1) / 2;
            if (!lt(a[p], a[i])) break;
            std::swap(a[p], a[i]);
            i = p;
        }
    }
    void bajar(size_t i) {
        const size_t n = a.size();
        for (;;) {
            size_t l = 2 * i + 1, r = l + 1, m = i;
            if (l < n && lt(a[m], a[l])) m = l;
            if (r < n && lt(a[m], a[r])) m = r;
            if (m == i) break;
            std::swap(a[i], a[m]);
            i = m;
        }
    }
public:
    explicit MaxHeap(Menor m = Menor()) : lt(m) {}
    void construir(std::vector<T> v) {
        a = std::move(v);
        for (int i = static_cast<int>(a.size()) / 2 - 1; i >= 0; i--) bajar(static_cast<size_t>(i));
    }
    void insertar(const T& x) { a.push_back(x); subir(a.size() - 1); }
    bool extraerMax(T& salida) {
        if (a.empty()) return false;
        salida = a[0];
        a[0] = a.back();
        a.pop_back();
        if (!a.empty()) bajar(0);
        return true;
    }
    size_t tamano() const { return a.size(); }
};

// MinHeap: insertar y extraerMin O(log n), construir O(n), espacio O(n).
// El invariante padre <= hijos se conserva al subir/bajar cada elemento.
template <class T, class Mayor>
class MinHeap {
    std::vector<T> a; Mayor gt;
    void subir(size_t i) { while (i) { size_t p=(i-1)/2; if (!gt(a[p],a[i])) break; std::swap(a[p],a[i]); i=p; } }
    void bajar(size_t i) { size_t n=a.size(); for (;;) { size_t l=2*i+1,r=l+1,m=i; if(l<n&&gt(a[m],a[l]))m=l; if(r<n&&gt(a[m],a[r]))m=r; if(m==i)break; std::swap(a[i],a[m]); i=m; } }
public:
    explicit MinHeap(Mayor g=Mayor()):gt(g){}
    void construir(std::vector<T> v) { a=std::move(v); for(int i=(int)a.size()/2-1;i>=0;--i)bajar((size_t)i); }
    void insertar(const T& x) { a.push_back(x); subir(a.size()-1); }
    bool extraerMin(T& x) { if(a.empty())return false; x=a[0]; a[0]=a.back(); a.pop_back(); if(!a.empty())bajar(0); return true; }
    size_t tamano() const { return a.size(); }
};

// ============================================================================
//  ORDENAMIENTO: MergeSort (estable, O(n) memoria extra) vs QuickSort (in situ)
//  Ambos devuelven Metricas (comparaciones, movimientos, ms) para el informe.
// ============================================================================
template <class T, class Menor>
void mergeSortRec(std::vector<T>& v, std::vector<T>& tmp, int lo, int hi, Menor& lt, Metricas& m) {
    if (lo >= hi) return;
    const int mid = lo + (hi - lo) / 2;
    mergeSortRec(v, tmp, lo, mid, lt, m);
    mergeSortRec(v, tmp, mid + 1, hi, lt, m);
    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        m.comparaciones++;
        tmp[static_cast<size_t>(k++)] = lt(v[static_cast<size_t>(j)], v[static_cast<size_t>(i)])
                                            ? v[static_cast<size_t>(j++)] : v[static_cast<size_t>(i++)];
        m.movimientos++;
    }
    while (i <= mid) { tmp[static_cast<size_t>(k++)] = v[static_cast<size_t>(i++)]; m.movimientos++; }
    while (j <= hi)  { tmp[static_cast<size_t>(k++)] = v[static_cast<size_t>(j++)]; m.movimientos++; }
    for (k = lo; k <= hi; k++) v[static_cast<size_t>(k)] = tmp[static_cast<size_t>(k)];
}

template <class T, class Menor>
Metricas mergeSort(std::vector<T>& v, Menor lt) {
    Metricas m;
    Cronometro c;
    if (v.size() > 1) {
        std::vector<T> tmp(v.size());
        mergeSortRec(v, tmp, 0, static_cast<int>(v.size()) - 1, lt, m);
    }
    m.ms = c.ms();
    return m;
}

template <class T, class Menor>
void quickSortRec(std::vector<T>& a, int lo, int hi, Menor& lt, Metricas& m) {
    auto menor = [&](const T& x, const T& y) { m.comparaciones++; return lt(x, y); };
    while (lo < hi) {
        const T p = a[static_cast<size_t>(lo + (hi - lo) / 2)];     // pivote central
        int i = lo, j = hi;
        while (i <= j) {
            while (menor(a[static_cast<size_t>(i)], p)) i++;
            while (menor(p, a[static_cast<size_t>(j)])) j--;
            if (i <= j) { std::swap(a[static_cast<size_t>(i)], a[static_cast<size_t>(j)]); m.movimientos++; i++; j--; }
        }
        // recursion solo sobre la mitad menor: pila O(log n) garantizada
        if (j - lo < hi - i) { quickSortRec(a, lo, j, lt, m); lo = i; }
        else                 { quickSortRec(a, i, hi, lt, m); hi = j; }
    }
}

template <class T, class Menor>
Metricas quickSort(std::vector<T>& v, Menor lt) {
    Metricas m;
    Cronometro c;
    if (v.size() > 1) quickSortRec(v, 0, static_cast<int>(v.size()) - 1, lt, m);
    m.ms = c.ms();
    return m;
}

// Busqueda binaria: primer indice i tal que !lt(v[i], clave).  O(log n)
template <class Vec, class Clave, class Menor>
int limiteInferior(const Vec& v, const Clave& clave, Menor lt) {
    int lo = 0, hi = static_cast<int>(v.size());
    while (lo < hi) {
        const int mid = lo + (hi - lo) / 2;
        if (lt(v[static_cast<size_t>(mid)], clave)) lo = mid + 1; else hi = mid;
    }
    return lo;
}

// ============================================================================
//  VUELTO OPTIMO (montos en centimos)
//   - Voraz: O(d). Optimo solo si el sistema monetario es canonico.
//   - PD:    O(n*V). Optimo para cualquier sistema (minimo de piezas).
// ============================================================================
struct PiezaVuelto { int valor; int cantidad; };
struct ResultadoVuelto {
    std::vector<PiezaVuelto> piezas;
    int totalPiezas = 0;
    bool exacto = false;       // true si el monto se pudo entregar completo
    double ms = 0.0;
};

inline ResultadoVuelto vueltoVoraz(int monto, std::vector<int> den) {
    ResultadoVuelto r;
    Cronometro c;
    std::sort(den.begin(), den.end(), std::greater<int>());
    for (int d : den)
        if (d > 0 && monto >= d) {
            r.piezas.push_back({d, monto / d});
            r.totalPiezas += monto / d;
            monto %= d;
        }
    r.exacto = (monto == 0);
    r.ms = c.ms();
    return r;
}

inline ResultadoVuelto vueltoDP(int monto, const std::vector<int>& den) {
    ResultadoVuelto r;
    Cronometro c;
    if (monto < 0) return r;
    const int INF = INT_MAX / 2;
    std::vector<int> minPiezas(static_cast<size_t>(monto) + 1, INF), ultima(static_cast<size_t>(monto) + 1, 0);
    minPiezas[0] = 0;
    for (int v = 1; v <= monto; v++)
        for (int d : den)
            if (d > 0 && d <= v && minPiezas[static_cast<size_t>(v - d)] + 1 < minPiezas[static_cast<size_t>(v)]) {
                minPiezas[static_cast<size_t>(v)] = minPiezas[static_cast<size_t>(v - d)] + 1;
                ultima[static_cast<size_t>(v)] = d;
            }
    if (minPiezas[static_cast<size_t>(monto)] < INF) {
        std::map<int, int, std::greater<int>> cuenta;
        for (int v = monto; v > 0; v -= ultima[static_cast<size_t>(v)]) cuenta[ultima[static_cast<size_t>(v)]]++;
        for (const auto& kv : cuenta) r.piezas.push_back({kv.first, kv.second});
        r.totalPiezas = minPiezas[static_cast<size_t>(monto)];
        r.exacto = true;
    }
    r.ms = c.ms();
    return r;
}

// ============================================================================
//  SUMA PREFIJA: p[i] = v[0] + ... + v[i-1].  Construccion O(n), consulta O(1)
// ============================================================================
inline std::vector<double> sumaPrefija(const std::vector<double>& v) {
    std::vector<double> p(v.size() + 1, 0.0);
    for (size_t i = 0; i < v.size(); i++) p[i + 1] = p[i] + v[i];
    return p;
}
inline double sumaRango(const std::vector<double>& p, int i, int j) {   // suma de v[i..j]
    return p[static_cast<size_t>(j) + 1] - p[static_cast<size_t>(i)];
}
