// Complejidad: carrito O(k), reportes O(n + p log p); espacio O(n+p). Sílabo ADA semanas 7-10: estructuras, búsqueda y optimización voraz. Correctitud: se valida stock e inventario antes de consultar o modificar.
#include "venta.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <random>

// ------------------------------------------------------------------- pagos
const char* nombreTipoPago(int tipo) {
    switch (tipo) {
        case PAGO_EFECTIVO:  return "Efectivo";
        case PAGO_TARJETA:   return "Tarjeta";
        case PAGO_YAPE_PLIN: return "Yape/Plin";
        case PAGO_CREDITO:   return "Credito";
    }
    return "?";
}

// ----------------------------------------------------------------- clientes
std::vector<Cliente>& listaClientes() {
    static std::vector<Cliente> v;
    if (v.empty()) {
        Cliente c;
        auto add = [&](int id, const char* nom, double lim, double deu, int pat, int mor) {
            std::memset(&c, 0, sizeof(c));
            c.id = id;
            std::strncpy(c.nombre, nom, sizeof(c.nombre) - 1);
            c.limite = lim;
            c.deuda = deu;
            c.pagosATiempo = pat;
            c.moras = mor;
            v.push_back(c);
        };
        add(0, "Cliente general", 0.0,   0.0,   0, 0);
        add(1, "Juan Quispe",     500.0, 120.0, 14, 0);
        add(2, "Maria Mamani",    300.0, 280.0,  6, 2);
        add(3, "Carlos Condori",  800.0,   0.0,  2, 0);
        add(4, "Rosa Flores",    1000.0, 150.0, 20, 1);
    }
    return v;
}

const Cliente* buscarCliente(int id) {
    for (const Cliente& c : listaClientes()) if (c.id == id) return &c;
    return nullptr;
}

bool guardarClientes(const char* ruta) {
    FILE* f=std::fopen(ruta,"wb"); if(!f)return false;
    const char magia[4]={'S','M','C','1'}; const unsigned version=1; const unsigned cantidad=(unsigned)listaClientes().size();
    bool ok=std::fwrite(magia,1,4,f)==4 && std::fwrite(&version,sizeof(version),1,f)==1 && std::fwrite(&cantidad,sizeof(cantidad),1,f)==1;
    for(const Cliente& c:listaClientes()) if(ok) ok=std::fwrite(&c,sizeof(c),1,f)==1;
    if(std::fclose(f)!=0) ok=false;
    return ok;
}
bool cargarClientes(const char* ruta) {
    FILE* f=std::fopen(ruta,"rb"); if(!f){ listaClientes(); return guardarClientes(ruta); }
    char magia[4]; unsigned version=0,cantidad=0;
    bool ok=std::fread(magia,1,4,f)==4 && std::fread(&version,sizeof(version),1,f)==1 && std::fread(&cantidad,sizeof(cantidad),1,f)==1 && std::memcmp(magia,"SMC1",4)==0 && version==1 && cantidad<=10000;
    std::vector<Cliente> nuevos; Cliente c;
    for(unsigned i=0;ok&&i<cantidad;i++){ok=std::fread(&c,sizeof(c),1,f)==1; if(ok){c.nombre[sizeof(c.nombre)-1]='\0'; nuevos.push_back(c);}}
    if(std::fclose(f)!=0)ok=false;
    if(ok&&!nuevos.empty())listaClientes().swap(nuevos);
    return ok;
}
std::string nombreProductoSeguro(const Inventario& inv,int id) { int i=inv.indicePorId(id); return i>=0&&(size_t)i<inv.productos.size()?inv.productos[(size_t)i].nombre:"(producto eliminado)"; }

bool validarCredito(const Cliente& c, long long totalC, std::string& motivo) {
    if (c.id <= 0) { motivo = "El credito requiere un cliente registrado (ID > 0)."; return false; }
    const int puntaje = c.pagosATiempo - 3 * c.moras;
    if (puntaje < 5) {
        motivo = formatear("Historial insuficiente: puntaje %d (minimo 5). Pagos a tiempo %d, moras %d.",
                           puntaje, c.pagosATiempo, c.moras);
        return false;
    }
    const long long limiteC = std::llround(c.limite * 100.0), deudaC = std::llround(c.deuda * 100.0);
    if (deudaC + totalC > limiteC) {
        motivo = "Excede la linea de credito. Disponible: " + soles(limiteC - deudaC) + ".";
        return false;
    }
    motivo = formatear("Credito aprobado (puntaje %d). Disponible tras la compra: ", puntaje) +
             soles(limiteC - deudaC - totalC) + ".";
    return true;
}

