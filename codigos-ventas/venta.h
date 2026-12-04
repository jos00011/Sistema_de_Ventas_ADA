// ============================================================================
//  venta.h  -  Carrito, promociones (voraz), pagos, vuelto, persistencia,
//              ticket y reportes del dia.
// ============================================================================
#pragma once
#include "producto.h"
#include <string>
#include <vector>

constexpr int IGV_PORC = 18;
constexpr const char* ARCHIVO_PRODUCTOS = "datos.dat";
constexpr const char* ARCHIVO_VENTAS    = "ventas.dat";
constexpr const char* ARCHIVO_CLIENTES  = "clientes.dat";

struct ItemVenta {
    int    idProducto;
    int    cantidad;
    double subtotal;
};

struct Venta {
    int       idVenta;
    ItemVenta items[100];
    int       numItems;
    double    total;
    char      fecha[20];      // "YYYY-MM-DD HH:MM:SS"
    int       idCliente;
    int       tipoPago;
};

enum TipoPago { PAGO_EFECTIVO = 0, PAGO_TARJETA, PAGO_YAPE_PLIN, PAGO_CREDITO };
const char* nombreTipoPago(int tipo);

// ---- clientes (historial para validar el credito) ----
struct Cliente {
    int    id;
    char   nombre[40];
    double limite;            // linea de credito
    double deuda;             // saldo pendiente
    int    pagosATiempo;
    int    moras;
};
std::vector<Cliente>& listaClientes();
bool cargarClientes(const char* ruta = ARCHIVO_CLIENTES);
bool guardarClientes(const char* ruta = ARCHIVO_CLIENTES);
std::string nombreProductoSeguro(const Inventario& inv, int id);
const Cliente* buscarCliente(int id);
// Regla: puntaje = pagosATiempo - 3*moras >= 5 y deuda + compra <= limite.
bool validarCredito(const Cliente& c, long long totalCentimos, std::string& motivo);

// ---- carrito (vector dinamico) ----
class Carrito {
public:
    std::vector<ItemVenta> items;
    bool agregar(const Inventario& inv, int indice, int cantidad, std::string& error);  // valida stock
    void quitar(int pos);
    void vaciar() { items.clear(); }
    int  unidades() const;
};

// ---- totales y promociones (todo en centimos enteros) ----
struct DetalleDescuento { std::string descripcion; int veces; long long montoC; };
struct Totales {
    long long subtotalC = 0;      // suma de precios de lista
    long long promocionesC = 0;   // ahorro por 3x2 y combos (voraz)
    long long volumenC = 0;       // 5 % si el neto >= S/ 100.00
    long long descuentosC = 0;    // promociones + volumen
    long long totalC = 0;
    long long baseC = 0;          // base imponible (total / 1.18)
    long long igvC = 0;           // IGV incluido
    std::vector<DetalleDescuento> detalle;
};
// Aplica en cada paso la promocion de mayor ahorro posible (estrategia voraz).
Totales calcularTotalVoraz(const Carrito& carrito, const Inventario& inv);

// ---- pago y vuelto ----
const std::vector<int>& denominaciones();          // centimos, de mayor a menor
struct ResultadoPago {
    bool ok = false;
    std::string mensaje;
    long long cobroC = 0;         // monto realmente cobrado
    long long vueltoC = 0;
    ResultadoVuelto dp, voraz;
};
// Efectivo: el total se trunca a multiplos de S/ 0.10 (Ley 29571, art. 44).
ResultadoPago calcularPago(int tipoPago, long long totalC, long long recibidoC);

// ---- cierre de la venta ----
std::string fechaHoraActual();
int hoyYmd();
// Valida stock, descuenta inventario (O(k)), guarda en ventas.dat y datos.dat.
bool finalizarVenta(Carrito& carrito, Inventario& inv, int tipoPago, int idCliente,
                    const Totales& t, Venta& salida, std::string& error);
std::string generarTicket(const Venta& v, const Inventario& inv, const Totales& t, int tipoPago,
                          long long cobroC, long long recibidoC, long long vueltoC);
std::vector<Venta> cargarVentas(const char* ruta);
std::string reporteDelDia(const Inventario& inv, const char* rutaVentas, int hoy);

// ---- laboratorio ----
std::string labVuelto();
std::string labTopVendidos();
