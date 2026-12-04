// ============================================================================
//  main.cpp  -  Modulo de Ventas de Supermercado (WinAPI + C++17)
//  Ventanas: WndMain (productos + carrito + total), WndBuscar (codigo/nombre en
//  tiempo real), WndPago (tipo de pago + vuelto en vivo), WndTicket (guardar /
//  imprimir), WndReporte (reporte del dia, alertas) y WndLab (laboratorio de
//  algoritmos para el informe).
// ============================================================================
#include "ui.h"
#include "venta.h"
#include "grafo.h"
#include "backtracking.h"
#include "probabilisticos.h"
#include "paralelo.h"
#include <shellapi.h>
#include <cstdio>
#include <functional>

// ------------------------------------------------------------------- IDs
enum {
    ID_LV_PROD = 101, ID_LV_CARR, ID_TOTAL, ID_DETALLE, ID_ESTADO,
    BTN_BUSCAR = 110, BTN_QUITAR, BTN_VACIAR, BTN_COBRAR, BTN_REPONER, BTN_ALERTAS, BTN_REPORTE, BTN_LAB, BTN_LOGISTICA,
    ID_B_COD = 201, ID_B_NOM, ID_B_LISTA, ID_B_CANT, ID_B_INFO,
    ID_P_TOTAL = 301, ID_P_EF, ID_P_TA, ID_P_YP, ID_P_CR, ID_P_RECIBIDO, ID_P_CLIENTE, ID_P_INFO,
    ID_T_EDIT = 401,
    BTN_T_GUARDAR = 601, BTN_T_IMPRIMIR,
    BTN_L_BUSQ = 701, BTN_L_ORD, BTN_L_VUELTO, BTN_L_HEAP, BTN_L_LIMPIAR,
    BTN_L_GRAFOS=711, BTN_L_FLUJO, BTN_L_BACK, BTN_L_PROB, BTN_L_PAR,
    BTN_RED_RUTA=801, BTN_RED_BF, BTN_RED_FLUJO, BTN_RED_DFS, BTN_RED_CARGAR, BTN_RED_CAMIONES, BTN_RED_DEMANDA
};

// ------------------------------------------------------------ estado global
static Inventario g_inv;
static Grafo g_red;
static Carrito g_carrito;
static std::vector<int> g_vista;                       // orden de los productos en pantalla
static HWND g_main, g_lvProd, g_lvCarr, g_lblTotal, g_lblDetalle, g_lblEstado;
static HWND g_sepMain, g_lblTotalCaption;
static HFONT g_fTotal, g_fMono, g_fUI, g_fUIBold;

static std::string fechaTexto(int ymd) { return formatear("%04d-%02d-%02d", ymd / 10000, (ymd / 100) % 100, ymd % 100); }

static void estado(const std::string& t) { SetWindowTextA(g_lblEstado, t.c_str()); }

// ================================================================== pantalla
static void llenarProductos() {
    SendMessageA(g_lvProd, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_lvProd);
    int fila = 0;
    for (int idx : g_vista) {
        if (idx < 0 || (size_t)idx >= g_inv.productos.size()) continue;
        const Producto& p = g_inv.productos[(size_t)idx];
        insertarFila(g_lvProd, fila, p.codigoBarras, idx);
        textoCelda(g_lvProd, fila, 1, p.nombre);
        textoCelda(g_lvProd, fila, 2, p.categoria);
        textoCelda(g_lvProd, fila, 3, formatear("%.2f", p.precio));
        textoCelda(g_lvProd, fila, 4, std::to_string(p.stock));
        textoCelda(g_lvProd, fila, 5, std::to_string(p.stockMin));
        textoCelda(g_lvProd, fila, 6, fechaTexto(p.vencimiento));
        fila++;
    }
    SendMessageA(g_lvProd, WM_SETREDRAW, TRUE, 0);
}

static void llenarCarrito() {
    ListView_DeleteAllItems(g_lvCarr);
    for (int i = 0; i < (int)g_carrito.items.size(); i++) {
        const ItemVenta& it = g_carrito.items[(size_t)i];
        const int idx = g_inv.indicePorId(it.idProducto);
        const bool existe = idx >= 0 && (size_t)idx < g_inv.productos.size();
        const Producto* p = existe ? &g_inv.productos[(size_t)idx] : nullptr;
        insertarFila(g_lvCarr, i, p ? p->nombre : "(producto eliminado)", i);
        textoCelda(g_lvCarr, i, 1, std::to_string(it.cantidad));
        textoCelda(g_lvCarr, i, 2, p ? formatear("%.2f", p->precio) : "--");
        textoCelda(g_lvCarr, i, 3, formatear("%.2f", it.subtotal));
    }
}

static void actualizarTotales() {
    const Totales t = calcularTotalVoraz(g_carrito, g_inv);
    SetWindowTextA(g_lblTotal, soles(t.totalC).c_str());
    std::string d = formatear("Unidades: %d    Subtotal: %s\n", g_carrito.unidades(), soles(t.subtotalC).c_str());
    for (const DetalleDescuento& x : t.detalle)
        d += "  - " + x.descripcion + (x.veces > 1 ? " x" + std::to_string(x.veces) : "") + ": -" + soles(x.montoC) + "\n";
    d += "IGV 18% incluido: " + soles(t.igvC) + "   (base " + soles(t.baseC) + ")";
    SetWindowTextA(g_lblDetalle, aCRLF(d).c_str());
}

static void refrescarCarrito() { llenarCarrito(); actualizarTotales(); }
static void refrescarTodo() { llenarProductos(); refrescarCarrito(); }

static bool agregarProducto(HWND padre, int idx, int cantidad) {
    std::string err;
    if (!g_carrito.agregar(g_inv, idx, cantidad, err)) {
        MessageBoxA(padre, err.c_str(), "No se pudo agregar", MB_ICONWARNING | MB_OK);
        return false;
    }
    refrescarCarrito();
    return true;
}