// ------------------------------------------------------------------ carrito
bool Carrito::agregar(const Inventario& inv, int indice, int cantidad, std::string& error) {
    if (indice < 0 || indice >= static_cast<int>(inv.productos.size())) { error = "Producto invalido."; return false; }
    if (cantidad <= 0) { error = "La cantidad debe ser mayor que cero."; return false; }
    const Producto& p = inv.productos[static_cast<size_t>(indice)];
    int pos = -1;
    for (int i = 0; i < static_cast<int>(items.size()); i++)
        if (items[static_cast<size_t>(i)].idProducto == p.id) { pos = i; break; }
    const int enCarrito = pos >= 0 ? items[static_cast<size_t>(pos)].cantidad : 0;
    if (enCarrito + cantidad > p.stock) {
        error = formatear("Stock insuficiente de \"%s\": disponible %d, en carrito %d, solicitado %d.",
                          p.nombre, p.stock, enCarrito, cantidad);
        return false;
    }
    if (pos < 0 && items.size() >= 100) { error = "El carrito admite como maximo 100 productos distintos."; return false; }
    if (pos < 0) { items.push_back({p.id, 0, 0.0}); pos = static_cast<int>(items.size()) - 1; }
    ItemVenta& it = items[static_cast<size_t>(pos)];
    it.cantidad += cantidad;
    it.subtotal = std::llround(p.precio * 100.0) * it.cantidad / 100.0;
    return true;
}

void Carrito::quitar(int pos) {
    if (pos >= 0 && pos < static_cast<int>(items.size())) items.erase(items.begin() + pos);
}

int Carrito::unidades() const {
    int u = 0;
    for (const ItemVenta& it : items) u += it.cantidad;
    return u;
}

// ------------------------------------------------- promociones (voraz) y total
namespace {
    const int ID_LECHE = 1, ID_PAN = 2;                      // combo Leche + Pan: -10 %
    const int IDS_3X2[] = {1, 3, 8, 10, 27};                 // lleva 3, paga 2
    const long long UMBRAL_VOLUMEN_C = 10000;                // S/ 100.00
    const int PORC_VOLUMEN = 5, PORC_COMBO = 10;

    bool es3x2(int id) { for (int x : IDS_3X2) if (x == id) return true; return false; }

    struct LineaPromo { int idx; int id; long long precioC; int resto; };

    void acumular(std::vector<DetalleDescuento>& v, const std::string& desc, long long monto) {
        for (DetalleDescuento& d : v)
            if (d.descripcion == desc) { d.veces++; d.montoC += monto; return; }
        v.push_back({desc, 1, monto});
    }
}

