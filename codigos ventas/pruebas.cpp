// Pruebas de consola de la logica (sin WinAPI):  g++ -std=c++17 -O2 -Wall -Wextra -o pruebas pruebas.cpp producto.cpp venta.cpp
#include "venta.h"
#include <cstdio>
#include <iostream>
#include <random>

static int ok = 0, fallo = 0;
static void chk(bool c, const char* d) { (c ? ok : fallo)++; std::printf("  [%s] %s\n", c ? "OK" : "FALLO", d); }

int main() {
    const int hoy = hoyYmd();
    Inventario inv;
    inv.sembrar(hoy);

    std::puts("== Estructuras de datos ==");
    chk(inv.productos.size() == 30, "catalogo con 30 productos");
    chk(inv.indicePorCodigo("7750000000001") == 0 && inv.indicePorCodigo("0000") == -1, "Hash: codigo existente / inexistente");
    chk(inv.indicePorNombre("LECHE ENTERA 1 L") == 0 && inv.indicePorNombre("zzz") == -1, "AVL: nombre exacto (sin mayusculas)");
    chk(inv.indicePorNombreBinaria("pan frances (bolsa)") == 1, "Busqueda binaria: nombre exacto");
    std::vector<int> a = inv.autocompletar("a"), b = inv.autocompletarAVL("a", 100);
    std::vector<int> a100 = inv.autocompletar("a", 100);
    std::sort(a100.begin(), a100.end()); std::sort(b.begin(), b.end());
    chk(!a100.empty() && a100 == b, "Autocompletado: binaria == AVL (prefijo 'a')");
    chk(inv.autocompletar("le").size() == 1 && inv.autocompletar("").empty(), "Autocompletado 'le' -> Leche; vacio -> nada");
    chk(inv.arbol().altura() <= 7, "AVL balanceado (altura <= 7 con 30 nodos)");

    Inventario big;
    generarAleatorio(big, 10000, hoy, 1, true);
    bool todos = true;
    for (const Producto& p : big.productos) todos = todos && big.indicePorCodigo(p.codigoBarras) >= 0;
    chk(todos && big.arbol().altura() <= 19, "10 000 productos: todos hallados por hash; AVL altura <= 19");

    std::puts("== Alertas ==");
    std::vector<int> al = inv.alertasStock();
    chk(al.size() == 4, "4 productos con stock <= minimo (ids 11,18,26,30)");
    std::vector<int> pv = inv.porVencer(hoy, 7);
    chk(pv.size() == 5, "5 productos vencen en <= 7 dias (ids 2,6,7,17,29)");

    std::puts("== Ordenamiento ==");
    std::vector<int> vista;
    ResultadoOrden ro = inv.ordenar(POR_PRECIO, vista, false);
    bool asc = true;
    for (size_t i = 1; i < vista.size(); i++) asc = asc && inv.productos[(size_t)vista[i - 1]].precio <= inv.productos[(size_t)vista[i]].precio;
    chk(asc && ro.merge.comparaciones > 0 && ro.quick.comparaciones > 0, "Orden por precio ascendente (Merge y Quick con metricas)");
    inv.ordenar(POR_STOCK, vista, true);
    bool desc = true;
    for (size_t i = 1; i < vista.size(); i++) desc = desc && inv.productos[(size_t)vista[i - 1]].stock >= inv.productos[(size_t)vista[i]].stock;
    chk(desc, "Orden por stock descendente");
    {
        std::mt19937 g(3);
        bool igual = true;
        for (int caso = 0; caso < 4; caso++) {
            std::vector<int> x;
            for (int i = 0; i < 3000; i++) x.push_back(caso == 0 ? (int)(g() % 50) : caso == 1 ? i : caso == 2 ? 3000 - i : 9);
            std::vector<int> m = x, q = x, e = x;
            std::sort(e.begin(), e.end());
            mergeSort(m, [](int p, int r) { return p < r; });
            quickSort(q, [](int p, int r) { return p < r; });
            igual = igual && m == e && q == e;
        }
        chk(igual, "MergeSort y QuickSort == std::sort (aleatorio, ordenado, inverso, iguales)");
    }

    std::puts("== Heap ==");
    {
        MaxHeap<ParConteo, MenorConteo> h;
        h.construir({{0, 5}, {1, 90}, {2, 7}, {3, 90}, {4, 1}});
        h.insertar({5, 50});
        ParConteo p; std::vector<long long> sal;
        while (h.extraerMax(p)) sal.push_back(p.cantidad);
        chk(sal == std::vector<long long>({90, 90, 50, 7, 5, 1}), "Max-Heap extrae en orden descendente");
    }

    std::puts("== Carrito, promociones e IGV ==");
    Carrito c;
    std::string err;
    chk(c.agregar(inv, 0, 3, err) && c.agregar(inv, 1, 3, err), "agregar 3 leche + 3 pan");
    Totales t = calcularTotalVoraz(c, inv);
    chk(t.subtotalC == 3960 && t.promocionesC == 520 && t.totalC == 3440, "voraz: 3x2 leche (5.20) gana al combo (1.32)");
    Carrito c2; c2.agregar(inv, 0, 2, err); c2.agregar(inv, 1, 2, err);
    Totales t2 = calcularTotalVoraz(c2, inv);
    chk(t2.promocionesC == 264 && t2.totalC == 2376, "2 leche + 2 pan: dos combos (-10%)");
    Carrito c3; c3.agregar(inv, 5, 10, err);
    Totales t3 = calcularTotalVoraz(c3, inv);
    chk(t3.volumenC == 625 && t3.totalC == 11875 && t3.baseC + t3.igvC == t3.totalC, "10 pollos: descuento por volumen 5% e IGV = total - base");
    chk(!c.agregar(inv, 0, 100, err) && err.find("Stock insuficiente") != std::string::npos, "validacion de stock al agregar");
    chk(!c.agregar(inv, 99, 1, err) && !c.agregar(inv, 0, 0, err), "indice invalido y cantidad 0 rechazados");

    std::puts("== Pago y vuelto ==");
    ResultadoPago rp = calcularPago(PAGO_EFECTIVO, 10041, 20000);
    chk(rp.ok && rp.cobroC == 10040 && rp.vueltoC == 9960 && rp.dp.totalPiezas == rp.voraz.totalPiezas, "efectivo: cobro 100.40, vuelto 99.60, DP == voraz");
    chk(!calcularPago(PAGO_EFECTIVO, 5000, 4000).ok, "efectivo insuficiente rechazado");
    chk(calcularPago(PAGO_TARJETA, 10041, 0).cobroC == 10041, "tarjeta cobra el total exacto");
    chk(!calcularPago(PAGO_EFECTIVO, 5000, 100000000).ok, "vuelto desproporcionado (> S/ 5,000) rechazado");
    {
        bool igual = true;
        for (int m = 0; m <= 30000; m += 10) igual = igual && vueltoDP(m, denominaciones()).totalPiezas == vueltoVoraz(m, denominaciones()).totalPiezas;
        chk(igual, "voraz == PD para multiplos de 0.10 hasta S/ 300 (sistema canonico)");
        ResultadoVuelto vo = vueltoVoraz(6, {1, 3, 4}), dp = vueltoDP(6, {1, 3, 4});
        chk(vo.totalPiezas == 3 && dp.totalPiezas == 2, "sistema {1,3,4}: voraz 3 piezas, PD 2 piezas");
    }

    std::puts("== Credito ==");
    std::string mot;
    chk(validarCredito(*buscarCliente(1), 10000, mot), "Juan: credito aprobado");
    chk(!validarCredito(*buscarCliente(2), 1000, mot), "Maria: rechazada por historial (puntaje 0)");
    chk(!validarCredito(*buscarCliente(3), 1000, mot), "Carlos: rechazado por historial corto");
    chk(!validarCredito(*buscarCliente(1), 40000, mot), "Juan: rechazado por exceder el limite");
    chk(!validarCredito(*buscarCliente(0), 100, mot), "Cliente general: sin credito");

    std::puts("== Venta completa (archivos) ==");
    std::remove(ARCHIVO_VENTAS);
    Carrito cv; cv.agregar(inv, 0, 3, err); cv.agregar(inv, 1, 3, err);
    Totales tv = calcularTotalVoraz(cv, inv);
    Venta v; const int stockAntes = inv.productos[0].stock;
    chk(finalizarVenta(cv, inv, PAGO_EFECTIVO, 0, tv, v, err), "finalizarVenta efectivo");
    chk(inv.productos[0].stock == stockAntes - 3 && cv.items.empty() && v.idVenta == 1, "stock descontado, carrito vacio, boleta 1");
    Inventario recargado;
    chk(recargado.cargar(ARCHIVO_PRODUCTOS) && recargado.productos[0].stock == stockAntes - 3, "datos.dat guardado y recargado");
    chk(cargarVentas(ARCHIVO_VENTAS).size() == 1, "ventas.dat contiene la venta");
    std::string tk = generarTicket(v, inv, tv, PAGO_EFECTIVO, tv.totalC - tv.totalC % 10, 5000, 5000 - (tv.totalC - tv.totalC % 10));
    chk(tk.find("IGV 18% incluido") != std::string::npos && tk.find("Leche entera") != std::string::npos, "ticket con IGV y productos");
    std::string rep = reporteDelDia(inv, ARCHIVO_VENTAS, hoy);
    chk(rep.find("Top 10") != std::string::npos && rep.find("Ventas registradas : 1") != std::string::npos, "reporte del dia (suma prefija + heap)");
    Carrito cc; cc.agregar(inv, 2, 2, err);
    Venta v2; Totales tc = calcularTotalVoraz(cc, inv);
    chk(finalizarVenta(cc, inv, PAGO_CREDITO, 1, tc, v2, err) && std::abs(buscarCliente(1)->deuda - 129.0) < 0.001, "venta a credito suma la deuda del cliente");
    Carrito cd; cd.agregar(inv, 2, 2, err);
    chk(!finalizarVenta(cd, inv, PAGO_CREDITO, 2, tc, v2, err), "credito rechazado para Maria al finalizar");
    std::remove(ARCHIVO_VENTAS); std::remove(ARCHIVO_PRODUCTOS);

    std::puts("\n== Laboratorio (resumen) ==");
    std::cout << labBusquedas(hoy) << labOrdenamientos(hoy) << labVuelto() << labTopVendidos();

    std::printf("Resultado: %d correctas, %d con fallo\n", ok, fallo);
    return fallo == 0 ? 0 : 1;
}