static void ordenarVista(Criterio c, bool desc) {
    ResultadoOrden r = g_inv.ordenar(c, g_vista, desc);
    llenarProductos();
    estado(formatear("Orden por %s %s (n=%d) | MergeSort: %d comp, %.4f ms | QuickSort: %d comp, %.4f ms",
                     nombreCriterio(c), desc ? "descendente" : "ascendente", (int)g_inv.productos.size(),
                     (int)r.merge.comparaciones, r.merge.ms, (int)r.quick.comparaciones, r.quick.ms));
}

static int productoSeleccionado() {
    int fila = ListView_GetNextItem(g_lvProd, -1, LVNI_SELECTED);
    return fila < 0 ? -1 : (int)datoFila(g_lvProd, fila);
}

// ============================================================ ventana de texto
// Una sola clase de ventana reutilizada como WndTicket, WndReporte y WndLab.
struct DatosTexto {
    std::string texto;
    std::vector<std::pair<int, std::string>> botones;
    std::function<void(int, std::string&)> accion;
};

static LRESULT CALLBACK WndTexto(HWND h, UINT m, WPARAM w, LPARAM l) {
    DatosTexto* d = (DatosTexto*)GetWindowLongPtrA(h, GWLP_USERDATA);
    switch (m) {
    case WM_NCCREATE:
        SetWindowLongPtrA(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTA*)l)->lpCreateParams);
        return DefWindowProcA(h, m, w, l);
    case WM_CREATE: {
        if (!d) return -1;
        HWND e = crearControl(h, "EDIT", "", WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
                              ID_T_EDIT, 0, 0, 10, 10, WS_EX_CLIENTEDGE);
        fuente(e, g_fMono);
        SendMessageA(e, EM_LIMITTEXT, 0, 0);
        SetWindowTextA(e, aCRLF(d->texto).c_str());
        for (auto& b : d->botones) { HWND boton=crearBoton(h, b.second.c_str(), b.first, 0, 0, 10, 10); fuente(boton,g_fUI); }
        return 0;
    }
    case WM_SIZE: {
        if (!d) return 0;
        RECT rc; GetClientRect(h, &rc);
        const int n = (int)d->botones.size();
        if(n>6){
            const int filas=(n+1)/2, separacion=8;
            const int bw=std::min(180,(int)((rc.right-12-separacion*(filas-1))/filas));
            const int alto=30, y1=rc.bottom-78, y2=rc.bottom-38;
            MoveWindow(GetDlgItem(h,ID_T_EDIT),6,6,rc.right-12,rc.bottom-94,TRUE);
            for(int i=0;i<n;i++){int fila=i<filas?0:1,col=fila==0?i:i-filas;int x=6+col*(bw+separacion);MoveWindow(GetDlgItem(h,d->botones[(size_t)i].first),x,fila==0?y1:y2,bw,alto,TRUE);}
        }else{
            MoveWindow(GetDlgItem(h, ID_T_EDIT), 6, 6, rc.right - 12, rc.bottom - 60, TRUE);
            int bw = (rc.right - 12 - 8 * (n - 1)) / (n > 0 ? n : 1);
            if (bw > 180) bw = 180;
            int x = 6;
            for (auto& b : d->botones) { MoveWindow(GetDlgItem(h, b.first), x, rc.bottom - 44, bw, 30, TRUE); x += bw + 8; }
        }
        return 0;
    }
    case WM_COMMAND: {
        if (!d) return 0;
        const int id = LOWORD(w);
        if (id == IDCANCEL) { DestroyWindow(h); return 0; }
        for (auto& b : d->botones)
            if (b.first == id && d->accion) {
                const std::string antes = d->texto;
                SetCursor(LoadCursor(NULL, IDC_WAIT));
                d->accion(id, d->texto);
                SetCursor(LoadCursor(NULL, IDC_ARROW));
                if (d->texto != antes) {
                    HWND e = GetDlgItem(h, ID_T_EDIT);
                    SetWindowTextA(e, aCRLF(d->texto).c_str());
                    int n = GetWindowTextLengthA(e);
                    SendMessageA(e, EM_SETSEL, n, n);
                    SendMessageA(e, EM_SCROLLCARET, 0, 0);
                }
            }
        return 0;
    }
    case WM_NCDESTROY:
        delete d;
        SetWindowLongPtrA(h, GWLP_USERDATA, 0);
        break;
    }
    return DefWindowProcA(h, m, w, l);
}

static void ventanaTexto(HWND propietario, const char* clase, const char* titulo, const std::string& texto,
                         int ancho, int alto, std::vector<std::pair<int, std::string>> botones,
                         std::function<void(int, std::string&)> accion = nullptr) {
    DatosTexto* d = new DatosTexto{texto, botones, accion};
    botones.push_back({IDCANCEL, "Cerrar (Esc)"});
    d->botones = botones;
    RECT rc = {0, 0, ancho, alto};
    const DWORD estilo = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME;
    AdjustWindowRect(&rc, estilo, FALSE);
    HWND w = CreateWindowExA(0, clase, titulo, estilo, CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left,
                             rc.bottom - rc.top, propietario, NULL, instancia(), d);
    if (!w) { delete d; return; }
    centrar(w, propietario);
    ejecutarModal(w, propietario);
}

// ================================================================== WndBuscar
struct BuscarCtx { int idx = -1; bool listo = false; HWND cod, nom, lista, cant, info; };

static void buscarInfo(BuscarCtx* c, const std::string& t) { SetWindowTextA(c->info, aCRLF(t).c_str()); }