Totales calcularTotalVoraz(const Carrito& carrito, const Inventario& inv) {
    Totales t;
    std::vector<LineaPromo> ls;
    for (const ItemVenta& it : carrito.items) {
        const int idx = inv.indicePorId(it.idProducto);                       // O(1)
        if (idx < 0 || static_cast<size_t>(idx) >= inv.productos.size()) continue;
        const long long pc = std::llround(inv.productos[static_cast<size_t>(idx)].precio * 100.0);
        t.subtotalC += pc * it.cantidad;
        ls.push_back({idx, it.idProducto, pc, it.cantidad});
    }
    int iLeche = -1, iPan = -1;
    for (int i = 0; i < static_cast<int>(ls.size()); i++) {
        if (ls[static_cast<size_t>(i)].id == ID_LECHE) iLeche = i;
        if (ls[static_cast<size_t>(i)].id == ID_PAN) iPan = i;
    }

    // Voraz: en cada iteracion se aplica la oferta factible de mayor ahorro.
    // Cada aplicacion consume unidades, asi que termina en O(U) pasos de costo O(P).
    for (;;) {
        long long mejor = 0;
        int tipo = 0, quien = -1;
        for (int i = 0; i < static_cast<int>(ls.size()); i++) {
            const LineaPromo& l = ls[static_cast<size_t>(i)];
            if (es3x2(l.id) && l.resto >= 3 && l.precioC > mejor) { mejor = l.precioC; tipo = 1; quien = i; }
        }
        if (iLeche >= 0 && iPan >= 0 && ls[static_cast<size_t>(iLeche)].resto >= 1 && ls[static_cast<size_t>(iPan)].resto >= 1) {
            const long long a = ((ls[static_cast<size_t>(iLeche)].precioC + ls[static_cast<size_t>(iPan)].precioC) * PORC_COMBO + 50) / 100;
            if (a > mejor) { mejor = a; tipo = 2; }
        }
        if (mejor <= 0) break;
        if (tipo == 1) {
            ls[static_cast<size_t>(quien)].resto -= 3;
            acumular(t.detalle, std::string("Promo 3x2: ") + inv.productos[static_cast<size_t>(ls[static_cast<size_t>(quien)].idx)].nombre, mejor);
        } else {
            ls[static_cast<size_t>(iLeche)].resto -= 1;
            ls[static_cast<size_t>(iPan)].resto -= 1;
            acumular(t.detalle, "Combo Leche + Pan (-10%)", mejor);
        }
        t.promocionesC += mejor;
    }

    const long long neto = t.subtotalC - t.promocionesC;
    if (neto >= UMBRAL_VOLUMEN_C) {
        t.volumenC = (PORC_VOLUMEN * neto + 50) / 100;
        t.detalle.push_back({"Descuento por volumen 5% (>= S/ 100.00)", 1, t.volumenC});
    }
    t.descuentosC = t.promocionesC + t.volumenC;
    t.totalC = t.subtotalC - t.descuentosC;
    const long long divisor = 100 + IGV_PORC;                // 118
    t.baseC = (100 * t.totalC + divisor / 2) / divisor;
    t.igvC = t.totalC - t.baseC;
    return t;
}

// ----------------------------------------------------------------- vuelto
const std::vector<int>& denominaciones() {
    static const std::vector<int> d = {20000, 10000, 5000, 2000, 1000, 500, 200, 100, 50, 20, 10};
    return d;
}

ResultadoPago calcularPago(int tipoPago, long long totalC, long long recibidoC) {
    ResultadoPago r;
    if (tipoPago != PAGO_EFECTIVO) {
        r.ok = true;
        r.cobroC = totalC;
        r.mensaje = "Cobro exacto de " + soles(totalC) + ".";
        return r;
    }
    r.cobroC = totalC - (totalC % 10);                       // truncado a favor del consumidor
    if (recibidoC < r.cobroC) {
        r.mensaje = "Falta " + soles(r.cobroC - recibidoC) + " para cubrir el cobro.";
        return r;
    }
    r.vueltoC = recibidoC - r.cobroC;
    if (r.vueltoC > 500000) {                                // la PD usa O(V) memoria: limitar V
        r.mensaje = "Vuelto mayor a S/ 5,000.00: verifique el monto recibido.";
        return r;
    }
    r.ok = true;
    r.dp = vueltoDP(static_cast<int>(r.vueltoC), denominaciones());
    r.voraz = vueltoVoraz(static_cast<int>(r.vueltoC), denominaciones());
    return r;
}

// ------------------------------------------------------------- fecha y hora
std::string fechaHoraActual() {
    std::time_t t = std::time(nullptr);
    std::tm* l = std::localtime(&t);
    return formatear("%04d-%02d-%02d %02d:%02d:%02d", l->tm_year + 1900, l->tm_mon + 1, l->tm_mday,
                     l->tm_hour, l->tm_min, l->tm_sec);
}

int hoyYmd() {
    std::time_t t = std::time(nullptr);
    std::tm* l = std::localtime(&t);
    return (l->tm_year + 1900) * 10000 + (l->tm_mon + 1) * 100 + l->tm_mday;
}

// -------------------------------------------------------------- persistencia
static int siguienteIdVenta(const char* ruta) {
    FILE* f = std::fopen(ruta, "rb");
    if (!f) return 1;
    std::fseek(f, 0, SEEK_END);
    const long bytes = std::ftell(f);
    std::fclose(f);
    return static_cast<int>(bytes / static_cast<long>(sizeof(Venta))) + 1;
}

