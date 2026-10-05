#include "producto.h"
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <random>

const char* nombreCriterio(Criterio c) {
    switch (c) {
        case POR_NOMBRE:      return "Nombre";
        case POR_PRECIO:      return "Precio";
        case POR_STOCK:       return "Stock";
        case POR_VENCIMIENTO: return "Vencimiento";
    }
    return "?";
}

static void copiar(char* destino, size_t cap, const std::string& s) {
    std::strncpy(destino, s.c_str(), cap - 1);
    destino[cap - 1] = '\0';
}

// ------------------------------------------------------------------ catalogo
void Inventario::sembrar(int hoy) {
    struct Fila { int id; const char* nombre; const char* cat; double precio; int stock; int minimo; int dias; };
    static const Fila filas[] = {
        { 1, "Leche entera 1 L",        "Lacteos",    5.20, 40, 10,  20}, { 2, "Pan frances (bolsa)",    "Panaderia",  8.00, 30, 10,   2},
        { 3, "Arroz extra 1 kg",        "Abarrotes",  4.50, 80, 20, 300}, { 4, "Azucar rubia 1 kg",      "Abarrotes",  4.20, 60, 15, 400},
        { 5, "Aceite vegetal 1 L",      "Abarrotes", 10.90, 35, 10, 250}, { 6, "Pollo entero 1 kg",      "Carnes",    12.50, 25,  8,   4},
        { 7, "Tomate 1 kg",             "Verduras",   4.50, 50, 12,   6}, { 8, "Fideos spaghetti 500 g", "Abarrotes",  3.80, 70, 20, 500},
        { 9, "Atun en lata",            "Conservas",  6.50, 55, 15, 700}, {10, "Gaseosa 2 L",            "Bebidas",    9.50, 45, 12, 120},
        {11, "Yogurt vainilla 1 L",     "Lacteos",    7.90,  8, 10,  12}, {12, "Queso fresco 250 g",     "Lacteos",    9.80, 18,  6,   9},
        {13, "Mantequilla 200 g",       "Lacteos",    7.50, 22,  6,  60}, {14, "Huevos (docena)",        "Abarrotes",  9.00, 40, 10,  14},
        {15, "Papa blanca 1 kg",        "Verduras",   3.20, 90, 20,  10}, {16, "Cebolla roja 1 kg",      "Verduras",   3.50, 75, 15,  14},
        {17, "Platano de seda 1 kg",    "Frutas",     3.90, 60, 12,   5}, {18, "Manzana 1 kg",           "Frutas",     6.90,  6, 10,  18},
        {19, "Detergente 900 g",        "Limpieza",  14.50, 30,  8, 900}, {20, "Papel higienico x4",     "Limpieza",   8.90, 50, 15,1000},
        {21, "Jabon de tocador",        "Aseo",       2.50,100, 30, 800}, {22, "Shampoo 400 ml",         "Aseo",      16.90, 20,  6, 700},
        {23, "Galletas de soda",        "Galletas",   2.20,120, 30, 180}, {24, "Chocolate en barra",     "Golosinas",  3.50, 90, 25, 220},
        {25, "Cafe instantaneo 200 g",  "Abarrotes", 18.90, 15,  5, 400}, {26, "Avena en hojuelas 400 g","Abarrotes",  4.80,  4,  8, 300},
        {27, "Agua mineral 625 ml",     "Bebidas",    1.80,150, 40, 365}, {28, "Cerveza lata 473 ml",    "Bebidas",    4.50, 80, 24, 200},
        {29, "Jamon de pavo 200 g",     "Embutidos",  8.50, 14,  5,   3}, {30, "Salchicha 500 g",        "Embutidos", 11.90,  3,  6,  25},
    };
    productos.clear();
    for (const Fila& f : filas) {
        Producto p;
        std::memset(&p, 0, sizeof(p));
        p.id = f.id;
        copiar(p.nombre, sizeof(p.nombre), f.nombre);
        copiar(p.categoria, sizeof(p.categoria), f.cat);
        char cb[20];
        std::snprintf(cb, sizeof(cb), "775%010d", f.id);   // EAN-13 ficticio
        copiar(p.codigoBarras, sizeof(p.codigoBarras), cb);
        p.precio = f.precio;
        p.stock = f.stock;
        p.stockMin = f.minimo;
        p.vencimiento = sumarDias(hoy, f.dias);
        productos.push_back(p);
    }
    reindexar();
}

// --------------------------------------------------------------- persistencia
namespace {
    struct Cabecera { char magia[4]; int version; int cantidad; };
}