static void buscarMostrar(BuscarCtx* c, int idx, const char* via) {
    if (idx < 0 || (size_t)idx >= g_inv.productos.size()) return;
    const Producto& p = g_inv.productos[(size_t)idx];
    buscarInfo(c, formatear("%s\nCategoria: %s | Precio: S/ %.2f | Stock: %d (minimo %d)\nVence: %s | Codigo: %s\nHallado por: %s",
                            p.nombre, p.categoria, p.precio, p.stock, p.stockMin, fechaTexto(p.vencimiento).c_str(),
                            p.codigoBarras, via));
}

static LRESULT CALLBACK WndBuscar(HWND h, UINT m, WPARAM w, LPARAM l) {
    BuscarCtx* c = (BuscarCtx*)GetWindowLongPtrA(h, GWLP_USERDATA);
    switch (m) {
    case WM_NCCREATE:
        SetWindowLongPtrA(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTA*)l)->lpCreateParams);
        return DefWindowProcA(h, m, w, l);
    case WM_CREATE:
        crearEtiqueta(h, "Codigo de barras (busqueda instantanea con Tabla Hash, O(1)):", 0, 12, 10, 440, 18);
        c->cod = crearEdit(h, ID_B_COD, 12, 30, 440, 24);
        crearEtiqueta(h, "Nombre (autocompletado con busqueda binaria, O(log n)):", 0, 12, 64, 440, 18);
        c->nom = crearEdit(h, ID_B_NOM, 12, 84, 440, 24);
        c->lista = crearControl(h, "LISTBOX", "", WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY, ID_B_LISTA, 12, 114, 440, 100, WS_EX_CLIENTEDGE);
        c->info = crearEtiqueta(h, "Escanee o escriba el codigo de barras.", ID_B_INFO, 12, 222, 440, 76, SS_LEFT);
        crearEtiqueta(h, "Cantidad:", 0, 12, 312, 60, 18);
        c->cant = crearEdit(h, ID_B_CANT, 76, 308, 60, 24, ES_NUMBER);
        SetWindowTextA(c->cant, "1");
        crearBoton(h, "Agregar al carrito (Enter)", IDOK, 160, 306, 190, 28, true);
        crearBoton(h, "Cerrar (Esc)", IDCANCEL, 360, 306, 92, 28);
        c->listo = true;
        return 0;
    case WM_COMMAND: {
        const int id = LOWORD(w), ev = HIWORD(w);
        if (!c || !c->listo) break;
        if (id == ID_B_COD && ev == EN_CHANGE) {               // busqueda instantanea O(1)
            const std::string cb = recortar(leerTexto(c->cod));
            if (cb.empty()) { c->idx = -1; buscarInfo(c, "Escanee o escriba el codigo de barras."); }
            else {
                const int i = g_inv.indicePorCodigo(cb);
                if (i >= 0) { c->idx = i; buscarMostrar(c, i, "Tabla Hash, O(1)"); }
                else { c->idx = -1; buscarInfo(c, "Codigo no encontrado: " + cb); }
            }
        } else if (id == ID_B_NOM && ev == EN_CHANGE) {        // autocompletado
            const std::string pref = recortar(leerTexto(c->nom));
            SendMessageA(c->lista, LB_RESETCONTENT, 0, 0);
            c->idx = -1;
            if (pref.empty()) { buscarInfo(c, "Escriba el inicio del nombre para ver sugerencias."); break; }
            const std::vector<int> r = g_inv.autocompletar(pref, 10);
            for (int i : r) {
                const int pos = (int)SendMessageA(c->lista, LB_ADDSTRING, 0, (LPARAM)g_inv.productos[(size_t)i].nombre);
                SendMessageA(c->lista, LB_SETITEMDATA, (WPARAM)pos, (LPARAM)i);
            }
            if (r.size() == 1) { c->idx = r[0]; buscarMostrar(c, r[0], "busqueda binaria sobre nombres ordenados"); }
            else buscarInfo(c, r.empty() ? "Sin coincidencias." : formatear("%d sugerencias. Elija una de la lista.", (int)r.size()));
        } else if (id == ID_B_LISTA && (ev == LBN_SELCHANGE || ev == LBN_DBLCLK)) {
            const int pos = (int)SendMessageA(c->lista, LB_GETCURSEL, 0, 0);
            if (pos != LB_ERR) {
                c->idx = (int)SendMessageA(c->lista, LB_GETITEMDATA, (WPARAM)pos, 0);
                buscarMostrar(c, c->idx, "busqueda binaria sobre nombres ordenados");
                if (ev == LBN_DBLCLK) PostMessageA(h, WM_COMMAND, IDOK, 0);
            }
        } else if (id == IDOK) {
            int idx = c->idx;
            if (idx < 0) {                                      // nombre exacto con el arbol AVL
                const std::string nm = recortar(leerTexto(c->nom));
                if (!nm.empty()) idx = g_inv.indicePorNombre(nm);
                if (idx < 0 && SendMessageA(c->lista, LB_GETCOUNT, 0, 0) > 0)
                    idx = (int)SendMessageA(c->lista, LB_GETITEMDATA, 0, 0);
            }
            if (idx < 0 || (size_t)idx >= g_inv.productos.size()) { MessageBoxA(h, "Escanee un codigo valido o elija un producto.", "Agregar", MB_ICONINFORMATION); break; }
            const int cant = std::atoi(recortar(leerTexto(c->cant)).c_str());
            if (cant <= 0) { MessageBoxA(h, "Ingrese una cantidad mayor que cero.", "Agregar", MB_ICONINFORMATION); break; }
            if (agregarProducto(h, idx, cant)) {
                const std::string nombre = g_inv.productos[(size_t)idx].nombre;
                SetWindowTextA(c->cod, "");
                SetWindowTextA(c->nom, "");
                SetWindowTextA(c->cant, "1");
                buscarInfo(c, formatear("Agregado: %d x %s\nListo para el siguiente producto.", cant, nombre.c_str()));
                SetFocus(c->cod);
            }
        } else if (id == IDCANCEL) { DestroyWindow(h); }
        return 0;
    }
    }
    return DefWindowProcA(h, m, w, l);
}