std::vector<Venta> cargarVentas(const char* ruta) {
    std::vector<Venta> v;
    FILE* f = std::fopen(ruta, "rb");
    if (!f) return v;
    Venta x;
    while (std::fread(&x, sizeof(Venta), 1, f) == 1) {
        x.fecha[sizeof(x.fecha) - 1] = '\0';
        if (x.numItems < 0 || x.numItems > 100) continue;
        v.push_back(x);
    }
    std::fclose(f);
    return v;
}

bool finalizarVenta(Carrito& carrito, Inventario& inv, int tipoPago, int idCliente,
                    const Totales& t, Venta& salida, std::string& error) {
    if (carrito.items.empty()) { error = "El carrito esta vacio."; return false; }
    if (carrito.items.size() > 100) { error = "Demasiados productos en el carrito."; return false; }
    for (const ItemVenta& it : carrito.items) {              // revalidar stock antes de descontar
        const int idx = inv.indicePorId(it.idProducto);
        if (idx < 0 || static_cast<size_t>(idx) >= inv.productos.size() || inv.productos[static_cast<size_t>(idx)].stock < it.cantidad) {
            error = "Stock insuficiente para el producto " + std::to_string(it.idProducto) + ".";
            return false;
        }
    }
    Cliente* cli = nullptr;
    if (tipoPago == PAGO_CREDITO) {
        for (Cliente& c : listaClientes()) if (c.id == idCliente) cli = &c;
        std::string motivo;
        if (!cli || !validarCredito(*cli, t.totalC, motivo)) { error = cli ? motivo : "Cliente no registrado."; return false; }
    }

    Venta v;
    std::memset(&v, 0, sizeof(v));
    v.idVenta = siguienteIdVenta(ARCHIVO_VENTAS);
    v.numItems = static_cast<int>(carrito.items.size());
    for (int i = 0; i < v.numItems; i++) v.items[i] = carrito.items[static_cast<size_t>(i)];
    v.total = t.totalC / 100.0;
    std::strncpy(v.fecha, fechaHoraActual().c_str(), sizeof(v.fecha) - 1);
    v.idCliente = idCliente;
    v.tipoPago = tipoPago;

    FILE* f = std::fopen(ARCHIVO_VENTAS, "ab");
    if (!f) { error = "No se pudo escribir ventas.dat."; return false; }
    const bool ok = std::fwrite(&v, sizeof(v), 1, f) == 1;
    std::fclose(f);
    if (!ok) { error = "Error al guardar la venta."; return false; }

    for (const ItemVenta& it : carrito.items) {              // actualizar stock: O(k)
        const int idx=inv.indicePorId(it.idProducto);
        if(idx>=0&&static_cast<size_t>(idx)<inv.productos.size()) inv.productos[static_cast<size_t>(idx)].stock -= it.cantidad;
    }
    if (cli) cli->deuda += t.totalC / 100.0;
    if (cli && !guardarClientes()) { error = "Venta guardada, pero no se pudo guardar clientes.dat."; }
    if (!inv.guardar(ARCHIVO_PRODUCTOS)) error = "Venta guardada, pero no se pudo guardar datos.dat.";

    salida = v;
    carrito.vaciar();
    return true;
}