bool Inventario::guardar(const char* ruta) const {
    FILE* f = std::fopen(ruta, "wb");
    if (!f) return false;
    Cabecera h = {{'S', 'M', 'V', '1'}, 1, static_cast<int>(productos.size())};
    bool ok = std::fwrite(&h, sizeof(h), 1, f) == 1;
    if (ok && !productos.empty())
        ok = std::fwrite(productos.data(), sizeof(Producto), productos.size(), f) == productos.size();
    std::fclose(f);
    return ok;
}

bool Inventario::cargar(const char* ruta) {
    FILE* f = std::fopen(ruta, "rb");
    if (!f) return false;
    Cabecera h;
    bool ok = std::fread(&h, sizeof(h), 1, f) == 1 && std::memcmp(h.magia, "SMV1", 4) == 0 &&
              h.version == 1 && h.cantidad >= 0 && h.cantidad <= 5000000;
    std::vector<Producto> leidos;
    if (ok) {
        leidos.resize(static_cast<size_t>(h.cantidad));
        if (h.cantidad > 0)
            ok = std::fread(leidos.data(), sizeof(Producto), leidos.size(), f) == leidos.size();
    }
    std::fclose(f);
    if (!ok) return false;
    productos.swap(leidos);
    for (Producto& p : productos) {                  // blindaje ante archivos corruptos
        p.nombre[sizeof(p.nombre) - 1] = '\0';
        p.categoria[sizeof(p.categoria) - 1] = '\0';
        p.codigoBarras[sizeof(p.codigoBarras) - 1] = '\0';
    }
    reindexar();
    return true;
}

// ------------------------------------------------------------------- indices
void Inventario::reindexar() {
    porCodigo.limpiar();
    porId.limpiar();
    porNombre.limpiar();
    const int n = static_cast<int>(productos.size());
    std::vector<std::string> claves(static_cast<size_t>(n));
    ordenNombre.resize(static_cast<size_t>(n));
    for (int i = 0; i < n; i++) {
        const Producto& p = productos[static_cast<size_t>(i)];
        claves[static_cast<size_t>(i)] = aMinusculas(p.nombre);
        porCodigo.insertar(p.codigoBarras, i);
        porId.insertar(std::to_string(p.id), i);
        porNombre.insertar(claves[static_cast<size_t>(i)], i);
        ordenNombre[static_cast<size_t>(i)] = i;
    }
    mergeSort(ordenNombre, [&](int a, int b) { return claves[static_cast<size_t>(a)] < claves[static_cast<size_t>(b)]; });
}

int Inventario::agregar(const Producto& p, bool indexar) {
    productos.push_back(p);
    const int i = static_cast<int>(productos.size()) - 1;
    if (indexar) {
        porCodigo.insertar(p.codigoBarras, i);
        porId.insertar(std::to_string(p.id), i);
        const std::string k = aMinusculas(p.nombre);
        porNombre.insertar(k, i);
        const int pos = limiteInferior(ordenNombre, k, [&](int a, const std::string& clave) {
            return aMinusculas(productos[static_cast<size_t>(a)].nombre) < clave; });
        ordenNombre.insert(ordenNombre.begin() + pos, i);
    }
    return i;
}

bool Inventario::eliminar(int id) {
    const int i = indicePorId(id);
    if (i < 0) return false;
    productos.erase(productos.begin() + i);
    reindexar();
    return true;
}

bool Inventario::reponerStock(int id, int cantidad) {
    const int i = indicePorId(id);
    if (i < 0 || cantidad <= 0) return false;
    productos[static_cast<size_t>(i)].stock += cantidad;
    return true;
}

int Inventario::indicePorCodigo(const std::string& cb) const { int v; return porCodigo.buscar(cb, v) ? v : -1; }
int Inventario::indicePorId(int id) const { int v; return porId.buscar(std::to_string(id), v) ? v : -1; }
int Inventario::indicePorNombre(const std::string& nombre) const {
    int v;
    return porNombre.buscar(aMinusculas(nombre), v) ? v : -1;
}

int Inventario::indicePorNombreBinaria(const std::string& nombre) const {
    const std::string k = aMinusculas(nombre);
    const int pos = limiteInferior(ordenNombre, k, [&](int a, const std::string& clave) {
        return aMinusculas(productos[static_cast<size_t>(a)].nombre) < clave; });
    if (pos < static_cast<int>(ordenNombre.size()) &&
        aMinusculas(productos[static_cast<size_t>(ordenNombre[static_cast<size_t>(pos)])].nombre) == k)
        return ordenNombre[static_cast<size_t>(pos)];
    return -1;
}