static void ventanaBuscar() {
    BuscarCtx ctx;
    RECT rc = {0, 0, 464, 346};
    const DWORD estilo = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    AdjustWindowRect(&rc, estilo, FALSE);
    HWND w = CreateWindowExA(0, "WndBuscar", "Buscar producto - WndBuscar", estilo, CW_USEDEFAULT, CW_USEDEFAULT,
                             rc.right - rc.left, rc.bottom - rc.top, g_main, NULL, instancia(), &ctx);
    if (!w) return;
    centrar(w, g_main);
    ejecutarModal(w, g_main);
}

// =================================================================== WndPago
struct PagoCtx {
    Totales t;
    int tipo = PAGO_EFECTIVO, cliente = 0;
    long long recibidoC = 0, cobroC = 0, vueltoC = 0;
    bool confirmado = false, listo = false;
};

static std::string textoPiezas(const ResultadoVuelto& r) {
    if (r.piezas.empty()) return "(sin billetes ni monedas)";
    std::string s;
    for (size_t i = 0; i < r.piezas.size(); i++)
        s += (i ? ", " : "") + std::to_string(r.piezas[i].cantidad) + " x " + soles(r.piezas[i].valor);
    return s;
}

// Recalcula el estado del pago (se llama en cada cambio: vuelto en tiempo real).
static bool pagoRecalcular(HWND h, PagoCtx* c) {
    int tipo = PAGO_EFECTIVO;
    if (IsDlgButtonChecked(h, ID_P_TA) == BST_CHECKED) tipo = PAGO_TARJETA;
    else if (IsDlgButtonChecked(h, ID_P_YP) == BST_CHECKED) tipo = PAGO_YAPE_PLIN;
    else if (IsDlgButtonChecked(h, ID_P_CR) == BST_CHECKED) tipo = PAGO_CREDITO;
    c->tipo = tipo;
    EnableWindow(GetDlgItem(h, ID_P_RECIBIDO), tipo == PAGO_EFECTIVO);
    EnableWindow(GetDlgItem(h, ID_P_CLIENTE), tipo == PAGO_CREDITO);

    std::string txt;
    bool ok = false;
    c->cobroC = c->t.totalC; c->vueltoC = 0; c->recibidoC = c->t.totalC;
    if (tipo != PAGO_CREDITO) c->cliente = 0;
    if (tipo == PAGO_EFECTIVO) {
        const long long rec = parsearCentimos(leerTexto(GetDlgItem(h, ID_P_RECIBIDO)));
        if (rec < 0) txt = "Ingrese el monto recibido del cliente.";
        else {
            ResultadoPago r = calcularPago(PAGO_EFECTIVO, c->t.totalC, rec);
            c->cobroC = r.cobroC;
            if (!r.ok) txt = "Cobro: " + soles(r.cobroC) + "\n" + r.mensaje;
            else {
                ok = true;
                c->recibidoC = rec; c->vueltoC = r.vueltoC;
                txt = "Cobro en efectivo : " + soles(r.cobroC);
                if (r.cobroC != c->t.totalC) txt += "   (redondeo a S/ 0.10, Ley 29571)";
                txt += "\nRecibido          : " + soles(rec) + "\nVUELTO            : " + soles(r.vueltoC) + "\n\n";
                txt += formatear("Optimo (Prog. Dinamica, O(n*V)): %d piezas\n  ", r.dp.totalPiezas) + textoPiezas(r.dp) + "\n";
                txt += formatear("Voraz (O(d)): %d piezas ", r.voraz.totalPiezas) + (r.voraz.totalPiezas == r.dp.totalPiezas ? "- coincide con el optimo" : "- NO es optimo");
            }
        }
    } else if (tipo == PAGO_CREDITO) {
        c->cliente = std::atoi(recortar(leerTexto(GetDlgItem(h, ID_P_CLIENTE))).c_str());
        const Cliente* cl = buscarCliente(c->cliente);
        std::string motivo;
        if (!cl) txt = "Cliente no registrado. (IDs de prueba: 1 a 4)";
        else {
            ok = validarCredito(*cl, c->t.totalC, motivo);
            txt = std::string("Cliente: ") + cl->nombre + formatear("\nLinea S/ %.2f | Deuda S/ %.2f | Pagos a tiempo %d | Moras %d\n\n",
                    cl->limite, cl->deuda, cl->pagosATiempo, cl->moras) + motivo;
        }
    } else {
        ok = true;
        txt = std::string("Pago con ") + nombreTipoPago(tipo) + ": cobro exacto de " + soles(c->t.totalC) + ".\nSin vuelto.";
    }
    SetWindowTextA(GetDlgItem(h, ID_P_INFO), aCRLF(txt).c_str());
    EnableWindow(GetDlgItem(h, IDOK), ok);
    return ok;
}