// ----------------------------------------------------------------- ticket
std::string generarTicket(const Venta& v, const Inventario& inv, const Totales& t, int tipoPago,
                          long long cobroC, long long recibidoC, long long vueltoC) {
    std::string o;
    const std::string linea(46, '-');
    o += "          SUPERMERCADO  ADA\n";
    o += "       BOLETA DE VENTA ELECTRONICA\n";
    o += linea + "\n";
    o += formatear("Boleta N: %06d\nFecha  : %s\n", v.idVenta, v.fecha);
    const Cliente* c = buscarCliente(v.idCliente);
    o += formatear("Cliente: %s\n", c ? c->nombre : "Cliente general");
    o += linea + "\n";
    o += formatear("%-4s %-22s %7s %9s\n", "Cant", "Producto", "P.Unit", "Importe");
    for (int i = 0; i < v.numItems && i < 100; i++) {
        const ItemVenta& it = v.items[i];
        const int idx = inv.indicePorId(it.idProducto);
        const bool existe=idx>=0&&static_cast<size_t>(idx)<inv.productos.size();
        const std::string nom = existe ? inv.productos[static_cast<size_t>(idx)].nombre : "(producto eliminado)";
        const double pu = existe ? inv.productos[static_cast<size_t>(idx)].precio : 0.0;
        o += formatear("%-4d %-22.22s %7.2f %9.2f\n", it.cantidad, nom.c_str(), pu, it.subtotal);
    }
    o += linea + "\n";
    o += formatear("%-34s %11s\n", "Subtotal", soles(t.subtotalC).c_str());
    for (const DetalleDescuento& d : t.detalle)
        o += formatear("  %-32.32s %11s\n", (d.descripcion + (d.veces > 1 ? " x" + std::to_string(d.veces) : "")).c_str(),
                       ("-" + soles(d.montoC)).c_str());
    o += formatear("%-34s %11s\n", "TOTAL", soles(t.totalC).c_str());
    o += formatear("%-34s %11s\n", "Op. gravada (base imponible)", soles(t.baseC).c_str());
    o += formatear("%-34s %11s\n", "IGV 18% incluido", soles(t.igvC).c_str());
    o += linea + "\n";
    o += formatear("Medio de pago: %s\n", nombreTipoPago(tipoPago));
    if (tipoPago == PAGO_EFECTIVO) {
        if (cobroC != t.totalC) o += formatear("Cobro (redondeo Ley 29571): %s\n", soles(cobroC).c_str());
        o += formatear("Recibido: %s\nVuelto : %s\n", soles(recibidoC).c_str(), soles(vueltoC).c_str());
    } else if (tipoPago == PAGO_CREDITO) {
        o += "Venta al credito: se cargo al saldo del cliente.\n";
    }
    o += linea + "\n        Gracias por su compra!\n";
    return o;
}

// ---------------------------------------------------------------- reporte
std::string reporteDelDia(const Inventario& inv, const char* ruta, int hoy) {
    const std::vector<Venta> todas = cargarVentas(ruta);
    const std::string pref = formatear("%04d-%02d-%02d", hoy / 10000, (hoy / 100) % 100, hoy % 100);
    std::vector<Venta> dia;
    for (const Venta& v : todas) if (std::strncmp(v.fecha, pref.c_str(), 10) == 0) dia.push_back(v);

    std::string o = "=== REPORTE DE VENTAS DEL DIA " + pref + " ===\n\n";
    if (dia.empty()) return o + "Sin ventas registradas hoy.\n";

    std::vector<double> totales, horas(24, 0.0);
    double porPago[4] = {0, 0, 0, 0};
    for (const Venta& v : dia) {
        totales.push_back(v.total);
        const int h = std::atoi(v.fecha + 11);
        if (h >= 0 && h < 24) horas[static_cast<size_t>(h)] += v.total;
        if (v.tipoPago >= 0 && v.tipoPago < 4) porPago[v.tipoPago] += v.total;
    }
    const std::vector<double> pref1 = sumaPrefija(totales);          // O(n)
    const std::vector<double> prefH = sumaPrefija(horas);            // O(24)
    const int n = static_cast<int>(dia.size());
    const double total = pref1[static_cast<size_t>(n)];

    o += formatear("Ventas registradas : %d\nTotal vendido      : S/ %.2f\nTicket promedio    : S/ %.2f\n", n, total, total / n);
    o += formatear("Ultimas %d ventas    : S/ %.2f   (suma prefija, consulta O(1))\n", std::min(5, n),
                   sumaRango(pref1, std::max(0, n - 5), n - 1));
    o += "\nPor franja horaria (suma prefija sobre 24 horas, O(1) por franja):\n";
    o += formatear("  Madrugada 00-05 : S/ %.2f\n  Manana    06-11 : S/ %.2f\n  Tarde     12-17 : S/ %.2f\n  Noche     18-23 : S/ %.2f\n",
                   sumaRango(prefH, 0, 5), sumaRango(prefH, 6, 11), sumaRango(prefH, 12, 17), sumaRango(prefH, 18, 23));
    o += "\nPor medio de pago:\n";
    for (int i = 0; i < 4; i++) o += formatear("  %-10s : S/ %.2f\n", nombreTipoPago(i), porPago[i]);

    std::vector<long long> cuenta(inv.productos.size(), 0);
    for (const Venta& v : dia)
        for (int i = 0; i < v.numItems; i++) {
            const int idx = inv.indicePorId(v.items[i].idProducto);
            if (idx >= 0 && static_cast<size_t>(idx)<cuenta.size()) cuenta[static_cast<size_t>(idx)] += v.items[i].cantidad;
        }
    std::vector<ParConteo> lista;
    for (int i = 0; i < static_cast<int>(cuenta.size()); i++)
        if (cuenta[static_cast<size_t>(i)] > 0) lista.push_back({i, cuenta[static_cast<size_t>(i)]});
    MaxHeap<ParConteo, MenorConteo> heap;
    heap.construir(lista);                                           // O(n)
    o += "\nTop 10 productos mas vendidos (Max-Heap: O(n + 10 log n)):\n";
    ParConteo pc;
    for (int k = 1; k <= 10 && heap.extraerMax(pc); k++)
        if(pc.clave>=0&&(size_t)pc.clave<inv.productos.size())o += formatear("  %2d. %-28.28s %5d unid.\n", k, inv.productos[(size_t)pc.clave].nombre,static_cast<int>(pc.cantidad));
        else o += "  (producto eliminado)\n";
    return o;
}