std::vector<int> Inventario::autocompletar(const std::string& prefijo, size_t max) const {
    std::vector<int> out;
    const std::string k = aMinusculas(prefijo);
    if (k.empty()) return out;
    int pos = limiteInferior(ordenNombre, k, [&](int a, const std::string& clave) {
        return aMinusculas(productos[static_cast<size_t>(a)].nombre) < clave; });   // O(log n)
    for (; pos < static_cast<int>(ordenNombre.size()) && out.size() < max; pos++) {  // O(k)
        const int idx = ordenNombre[static_cast<size_t>(pos)];
        if (!empiezaCon(aMinusculas(productos[static_cast<size_t>(idx)].nombre), k)) break;
        out.push_back(idx);
    }
    return out;
}

std::vector<int> Inventario::autocompletarAVL(const std::string& prefijo, size_t max) const {
    const std::string k = aMinusculas(prefijo);
    return k.empty() ? std::vector<int>() : porNombre.porPrefijo(k, max);
}

// -------------------------------------------------------------------- alertas
std::vector<int> Inventario::alertasStock() const {
    std::vector<int> r;
    for (int i = 0; i < static_cast<int>(productos.size()); i++)
        if (productos[static_cast<size_t>(i)].stock <= productos[static_cast<size_t>(i)].stockMin) r.push_back(i);
    return r;
}

std::vector<int> Inventario::porVencer(int hoy, int dias) const {
    std::vector<int> r;
    for (int i = 0; i < static_cast<int>(productos.size()); i++)
        if (diferenciaDias(hoy, productos[static_cast<size_t>(i)].vencimiento) <= dias) r.push_back(i);
    return r;
}

// --------------------------------------------------------------- ordenamiento
ResultadoOrden Inventario::ordenar(Criterio c, std::vector<int>& vista, bool desc) const {
    auto menor = [&](int x, int y) {
        const Producto& a = productos[static_cast<size_t>(x)];
        const Producto& b = productos[static_cast<size_t>(y)];
        int cmp = 0;
        switch (c) {
            case POR_NOMBRE:      cmp = std::strcmp(a.nombre, b.nombre); break;
            case POR_PRECIO:      cmp = (a.precio < b.precio) ? -1 : (a.precio > b.precio ? 1 : 0); break;
            case POR_STOCK:       cmp = (a.stock < b.stock) ? -1 : (a.stock > b.stock ? 1 : 0); break;
            case POR_VENCIMIENTO: cmp = (a.vencimiento < b.vencimiento) ? -1 : (a.vencimiento > b.vencimiento ? 1 : 0); break;
        }
        return desc ? cmp > 0 : cmp < 0;
    };
    std::vector<int> a(productos.size());
    std::iota(a.begin(), a.end(), 0);
    std::vector<int> b = a;
    ResultadoOrden r;
    r.quick = quickSort(a, menor);
    r.merge = mergeSort(b, menor);
    vista = b;                                       // MergeSort es estable
    return r;
}

// ================================================================ laboratorio
void generarAleatorio(Inventario& inv, int n, int hoy, unsigned semilla, bool indexar) {
    static const char* palabras[] = {"Arroz", "Leche", "Pan", "Aceite", "Fideos", "Atun", "Queso", "Jugo", "Cafe",
                                     "Galleta", "Yogurt", "Harina", "Sal", "Mermelada", "Cereal", "Te"};
    std::mt19937 gen(semilla);
    std::uniform_int_distribution<int> dPal(0, 15), dPrecio(50, 4000), dStock(0, 500), dVenc(-5, 720);
    inv.productos.clear();
    inv.productos.reserve(static_cast<size_t>(n));
    for (int i = 1; i <= n; i++) {
        Producto p;
        std::memset(&p, 0, sizeof(p));
        p.id = i;
        copiar(p.nombre, sizeof(p.nombre), std::string(palabras[dPal(gen)]) + " " + std::to_string(i));
        copiar(p.categoria, sizeof(p.categoria), "General");
        std::string cod = std::to_string((static_cast<unsigned long long>(i) * 2654435761ULL) % 10000000000ULL);
        cod = "775" + std::string(10 - cod.size(), '0') + cod;                  // 13 digitos, unico por id
        copiar(p.codigoBarras, sizeof(p.codigoBarras), cod);
        p.precio = dPrecio(gen) / 10.0;
        p.stock = dStock(gen);
        p.stockMin = 20;
        p.vencimiento = sumarDias(hoy, dVenc(gen));
        inv.agregar(p, false);
    }
    if (indexar) inv.reindexar();
}

static bool igualMin(const char* a, const std::string& minusc) {      // compara sin crear strings
    size_t i = 0;
    for (; a[i] && i < minusc.size(); i++)
        if (std::tolower(static_cast<unsigned char>(a[i])) != static_cast<unsigned char>(minusc[i])) return false;
    return a[i] == '\0' && i == minusc.size();
}