static LRESULT CALLBACK WndPago(HWND h, UINT m, WPARAM w, LPARAM l) {
    PagoCtx* c = (PagoCtx*)GetWindowLongPtrA(h, GWLP_USERDATA);
    switch (m) {
    case WM_NCCREATE:
        SetWindowLongPtrA(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTA*)l)->lpCreateParams);
        return DefWindowProcA(h, m, w, l);
    case WM_CREATE: {
        crearEtiqueta(h, "TOTAL A PAGAR", 0, 12, 8, 436, 18, SS_CENTER);
        HWND t = crearEtiqueta(h, soles(c->t.totalC).c_str(), ID_P_TOTAL, 12, 28, 436, 44, SS_CENTER | SS_CENTERIMAGE);
        fuente(t, g_fTotal);
        crearRadio(h, "Efectivo", ID_P_EF, 24, 86, 180, 22, true);
        crearRadio(h, "Tarjeta", ID_P_TA, 24, 112, 180, 22, false);
        crearRadio(h, "Yape / Plin", ID_P_YP, 24, 138, 180, 22, false);
        crearRadio(h, "Credito", ID_P_CR, 24, 164, 180, 22, false);
        CheckRadioButton(h, ID_P_EF, ID_P_CR, ID_P_EF);
        crearEtiqueta(h, "Monto recibido (S/):", 0, 240, 86, 200, 18);
        crearEdit(h, ID_P_RECIBIDO, 240, 106, 200, 24);
        crearEtiqueta(h, "ID de cliente (credito):", 0, 240, 138, 200, 18);
        HWND ec = crearEdit(h, ID_P_CLIENTE, 240, 158, 200, 24, ES_NUMBER);
        SetWindowTextA(ec, "0");
        HWND info = crearEtiqueta(h, "", ID_P_INFO, 12, 198, 436, 150, SS_LEFT | WS_BORDER);
        fuente(info, g_fMono);
        crearBoton(h, "Confirmar pago (Enter)", IDOK, 12, 360, 214, 32, true);
        crearBoton(h, "Cancelar (Esc)", IDCANCEL, 234, 360, 214, 32);
        c->listo = true;
        pagoRecalcular(h, c);
        return 0;
    }
    case WM_COMMAND: {
        const int id = LOWORD(w), ev = HIWORD(w);
        if (!c || !c->listo) break;
        if ((id >= ID_P_EF && id <= ID_P_CR && ev == BN_CLICKED) || ((id == ID_P_RECIBIDO || id == ID_P_CLIENTE) && ev == EN_CHANGE))
            pagoRecalcular(h, c);
        else if (id == IDOK) {
            if (pagoRecalcular(h, c)) { c->confirmado = true; DestroyWindow(h); }
        } else if (id == IDCANCEL) DestroyWindow(h);
        return 0;
    }
    }
    return DefWindowProcA(h, m, w, l);
}

static bool ventanaPago(PagoCtx& ctx) {
    RECT rc = {0, 0, 460, 404};
    const DWORD estilo = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    AdjustWindowRect(&rc, estilo, FALSE);
    HWND w = CreateWindowExA(0, "WndPago", "Cobrar - WndPago", estilo, CW_USEDEFAULT, CW_USEDEFAULT,
                             rc.right - rc.left, rc.bottom - rc.top, g_main, NULL, instancia(), &ctx);
    if (!w) return false;
    centrar(w, g_main);
    ejecutarModal(w, g_main);
    return ctx.confirmado;
}

// ============================================================ acciones de WndMain
static void accionCobrar() {
    if (g_carrito.items.empty()) { MessageBoxA(g_main, "El carrito esta vacio.", "Cobrar", MB_ICONINFORMATION); return; }
    PagoCtx ctx;
    ctx.t = calcularTotalVoraz(g_carrito, g_inv);
    if (!ventanaPago(ctx)) return;
    Venta v;
    std::string err;
    const Totales t = ctx.t;
    if (!finalizarVenta(g_carrito, g_inv, ctx.tipo, ctx.cliente, t, v, err)) {
        MessageBoxA(g_main, err.c_str(), "No se pudo registrar la venta", MB_ICONERROR);
        return;
    }
    const std::string ticket = generarTicket(v, g_inv, t, ctx.tipo, ctx.cobroC, ctx.recibidoC, ctx.vueltoC);
    refrescarTodo();
    estado(formatear("Venta %06d registrada: %s (%s). Stock actualizado.", v.idVenta, soles(t.totalC).c_str(), nombreTipoPago(ctx.tipo)));
    const int idVenta = v.idVenta;
    ventanaTexto(g_main, "WndTicket", "Boleta - WndTicket", ticket, 520, 520,
                 {{BTN_T_GUARDAR, "Guardar en .txt"}, {BTN_T_IMPRIMIR, "Imprimir"}},
                 [idVenta](int id, std::string& texto) {
                     const std::string ruta = formatear("ticket_%06d.txt", idVenta);
                     FILE* f = std::fopen(ruta.c_str(), "wb");
                     if (!f) { MessageBoxA(NULL, "No se pudo crear el archivo del ticket.", "Ticket", MB_ICONERROR); return; }
                     std::fwrite(texto.data(), 1, texto.size(), f);
                     std::fclose(f);
                     if (id == BTN_T_GUARDAR)
                         MessageBoxA(NULL, ("Ticket guardado en " + ruta).c_str(), "Ticket", MB_ICONINFORMATION);
                     else if ((INT_PTR)ShellExecuteA(NULL, "print", ruta.c_str(), NULL, NULL, SW_HIDE) <= 32)
                         MessageBoxA(NULL, "No se pudo enviar a la impresora (revise la impresora predeterminada).", "Ticket", MB_ICONWARNING);
                 });
}

static void accionAlertas() {
    const int hoy = hoyYmd();
    std::string o = "=== ALERTAS DE INVENTARIO ===\n\nSTOCK MINIMO (stock <= minimo):\n";
    const std::vector<int> s = g_inv.alertasStock();
    for (int i : s) { const Producto& p = g_inv.productos[(size_t)i]; o += formatear("  %-26.26s stock %4d / minimo %d\n", p.nombre, p.stock, p.stockMin); }
    if (s.empty()) o += "  (ninguno)\n";
    o += "\nPOR VENCER (en 15 dias o menos) / VENCIDOS:\n";
    const std::vector<int> v = g_inv.porVencer(hoy, 15);
    for (int i : v) {
        const Producto& p = g_inv.productos[(size_t)i];
        const int dias = diferenciaDias(hoy, p.vencimiento);
        o += formatear("  %-26.26s vence %s  (%s)\n", p.nombre, fechaTexto(p.vencimiento).c_str(),
                       dias < 0 ? "VENCIDO" : (std::to_string(dias) + " dias").c_str());
    }
    if (v.empty()) o += "  (ninguno)\n";
    o += "\nCosto del analisis: O(n) recorriendo el inventario.\n";
    ventanaTexto(g_main, "WndReporte", "Alertas de inventario", o, 620, 460, {});
}