// ================================================================ laboratorio
std::string labVuelto() {
    std::string o = "=== VUELTO: Voraz O(d) vs Programacion Dinamica O(n*V) ===\n";
    o += formatear("%-12s | %-8s %-10s | %-8s %-10s | %s\n", "Vuelto", "Voraz", "ms", "PD", "ms", "Resultado");
    const int montos[] = {10, 650, 9960, 12340, 99990, 250000};
    for (int m : montos) {
        ResultadoVuelto vo = vueltoVoraz(m, denominaciones());
        ResultadoVuelto dp = vueltoDP(m, denominaciones());
        o += formatear("%-12s | %-8d %-10.4f | %-8d %-10.4f | %s\n", soles(m).c_str(), vo.totalPiezas, vo.ms,
                       dp.totalPiezas, dp.ms, vo.totalPiezas == dp.totalPiezas ? "coinciden" : "DIFERENTES");
    }
    o += "\nSistema NO canonico {1, 3, 4}, monto 6 (por que existe la PD):\n";
    const std::vector<int> raro = {1, 3, 4};
    ResultadoVuelto vo = vueltoVoraz(6, raro), dp = vueltoDP(6, raro);
    auto texto = [](const ResultadoVuelto& r) {
        std::string s;
        for (const PiezaVuelto& p : r.piezas) s += formatear("%dx%d ", p.cantidad, p.valor);
        return s;
    };
    o += formatear("  Voraz: %d piezas (%s)\n  PD   : %d piezas (%s)  <- optimo\n", vo.totalPiezas, texto(vo).c_str(),
                   dp.totalPiezas, texto(dp).c_str());
    o += "\nConclusion: con las denominaciones del sol (sistema canonico) ambos coinciden;\n"
         "el voraz es mas barato (sin tabla) y la PD garantiza el optimo si cambian las monedas.\n\n";
    return o;
}

std::string labTopVendidos() {
    const int N = 100000;
    std::mt19937 gen(5);
    std::uniform_int_distribution<int> d(0, 5000);
    std::vector<ParConteo> v;
    for (int i = 0; i < N; i++) v.push_back({i, d(gen)});

    Cronometro c1;
    MaxHeap<ParConteo, MenorConteo> heap;
    heap.construir(v);
    std::vector<long long> topHeap;
    ParConteo p;
    for (int k = 0; k < 10 && heap.extraerMax(p); k++) topHeap.push_back(p.cantidad);
    const double tHeap = c1.ms();

    std::vector<ParConteo> copia = v;
    Cronometro c2;
    mergeSort(copia, [](const ParConteo& a, const ParConteo& b) { return a.cantidad > b.cantidad; });
    const double tSort = c2.ms();

    bool igual = true;
    for (int k = 0; k < 10; k++) igual = igual && topHeap[static_cast<size_t>(k)] == copia[static_cast<size_t>(k)].cantidad;
    std::string o = formatear("=== TOP-10 MAS VENDIDOS, n = %d productos ===\n", N);
    o += formatear("Max-Heap  (heapify O(n) + 10 extracciones O(log n)) : %8.3f ms\n", tHeap);
    o += formatear("Ordenar todo con MergeSort O(n log n)               : %8.3f ms\n", tSort);
    o += formatear("Razon ordenar/heap = %.1fx | mismos 10 valores: %s\n\n", tSort / (tHeap > 0 ? tHeap : 1e-6), igual ? "SI" : "NO");
    return o;
}