std::string labBusquedas(int hoy) {
    const int N = 10000, Q = 20000;
    Inventario inv;
    Cronometro tc;
    generarAleatorio(inv, N, hoy, 2026, true);
    const double tConstruccion = tc.ms();

    std::mt19937 gen(99);
    std::uniform_int_distribution<int> d(0, N - 1);
    std::vector<std::string> codigos, nombres;
    for (int i = 0; i < Q; i++) {
        const Producto& p = inv.productos[static_cast<size_t>(d(gen))];
        codigos.push_back(p.codigoBarras);
        nombres.push_back(aMinusculas(p.nombre));
    }
    long long suma = 0;
    Cronometro c1;
    for (const auto& c : codigos) suma += inv.indicePorCodigo(c);
    const double tHash = c1.ms();

    Cronometro c2;
    for (const auto& c : codigos) {
        int r = -1;
        for (int j = 0; j < N; j++) if (std::strcmp(inv.productos[static_cast<size_t>(j)].codigoBarras, c.c_str()) == 0) { r = j; break; }
        suma += r;
    }
    const double tLinCod = c2.ms();

    Cronometro c3;
    for (const auto& s : nombres) suma += inv.indicePorNombre(s);
    const double tAVL = c3.ms();

    Cronometro c4;
    for (const auto& s : nombres) suma += inv.indicePorNombreBinaria(s);
    const double tBin = c4.ms();

    Cronometro c5;
    for (const auto& s : nombres) {
        int r = -1;
        for (int j = 0; j < N; j++) if (igualMin(inv.productos[static_cast<size_t>(j)].nombre, s)) { r = j; break; }
        suma += r;
    }
    const double tLinNom = c5.ms();

    std::string o = formatear("=== BUSQUEDAS: %d productos, %d consultas cada una ===\n", N, Q);
    o += formatear("Construccion de indices (hash + AVL + orden): %.2f ms\n\n", tConstruccion);
    o += formatear("%-34s %10s %12s\n", "Algoritmo", "Total (ms)", "us/consulta");
    auto fila = [&](const char* nom, double t) { o += formatear("%-34s %10.3f %12.4f\n", nom, t, t * 1000.0 / Q); };
    fila("Codigo: Tabla Hash  O(1)", tHash);
    fila("Codigo: Lineal  O(n)", tLinCod);
    fila("Nombre: AVL  O(log n)", tAVL);
    fila("Nombre: Binaria  O(log n)", tBin);
    fila("Nombre: Lineal  O(n)", tLinNom);
    o += formatear("\nRazon lineal/hash   = %.0fx\nRazon lineal/AVL    = %.0fx\n", tLinCod / (tHash > 0 ? tHash : 1e-6), tLinNom / (tAVL > 0 ? tAVL : 1e-6));
    int lg = 0;
    while ((1 << lg) < N) lg++;
    o += formatear("\nHash: %d elementos en %d cubetas, cadena maxima = %d\n", static_cast<int>(inv.tabla().tamano()),
                   static_cast<int>(inv.tabla().cubetas()), inv.tabla().maxCadena());
    o += formatear("AVL : altura = %d (log2 n = %d, cota 1.44*log2 n = %.1f), rotaciones = %d\n",
                   inv.arbol().altura(), lg, 1.44 * lg, static_cast<int>(inv.arbol().rotaciones()));
    o += formatear("(checksum %d)\n\n", static_cast<int>(suma % 1000));
    return o;
}

std::string labOrdenamientos(int hoy) {
    const int N = 50000;
    Inventario inv;
    generarAleatorio(inv, N, hoy, 7, false);
    std::string o = formatear("=== ORDENAMIENTO: MergeSort vs QuickSort, n = %d productos aleatorios ===\n", N);
    o += formatear("%-12s | %12s %12s %9s | %12s %12s %9s\n", "Criterio", "Merge comp.", "Merge mov.", "Merge ms",
                   "Quick comp.", "Quick mov.", "Quick ms");
    const Criterio crit[] = {POR_PRECIO, POR_STOCK, POR_VENCIMIENTO, POR_NOMBRE};
    for (Criterio c : crit) {
        std::vector<int> vista;
        ResultadoOrden r = inv.ordenar(c, vista, false);
        o += formatear("%-12s | %12d %12d %9.2f | %12d %12d %9.2f\n", nombreCriterio(c),
                       static_cast<int>(r.merge.comparaciones), static_cast<int>(r.merge.movimientos), r.merge.ms,
                       static_cast<int>(r.quick.comparaciones), static_cast<int>(r.quick.movimientos), r.quick.ms);
    }
    o += formatear("\nn*log2(n) = %.0f  (cota teorica de comparaciones)\n", N * 15.6096);
    o += "MergeSort: estable, memoria extra O(n), siempre O(n log n).\n";
    o += "QuickSort: in situ (pila O(log n)), O(n log n) promedio, O(n^2) peor caso.\n\n";
    return o;
}