static void accionLab() {
    const int hoy = hoyYmd();
    std::string intro = "LABORATORIO DE ALGORITMOS (resultados para el informe)\n"
                        "Pulse un boton para medir. Los tiempos dependen del equipo.\n\n";
    ventanaTexto(g_main, "WndLab", "Laboratorio de algoritmos - WndLab", intro, 1100, 640,
                 {{BTN_L_BUSQ, "Hash vs AVL vs Lineal"}, {BTN_L_ORD, "MergeSort vs QuickSort"},
                  {BTN_L_VUELTO, "Vuelto: Voraz vs PD"}, {BTN_L_HEAP, "Top-10: Max-Heap"}, {BTN_L_LIMPIAR, "Limpiar"},
                  {BTN_L_GRAFOS,"Grafos"},{BTN_L_FLUJO,"Flujo maximo"},
                  {BTN_L_BACK,"Backtracking"},{BTN_L_PROB,"Probabilisticos"},{BTN_L_PAR,"Paralelo"}},
                 [hoy](int id, std::string& t) {
                     switch (id) {
                     case BTN_L_BUSQ:    t += labBusquedas(hoy); break;
                     case BTN_L_ORD:     t += labOrdenamientos(hoy); break;
                     case BTN_L_VUELTO:  t += labVuelto(); break;
                     case BTN_L_HEAP:    t += labTopVendidos(); break;
                     case BTN_L_GRAFOS: t += labGrafos(); break;
                     case BTN_L_FLUJO: t += labFlujo(); break;
                     case BTN_L_BACK: t += labBacktracking(); break;
                     case BTN_L_PROB: t += labProbabilisticos(); break;
                     case BTN_L_PAR: t += labParalelo(); break;
                     case BTN_L_LIMPIAR: t.clear(); break;
                     }
                 });
}

static void accionLogistica() {
    std::string intro=formatear("Red logistica: %d nodos, %d rutas.\nAlmacen central y sucursales.\n",g_red.n(),g_red.m());
    ventanaTexto(g_main,"WndLogistica","Logistica de distribucion",intro,1100,600,
      {{BTN_RED_CARGAR,"Cargar red"},{BTN_RED_RUTA,"Dijkstra"},{BTN_RED_BF,"Bellman-Ford"},
       {BTN_RED_FLUJO,"Flujo maximo"},{BTN_RED_DFS,"Componentes (BFS/DFS)"},
       {BTN_RED_CAMIONES,"Camiones (Backtracking)"},{BTN_RED_DEMANDA,"Demanda (Monte Carlo)"}},
      [](int id,std::string&t){
        if(id==BTN_RED_CARGAR){sembrarRedEjemplo(g_red);if(!guardarLogistica(g_red))t+="\nADVERTENCIA: no se pudo guardar logistica.dat.\n";t+="\nRed de ejemplo cargada y guardada: "+std::to_string(g_red.n())+" nodos, "+std::to_string(g_red.m())+" rutas.\n";}
        else if(id==BTN_RED_RUTA){auto d=dijkstra(g_red,0);t+="\nCostos minimos desde "+g_red.nombre(0)+":\n";for(int i=0;i<g_red.n();i++)t+="  "+g_red.nombre(i)+": "+(d[(size_t)i]>=INF_GRAFO?"inalcanzable":soles(d[(size_t)i]))+"\n";}
        else if(id==BTN_RED_BF){std::vector<long long>d;std::vector<int>p;bool ok=bellmanFord(g_red,0,d,p);t+="\nBellman-Ford: "+std::string(ok?"sin ciclos negativos alcanzables":"ciclo negativo detectado")+"\n";}
        else if(id==BTN_RED_FLUJO){std::vector<std::vector<int>>f;long long corte=0;long long z=flujoMaximo(g_red,0,g_red.n()-1,f,corte);t+="\nFlujo maximo: "+std::to_string(z)+" cajas/dia; corte minimo: "+std::to_string(corte)+".\n";}
        else if(id==BTN_RED_DFS){auto o=dfs(g_red);t+="\nRecorrido DFS:";for(int x:o)t+=" "+g_red.nombre(x);t+="\n";}
        else if(id==BTN_RED_CAMIONES){std::vector<std::vector<int>>c;long long nod=0;int n=empaquetarPedidos({12,9,8,7,6,5},20,c,nod);t+="\nAsignacion: "+std::to_string(n)+" camiones; nodos explorados "+std::to_string(nod)+".\n";}
        else if(id==BTN_RED_DEMANDA)t+="\nProbabilidad estimada de quiebre (stock 30, demanda media 8 por 5 dias): "+formatear("%.1f%%",100*probabilidadQuiebreStock(30,8,2,5,20000))+"\n";
      });
}

