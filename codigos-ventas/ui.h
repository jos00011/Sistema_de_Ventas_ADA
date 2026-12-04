// ============================================================================
//  ui.h  -  Funciones auxiliares WinAPI (CreateWindow de controles, fuentes,
//           bucle modal).  Se compila en ANSI para usar char[] como en las structs.
// ============================================================================
#pragma once
#ifdef UNICODE
#undef UNICODE
#endif
#ifdef _UNICODE
#undef _UNICODE
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>

inline HINSTANCE instancia() { return GetModuleHandleA(NULL); }

inline HFONT fuenteBase() {
    static HFONT f = CreateFontA(-13,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
      OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,FF_DONTCARE,
      "Segoe UI");
    return f;
}
inline void fuente(HWND h, HFONT f = NULL) {
    SendMessageA(h, WM_SETFONT, (WPARAM)(f ? f : fuenteBase()), TRUE);
}
inline HFONT crearFuente(int alto, bool negrita, const char* nombre = "Segoe UI") {
    return CreateFontA(-alto, 0, 0, 0, negrita ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FF_DONTCARE, nombre);
}

inline HWND crearControl(HWND padre, const char* clase, const char* texto, DWORD estilo, int id,
                         int x, int y, int w, int h, DWORD estiloEx = 0) {
    HWND c = CreateWindowExA(estiloEx, clase, texto, WS_CHILD | WS_VISIBLE | estilo, x, y, w, h, padre,
                             (HMENU)(INT_PTR)id, instancia(), NULL);
    fuente(c);
    return c;
}
inline HWND crearBoton(HWND p, const char* t, int id, int x, int y, int w, int h, bool defecto = false) {
    return crearControl(p, "BUTTON", t, WS_TABSTOP | (defecto ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON), id, x, y, w, h);
}
inline HWND crearEtiqueta(HWND p, const char* t, int id, int x, int y, int w, int h, DWORD extra = 0) {
    return crearControl(p, "STATIC", t, extra, id, x, y, w, h);
}
inline HWND crearEdit(HWND p, int id, int x, int y, int w, int h, DWORD extra = 0) {
    return crearControl(p, "EDIT", "", WS_TABSTOP | ES_AUTOHSCROLL | extra, id, x, y, w, h, WS_EX_CLIENTEDGE);
}
inline HWND crearRadio(HWND p, const char* t, int id, int x, int y, int w, int h, bool grupo) {
    return crearControl(p, "BUTTON", t, WS_TABSTOP | BS_AUTORADIOBUTTON | (grupo ? WS_GROUP : 0), id, x, y, w, h);
}
inline HWND crearListView(HWND p, int id, int x, int y, int w, int h) {
    HWND lv = crearControl(p, WC_LISTVIEWA, "", WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                           id, x, y, w, h, WS_EX_CLIENTEDGE);
    ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    return lv;
}
inline void agregarColumna(HWND lv, int idx, const char* t, int ancho, bool derecha = false) {
    LVCOLUMNA c;
    ZeroMemory(&c, sizeof(c));
    c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
    c.fmt = derecha ? LVCFMT_RIGHT : LVCFMT_LEFT;
    c.cx = ancho;
    c.pszText = const_cast<char*>(t);
    c.iSubItem = idx;
    SendMessageA(lv, LVM_INSERTCOLUMNA, (WPARAM)idx, (LPARAM)&c);
}
inline int insertarFila(HWND lv, int fila, const char* texto, LPARAM dato) {
    LVITEMA it;
    ZeroMemory(&it, sizeof(it));
    it.mask = LVIF_TEXT | LVIF_PARAM;
    it.iItem = fila;
    it.pszText = const_cast<char*>(texto);
    it.lParam = dato;
    return (int)SendMessageA(lv, LVM_INSERTITEMA, 0, (LPARAM)&it);
}
inline void textoCelda(HWND lv, int fila, int col, const std::string& t) {
    LVITEMA it;
    ZeroMemory(&it, sizeof(it));
    it.iSubItem = col;
    it.pszText = const_cast<char*>(t.c_str());
    SendMessageA(lv, LVM_SETITEMTEXTA, (WPARAM)fila, (LPARAM)&it);
}
inline LPARAM datoFila(HWND lv, int fila) {
    LVITEMA it;
    ZeroMemory(&it, sizeof(it));
    it.mask = LVIF_PARAM;
    it.iItem = fila;
    SendMessageA(lv, LVM_GETITEMA, 0, (LPARAM)&it);
    return it.lParam;
}

inline std::string leerTexto(HWND h) {
    int n = GetWindowTextLengthA(h);
    std::string s((size_t)n + 1, '\0');
    GetWindowTextA(h, &s[0], n + 1);
    s.resize((size_t)n);
    return s;
}
inline std::string recortar(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
inline std::string aCRLF(const std::string& s) {                  // los EDIT multilinea exigen \r\n
    std::string o;
    for (char c : s) { if (c == '\n') o += '\r'; o += c; }
    return o;
}
// "12.50" o "12,50" -> centimos (redondeo al centimo mas cercano); -1 si es invalido
inline long long parsearCentimos(const std::string& texto) {
    std::string t = recortar(texto);
    if (t.empty()) return -1;
    for (char& c : t) if (c == ',') c = '.';
    char* fin = NULL;
    double v = std::strtod(t.c_str(), &fin);
    if (fin == t.c_str() || *fin != '\0' || v < 0 || v > 10000000.0) return -1;
    return (long long)(v * 100.0 + 0.5);
}

// Bucle de mensajes modal: deshabilita al propietario hasta que se cierre `dlg`.
// Enter -> IDOK, Escape -> IDCANCEL (los gestiona cada ventana).
inline void ejecutarModal(HWND dlg, HWND propietario) {
    EnableWindow(propietario, FALSE);
    ShowWindow(dlg, SW_SHOW);
    UpdateWindow(dlg);
    MSG m;
    while (IsWindow(dlg)) {
        BOOL r = GetMessageA(&m, NULL, 0, 0);
        if (r <= 0) { if (r == 0) PostQuitMessage((int)m.wParam); break; }
        if (m.message == WM_KEYDOWN && (m.hwnd == dlg || IsChild(dlg, m.hwnd))) {
            char clase[16] = "";
            GetClassNameA(m.hwnd, clase, sizeof(clase));
            const bool enBoton = (lstrcmpiA(clase, "Button") == 0);   // Enter sobre un boton lo pulsa
            if (m.wParam == VK_RETURN && !enBoton) { PostMessageA(dlg, WM_COMMAND, IDOK, 0); continue; }
            if (m.wParam == VK_ESCAPE) { PostMessageA(dlg, WM_COMMAND, IDCANCEL, 0); continue; }
        }
        if (!IsDialogMessageA(dlg, &m)) { TranslateMessage(&m); DispatchMessageA(&m); }
    }
    EnableWindow(propietario, TRUE);
    SetForegroundWindow(propietario);
}

inline void centrar(HWND h, HWND padre) {
    RECT a, b;
    GetWindowRect(h, &a);
    GetWindowRect(padre, &b);
    int x = b.left + ((b.right - b.left) - (a.right - a.left)) / 2;
    int y = b.top + ((b.bottom - b.top) - (a.bottom - a.top)) / 2;
    SetWindowPos(h, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}
