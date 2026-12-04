// ============================================================================
//  producto.h  -  Producto + Inventario (CRUD, indices Hash/AVL/binaria, alertas)
// ============================================================================
#pragma once
#include "algoritmos.h"
#include <cstring>
#include <string>
#include <vector>

struct Producto {
    int    id;
    char   nombre[100];
    double precio;            // soles, IGV incluido
    int    stock;
    char   categoria[50];
    char   codigoBarras[20];
    int    vencimiento;       // YYYYMMDD
    int    stockMin;          // umbral de alerta de stock minimo
};

enum Criterio { POR_NOMBRE = 0, POR_PRECIO, POR_STOCK, POR_VENCIMIENTO };
const char* nombreCriterio(Criterio c);

struct ResultadoOrden { Metricas merge, quick; };

class Inventario {
public:
    std::vector<Producto> productos;

    Inventario() : porCodigo(256), porId(256) {}

    // --- persistencia (datos.dat, binario) ---
    void sembrar(int hoy);                         // catalogo inicial de 30 productos
    bool cargar(const char* ruta);
    bool guardar(const char* ruta) const;

    // --- CRUD ---
    int  agregar(const Producto& p, bool indexar = true);   // devuelve el indice
    bool eliminar(int id);
    bool reponerStock(int id, int cantidad);
    void reindexar();                              // O(n log n)

    // --- busquedas ---
    int indicePorCodigo(const std::string& cb) const;       // Hash          O(1)
    int indicePorId(int id) const;                          // Hash          O(1)
    int indicePorNombre(const std::string& nombre) const;   // AVL           O(log n)
    int indicePorNombreBinaria(const std::string& nombre) const; // bisecc.  O(log n)
    std::vector<int> autocompletar(const std::string& prefijo, size_t max = 10) const; // bisecc. + scan
    std::vector<int> autocompletarAVL(const std::string& prefijo, size_t max = 10) const;

    // --- alertas ---
    std::vector<int> alertasStock() const;                   // stock <= minimo
    std::vector<int> porVencer(int hoy, int dias) const;     // vence en <= dias (incluye vencidos)

    // --- ordenamiento (ejecuta MergeSort y QuickSort y compara) ---
    ResultadoOrden ordenar(Criterio c, std::vector<int>& vista, bool descendente = false) const;

    const ArbolAVL&  arbol() const { return porNombre; }
    const TablaHash& tabla() const { return porCodigo; }

private:
    TablaHash porCodigo, porId;
    ArbolAVL porNombre;
    std::vector<int> ordenNombre;     // indices ordenados alfabeticamente (para busqueda binaria)
};

// Genera n productos aleatorios (para las pruebas de rendimiento).
void generarAleatorio(Inventario& inv, int n, int hoy, unsigned semilla, bool indexar);

// Laboratorio de algoritmos: devuelven texto listo para el informe.
std::string labBusquedas(int hoy);
std::string labOrdenamientos(int hoy);