// ==================================================================== WndMain
static void acomodar(int W, int H) {
    const int mg = 12, gap = 8, bw = (W - 2 * mg - gap * 8) / 9, y0 = 56, abajo = 134;
    const int ph = H - y0 - abajo - 30;
    const int izq = (W - 3 * mg) * 57 / 100, der = W - 3 * mg - izq;
    const int inferior=(W-3*mg)/2, inferiorDer=W-3*mg-inferior;
    for (int i = 0; i < 9; i++) MoveWindow(GetDlgItem(g_main, BTN_BUSCAR + i), mg + i * (bw + gap), mg, bw, 34, TRUE);
    MoveWindow(g_sepMain,mg,50,W-2*mg,2,TRUE);
    MoveWindow(g_lvProd, mg, y0, izq, ph, TRUE);
    MoveWindow(g_lvCarr, 2 * mg + izq, y0, der, ph, TRUE);
    MoveWindow(g_lblDetalle, mg, y0 + ph + 12, inferior, abajo - 12, TRUE);
    MoveWindow(g_lblTotalCaption,2*mg+inferior,y0+ph+12,inferiorDer,20,TRUE);
    MoveWindow(g_lblTotal, 2 * mg + inferior, y0 + ph + 34, inferiorDer, abajo - 34, TRUE);
    MoveWindow(g_lblEstado, mg, H - 24, W - 2 * mg, 20, TRUE);
}

static LRESULT CALLBACK WndMain(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE: {
        g_main = h;
        crearBoton(h, "Buscar (F2)", BTN_BUSCAR, 0, 0, 10, 10);
        crearBoton(h, "Quitar", BTN_QUITAR, 0, 0, 10, 10);
        crearBoton(h, "Vaciar carrito", BTN_VACIAR, 0, 0, 10, 10);
        crearBoton(h, "COBRAR (F5)", BTN_COBRAR, 0, 0, 10, 10, true);
        crearBoton(h, "Reponer +10", BTN_REPONER, 0, 0, 10, 10);
        crearBoton(h, "Alertas", BTN_ALERTAS, 0, 0, 10, 10);
        crearBoton(h, "Reporte", BTN_REPORTE, 0, 0, 10, 10);
        crearBoton(h, "Laboratorio", BTN_LAB, 0, 0, 10, 10);
        crearBoton(h, "Logistica", BTN_LOGISTICA, 0, 0, 10, 10);
        g_lvProd = crearListView(h, ID_LV_PROD, 0, 0, 10, 10);
        const char* cp[] = {"Codigo de barras", "Producto (clic = ordenar)", "Categoria", "Precio", "Stock", "Min", "Vence"};
        const int ap[] = {115, 200, 85, 60, 50, 40, 85};
        for (int i = 0; i < 7; i++) agregarColumna(g_lvProd, i, cp[i], ap[i], i == 3 || i == 4 || i == 5);
        g_lvCarr = crearListView(h, ID_LV_CARR, 0, 0, 10, 10);
        const char* cc[] = {"Carrito", "Cant", "P.Unit", "Subtotal"};
        const int ac[] = {200, 45, 65, 80};
        for (int i = 0; i < 4; i++) agregarColumna(g_lvCarr, i, cc[i], ac[i], i > 0);
        g_lblDetalle = crearEtiqueta(h, "", ID_DETALLE, 0, 0, 10, 10, SS_LEFT);
        g_lblTotalCaption=crearEtiqueta(h,"TOTAL",0,0,0,10,10,SS_LEFT);
        fuente(g_lblTotalCaption,g_fUIBold);
        g_lblTotal = crearEtiqueta(h, "S/ 0.00", ID_TOTAL, 0, 0, 10, 10, SS_CENTER | SS_CENTERIMAGE | WS_BORDER | SS_SUNKEN);
        fuente(g_lblTotal, g_fTotal);
        g_lblEstado = crearEtiqueta(h, "", ID_ESTADO, 0, 0, 10, 10, SS_LEFT);
        fuente(g_lblEstado,g_fUI);
        SendMessageA(g_lvProd,WM_SETFONT,(WPARAM)g_fUI,TRUE);
        SendMessageA(g_lvCarr,WM_SETFONT,(WPARAM)g_fUI,TRUE);
        for(int id=BTN_BUSCAR;id<=BTN_LOGISTICA;id++)fuente(GetDlgItem(h,id),g_fUI);
        fuente(g_lblDetalle,g_fUI);
        g_sepMain=crearEtiqueta(h,"",0,0,0,10,10,SS_ETCHEDHORZ);
        g_vista.clear();
        for (int i = 0; i < (int)g_inv.productos.size(); i++) g_vista.push_back(i);
        refrescarTodo();
        estado(formatear("%d productos | Hash: %d cubetas, cadena maxima %d | AVL: altura %d, %d rotaciones | Doble clic = agregar 1 unidad",
                         (int)g_inv.productos.size(), (int)g_inv.tabla().cubetas(), g_inv.tabla().maxCadena(),
                         g_inv.arbol().altura(), (int)g_inv.arbol().rotaciones()));
        return 0;
    }
    case WM_SIZE:
        if (w != SIZE_MINIMIZED) acomodar(LOWORD(l), HIWORD(l));
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mm = (MINMAXINFO*)l;
        mm->ptMinTrackSize.x = 1100;
        mm->ptMinTrackSize.y = 620;
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(w)) {
        case BTN_BUSCAR: ventanaBuscar(); break;
        case BTN_QUITAR: {
            const int fila = ListView_GetNextItem(g_lvCarr, -1, LVNI_SELECTED);
            if (fila >= 0) { g_carrito.quitar(fila); refrescarCarrito(); }
            break;
        }
        case BTN_VACIAR:
            if (!g_carrito.items.empty() && MessageBoxA(h, "Vaciar el carrito?", "Carrito", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                g_carrito.vaciar();
                refrescarCarrito();
            }
            break;
        case BTN_COBRAR: accionCobrar(); break;
        case BTN_REPONER: {
            const int idx = productoSeleccionado();
            if (idx < 0 || (size_t)idx >= g_inv.productos.size()) { MessageBoxA(h, "Seleccione un producto de la lista.", "Reponer", MB_ICONINFORMATION); break; }
            g_inv.reponerStock(g_inv.productos[(size_t)idx].id, 10);
            g_inv.guardar(ARCHIVO_PRODUCTOS);
            llenarProductos();
            estado("Stock repuesto: +10 unidades de " + std::string(g_inv.productos[(size_t)idx].nombre));
            break;
        }
        case BTN_ALERTAS: accionAlertas(); break;
        case BTN_REPORTE:
            ventanaTexto(h, "WndReporte", "Reporte de ventas del dia", reporteDelDia(g_inv, ARCHIVO_VENTAS, hoyYmd()), 640, 560, {});
            break;
        case BTN_LAB: accionLab(); break;
        case BTN_LOGISTICA: accionLogistica(); break;
        }
        return 0;
    case WM_CTLCOLORSTATIC:
        if((HWND)l==g_lblEstado){SetTextColor((HDC)w,RGB(70,70,70));SetBkMode((HDC)w,TRANSPARENT);return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);}
        break;
    case WM_NOTIFY: {
        NMHDR* nh = (NMHDR*)l;
        if(nh->code==NM_CUSTOMDRAW&&(nh->hwndFrom==g_lvProd||nh->hwndFrom==g_lvCarr)){
            NMLVCUSTOMDRAW*cd=(NMLVCUSTOMDRAW*)l;
            if(cd->nmcd.dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
            if(cd->nmcd.dwDrawStage==CDDS_ITEMPREPAINT){
                const int row=(int)cd->nmcd.dwItemSpec;
                cd->clrText=RGB(0,0,0);
                if(nh->hwndFrom==g_lvProd){
                    const int idx=(int)cd->nmcd.lItemlParam;
                    cd->clrTextBk=(row%2==0)?RGB(255,255,255):RGB(245,245,245);
                    if(idx>=0&&idx<(int)g_inv.productos.size()){
                        const Producto&p=g_inv.productos[(size_t)idx];
                        if(p.stock<=p.stockMin)cd->clrTextBk=RGB(255,220,220);
                        else if(diferenciaDias(hoyYmd(),p.vencimiento)<=7)cd->clrTextBk=RGB(255,245,210);
                    }
                }else cd->clrTextBk=(row%2==0)?RGB(255,255,255):RGB(245,245,245);
                if(cd->nmcd.uItemState&CDIS_SELECTED){cd->clrTextBk=RGB(204,228,247);cd->clrText=RGB(0,0,0);}
                return CDRF_NEWFONT;
            }
            return CDRF_DODEFAULT;
        }
        if (nh->hwndFrom != g_lvProd) break;
        if (nh->code == LVN_COLUMNCLICK) {
            static int ultima = -1;
            static bool desc = false;
            const int col = ((NMLISTVIEW*)l)->iSubItem;
            const Criterio crit[] = {POR_NOMBRE, POR_NOMBRE, POR_NOMBRE, POR_PRECIO, POR_STOCK, POR_STOCK, POR_VENCIMIENTO};
            if (col == 0 || col == 2 || col == 5) return 0;          // columnas sin ordenamiento
            desc = (col == ultima) ? !desc : false;
            ultima = col;
            ordenarVista(crit[col], desc);
        } else if (nh->code == NM_DBLCLK) {
            const int idx = productoSeleccionado();
            if (idx >= 0) agregarProducto(h, idx, 1);
        }
        break;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

static void registrar(const char* nombre, WNDPROC proc) {
    WNDCLASSEXA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.hInstance = instancia();
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = nombre;
    RegisterClassExA(&wc);
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int mostrar) {
    char ruta[MAX_PATH];                                         // trabajar en la carpeta del .exe
    if (GetModuleFileNameA(NULL, ruta, MAX_PATH)) {
        char* sep = strrchr(ruta, '\\');
        if (sep) { *sep = '\0'; SetCurrentDirectoryA(ruta); }
    }
    INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&icc);

    if (!g_inv.cargar(ARCHIVO_PRODUCTOS)) { g_inv.sembrar(hoyYmd()); g_inv.guardar(ARCHIVO_PRODUCTOS); }
    cargarClientes();
    bool redCargada=false;
    if(!cargarLogistica(g_red,redCargada)||!redCargada){sembrarRedEjemplo(g_red);if(!guardarLogistica(g_red))estado("ADVERTENCIA: no se pudo guardar logistica.dat");}

    g_fTotal = crearFuente(38, true);
    g_fMono = crearFuente(15, false, "Consolas");
    g_fUI = crearFuente(10*96/72, false, "Segoe UI");
    g_fUIBold = crearFuente(10*96/72, true, "Segoe UI");
    registrar("WndMain", WndMain);
    registrar("WndBuscar", WndBuscar);
    registrar("WndPago", WndPago);
    registrar("WndTicket", WndTexto);
    registrar("WndReporte", WndTexto);
    registrar("WndLab", WndTexto);
    registrar("WndLogistica", WndTexto);

    HWND w = CreateWindowExA(0, "WndMain", "Optimizacion de un Sistema de Logistica y Distribucion - ADA | Modulo de Ventas", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                             CW_USEDEFAULT, CW_USEDEFAULT, 1240, 740, NULL, NULL, instancia(), NULL);
    if (!w) return 1;
    ShowWindow(w, mostrar);
    UpdateWindow(w);

    ACCEL teclas[] = {{FVIRTKEY, VK_F2, BTN_BUSCAR}, {FVIRTKEY, VK_F5, BTN_COBRAR}, {FVIRTKEY, VK_DELETE, BTN_QUITAR}};
    HACCEL acel = CreateAcceleratorTableA(teclas, 3);
    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (!TranslateAcceleratorA(w, acel, &msg)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    }
    DestroyAcceleratorTable(acel);
    return (int)msg.wParam;
}

// Bloques 1-6: cambio solo estético de fuentes, colores, espaciado y distribución de controles; no altera la lógica de negocio.
