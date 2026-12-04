# 🛒 Sistema de Optimización de Logística y Distribución (ADA)

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![Plataforma](https://img.shields.io/badge/plataforma-Windows%2010%2F11-0078D6)
![WinAPI](https://img.shields.io/badge/GUI-WinAPI-lightgrey)
![Pruebas](https://img.shields.io/badge/pruebas-64%20%2F%2064-brightgreen)

Aplicación de escritorio para un supermercado, escrita en **C++17** con interfaz nativa de **Windows (WinAPI)**. Es el Proyecto Final del curso **Análisis y Diseño de Algoritmos (ADA)**, periodo 2026-2. Parte de un módulo de ventas (caja, promociones, IGV, vuelto, crédito, boleta, reportes) y lo extiende a la cadena de suministro: rutas, flujo máximo, carga de camiones, simulación de riesgo y cómputo paralelo.

Cada decisión de diseño está justificada con análisis de complejidad y mediciones reales, accesibles desde un laboratorio integrado en la propia interfaz.

---

## 📑 Contenido

1. [Características](#-características)
2. [Resultados destacados](#-resultados-destacados)
3. [Requisitos y ejecución](#️-requisitos-y-ejecución)
4. [Arquitectura](#-arquitectura)
5. [Interfaz](#️-interfaz)
6. [Persistencia](#-persistencia-de-datos)
7. [Complejidad de los algoritmos](#-complejidad-de-los-algoritmos)
8. [Mapeo con el sílabo](#-mapeo-con-el-sílabo)
9. [Limitaciones conocidas](#️-limitaciones-conocidas)
10. [Equipo](#-equipo)

---

## ✨ Características

### 🛒 Unidad 1 – Módulo de ventas e inventario

| Funcionalidad | Técnica | Costo |
|---|---|---|
| Búsqueda por código de barras / ID | **Tabla hash** (djb2, encadenamiento, rehash con factor de carga ≤ 0.75) | O(1) promedio |
| Búsqueda por nombre | **Árbol AVL** (rotaciones LL, LR, RR, RL) | O(log n) |
| Autocompletado (hasta 10 sugerencias) | **Búsqueda binaria** de límite inferior | O(log n + k) |
| Promociones 3x2 y combo Leche + Pan (10 %) | **Algoritmo voraz** (mayor ahorro inmediato en cada paso) | O(U·P) |
| Descuento por volumen (5 % si neto ≥ S/ 100) e IGV 18 % | Aritmética en céntimos enteros | O(1) |
| Vuelto con el menor número de piezas | **Voraz** contrastado con **Programación Dinámica** | O(d) vs O(d·V) |
| Ordenamiento del inventario por 4 criterios | **Merge Sort** (estable) y **Quick Sort**, con métricas | O(n log n) |
| Top 10 más vendidos | **Max-Heap** (construcción de Floyd) | O(n + k log n) |
| Reporte diario por franja horaria | **Sumas prefijas** | O(1) por consulta |
| Alertas de stock y vencimiento | Aritmética de fechas propia (días desde 1970-01-01) | O(n) |
| Crédito de clientes | Puntaje = pagos a tiempo − 3 × moras ≥ 5 y deuda + compra ≤ límite | O(1) |
| Boleta electrónica | Guardar en `.txt` o imprimir | — |

Medios de pago: efectivo (cobro truncado a múltiplos de S/ 0.10 a favor del consumidor), tarjeta, Yape/Plin y crédito.

### 🚚 Unidad 2 – Logística y toma de decisiones

| Funcionalidad | Técnica | Costo |
|---|---|---|
| Recorrido de la red y componentes conexas | **BFS** y **DFS** iterativo (pila explícita) | O(V + E) |
| Ruta de menor costo desde el almacén | **Dijkstra** con Min-Heap y eliminación perezosa | O((V + E) log V) |
| Validación de costos y ciclos negativos | **Bellman-Ford** con parada anticipada | O(V·E) |
| Capacidad máxima de envío y corte mínimo | **Edmonds-Karp** sobre matriz residual (verifica flujo = corte) | O(V·E²) teórico |
| Empaquetado de pedidos en camiones | **Backtracking** con poda por cota y por simetría (bin packing) | Exponencial con poda |
| Riesgo de quiebre de stock | **Monte Carlo** (demanda normal truncada en 0) | O(S·D) |

### 🧪 Laboratorio de algoritmos

- **Backtracking:** N-Reinas (1 ≤ n ≤ 32) y Sudoku con heurística de celda más restringida (MRV).
- **Probabilísticos:** Monte Carlo (estimación de π y quiebre de stock) y Quick Sort aleatorio (Las Vegas).
- **Paralelismo:** Merge Sort y Monte Carlo con `std::thread` para medir *speedup* y eficiencia (ley de Amdahl).
- **9 experimentos** que reportan tiempos, comparaciones, nodos explorados y error, ejecutables desde la ventana *Laboratorio*.

---

## 📊 Resultados destacados

Medidos con el propio laboratorio (los tiempos dependen del equipo; los conteos de nodos, flujos y cortes son deterministas).

| Comparación | Resultado |
|---|---|
| Hash vs búsqueda lineal por código (10 000 productos) | **442×** más rápido |
| AVL vs búsqueda lineal por nombre | **143×** más rápido |
| Max-Heap vs ordenar todo (top 10 de 100 000) | **8 a 12×** más rápido |
| Vuelto voraz vs PD con el sol peruano | Siempre coinciden |
| Vuelto con sistema {1, 3, 4}, monto 6 | Voraz: 3 piezas · PD: 2 piezas (óptimo) |
| N-Reinas n = 12 | 3 066 nodos explorados (espacio de ~8.9 × 10¹² asignaciones) |
| Sudoku clásico (MRV) | 51 asignaciones |
| Flujo máximo vs corte mínimo | Iguales en todas las pruebas |
| Prob. de quiebre (stock 30, demanda media 8, 5 días) | ≈ 98.7 % |

**Red logística de ejemplo** (almacén y 5 sucursales, 9 aristas): costos mínimos desde el almacén de S/ 12.00, 16.00, 9.00, 15.00 y 18.00. La Sucursal 4 cuesta S/ 15.00 pasando por la Sucursal 3, en lugar de S/ 21.00 directo. El flujo máximo hacia la Sucursal 5 es de **90 cajas/día**, igual al corte mínimo.

---

## ⚙️ Requisitos y ejecución

### Requisitos

- **Sistema operativo:** Windows 10/11 (la interfaz). Las pruebas de consola también compilan en Linux.
- **Compilador:** MinGW-w64 con GCC 11 o superior.
- **Estándar:** C++17.
- **Hardware:** 4 GB de RAM; para medir paralelismo conviene un procesador de 4 núcleos o más.

### Compilar la aplicación gráfica

Desde la raíz del proyecto (PowerShell o CMD):

```bash
mkdir output
g++ -std=c++17 -O2 -Wall -Wextra -pthread -mwindows main.cpp producto.cpp venta.cpp grafo.cpp backtracking.cpp probabilisticos.cpp paralelo.cpp -o output\main.exe -lgdi32 -lcomctl32 -lshell32 -luser32 -lcomdlg32
```

> `-mwindows` oculta la consola y ejecuta la aplicación como ventana nativa. `-pthread` es necesario por los módulos con hilos.

### Compilar y ejecutar las pruebas (64 comprobaciones)

Windows:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pthread pruebas.cpp producto.cpp venta.cpp grafo.cpp backtracking.cpp probabilisticos.cpp paralelo.cpp -o pruebas.exe
.\pruebas.exe
```

Linux:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pthread -o pruebas pruebas.cpp producto.cpp venta.cpp grafo.cpp backtracking.cpp probabilisticos.cpp paralelo.cpp
./pruebas
```

Salida esperada:

```
Resultado: 64 correctas, 0 con fallo
```

---

## 📂 Arquitectura

La lógica algorítmica está separada de la interfaz.

| Archivo | Responsabilidad |
|---|---|
| `algoritmos.h` | Núcleo: `TablaHash`, `ArbolAVL`, `MaxHeap`, `MinHeap`, Merge/Quick Sort, búsqueda de límite inferior, vuelto voraz y PD, sumas prefijas, aritmética de fechas, cronómetro y métricas |
| `producto.h/.cpp` | Inventario: catálogo inicial, CRUD, índices (hash, AVL, arreglo ordenado), alertas, ordenamiento, laboratorios de búsqueda y ordenamiento |
| `venta.h/.cpp` | Carrito, promociones, IGV, pago, crédito, finalización de venta, boleta, reporte del día, clientes |
| `grafo.h/.cpp` | Grafo con listas de adyacencia, BFS, DFS, componentes, Dijkstra, Bellman-Ford, Edmonds-Karp, persistencia de la red |
| `backtracking.h/.cpp` | N-Reinas, Sudoku (MRV), empaquetado de pedidos |
| `probabilisticos.h/.cpp` | Monte Carlo, probabilidad de quiebre, Quick Sort aleatorio (Las Vegas) |
| `paralelo.h/.cpp` | Merge Sort paralelo y Monte Carlo paralelo con hilos |
| `ui.h` | Utilidades WinAPI: controles, fuentes, ListView, bucle modal, centrado |
| `main.cpp` | Punto de entrada y ventanas: `WndMain`, `WndBuscar`, `WndPago`, `WndTicket`, `WndReporte`, `WndLab`, `WndLogistica` |
| `pruebas.cpp` | 64 pruebas automáticas y resumen del laboratorio |

Cada archivo de código inicia con un comentario de tres líneas: complejidad, semana del sílabo y correctitud.

---

## 🖥️ Interfaz

Siete ventanas; las secundarias son modales. **Enter** confirma y **Esc** cancela.

| Ventana | Función |
|---|---|
| Principal | Lista de productos, carrito, desglose de descuentos y TOTAL. Barra de estado con métricas de hash y AVL |
| Buscar | Código de barras (hash) y nombre con autocompletado (binaria) |
| Cobrar | Medio de pago y vuelto en vivo (óptimo PD y voraz). *Confirmar* solo se habilita si el pago es válido |
| Boleta | Vista de la boleta; guardar en `.txt` o imprimir |
| Reporte / Alertas | Reporte del día o alertas de inventario |
| Laboratorio | Experimentos de rendimiento (hash/AVL/lineal, sorts, vuelto, heap, grafos, flujo, backtracking, probabilísticos, paralelo) |
| Logística | Cargar red, Dijkstra, Bellman-Ford, flujo máximo, DFS, camiones y demanda (Monte Carlo) |

**Atajos:** `F2` buscar · `F5` cobrar · `Supr` quitar · doble clic agrega 1 unidad · clic en el encabezado de columna ordena la lista (otro clic invierte).

**Estilo:** tipografía *Segoe UI*, filas alternas (zebra striping) y alertas visuales: **rojo** si el stock es menor o igual al mínimo y **amarillo** si vence en 7 días o menos, visibles incluso con la fila seleccionada.

---

## 💾 Persistencia de datos

Archivos binarios con validación al cargar (lectura a estructura temporal y reemplazo solo si todo es correcto, patrón *todo o nada*).

| Archivo | Firma | Contenido |
|---|---|---|
| `datos.dat` | `SMV1` | Inventario (catálogo inicial de 30 productos) |
| `clientes.dat` | `SMC1` | Clientes y deudas (5 clientes de prueba) |
| `logistica.dat` | `SML1` | Red logística: nodos y aristas (costo y capacidad) |
| `ventas.dat` | — | Registros de venta de tamaño fijo, solo se añaden al final |
| `ticket_NNNNNN.txt` | — | Boleta en texto plano (46 columnas) |

> El formato binario depende del compilador y la plataforma, por lo que los archivos son válidos para el mismo ejecutable.

---

## 📈 Complejidad de los algoritmos

| Algoritmo | Tiempo | Espacio |
|---|---|---|
| Tabla hash | O(1) promedio | O(n) |
| Árbol AVL | O(log n) | O(n) |
| Autocompletado (binaria) | O(log n + k) | O(1) |
| Promociones (voraz) | O(U·P) | O(P) |
| Vuelto voraz / PD | O(d) / O(d·V) | O(1) / O(V) |
| Merge Sort / Quick Sort | O(n log n) / O(n log n) prom., O(n²) peor | O(n) / O(log n) |
| Max-Heap (top-k) | O(n + k log n) | O(n) |
| BFS / DFS / componentes | O(V + E) | O(V) |
| Dijkstra | O((V + E) log V) | O(V + E) |
| Bellman-Ford | O(V·E) | O(V) |
| Edmonds-Karp | O(V·E²) teórico; O(V³·E) con matriz | O(V²) |
| N-Reinas / Bin packing | Exponencial con poda | O(n) |
| Monte Carlo | O(N) | O(1) |
| Quick Sort aleatorio | O(n log n) esperado | O(log n) |
| Merge Sort / Monte Carlo paralelo | O((n/p) log n + n) / O(N/p) | O(n) / O(p) |

---

## 🎓 Mapeo con el sílabo

| Unidad | Tema | Algoritmo / Estructura | Ubicación |
|---|---|---|---|
| 1 | Búsqueda y estructuras | Tabla hash, AVL, búsqueda binaria | `algoritmos.h` |
| 1 | Divide y vencerás | Merge Sort, Quick Sort | `algoritmos.h` |
| 1 | Algoritmos voraces | Promociones, vuelto rápido | `venta.cpp` |
| 1 | Programación dinámica | Vuelto óptimo (mín. piezas) | `algoritmos.h` |
| 1 | Montículos y prefijos | Max-Heap, sumas prefijas | `algoritmos.h`, `venta.cpp` |
| 2 | Grafos | BFS, DFS, Dijkstra, Bellman-Ford | `grafo.cpp` |
| 2 | Flujo en redes | Edmonds-Karp, corte mínimo | `grafo.cpp` |
| 2 | Backtracking | N-Reinas, Sudoku, bin packing | `backtracking.cpp` |
| 2 | Probabilísticos | Monte Carlo, Las Vegas | `probabilisticos.cpp` |
| 2 | Paralelismo | Merge Sort y Monte Carlo con hilos | `paralelo.cpp` |

---

## ⚠️ Limitaciones conocidas

- La promoción voraz (mayor ahorro inmediato) es una heurística; no se demostró óptima en todos los casos.
- El flujo máximo usa matriz de capacidades (memoria O(V²)), limitado a 2000 vértices.
- El bin packing exacto es exponencial: para más de ~20 pedidos conviene una heurística como First Fit Decreasing.
- Los experimentos del laboratorio se ejecutan en el hilo de la interfaz, por lo que la ventana no responde mientras miden.
- Los botones *Camiones* y *Demanda* usan datos fijos; *Cargar red* vuelve a sembrar la red de ejemplo.
- El reporte del día lee todo `ventas.dat` (O(H)); la escritura de la venta no es atómica.

La lista completa y las mejoras propuestas están en el informe final.

---

## 📄 Documentación

El informe final (`Informe_Final_Sistema_de_Ventas_ADA.pdf`) incluye el marco teórico, pseudocódigo de los 25 algoritmos, análisis de eficiencia, plan de las 64 pruebas, resultados del laboratorio, cronograma, presupuesto y anexos.

---

## 👥 Equipo

| Integrante |
|---|
| Checma Montalvo, Jesus Vidal |
| Coaguila Alave, Jose Enrique |
| Flores Flores, Emerson Aldair |
| Ramos Vilca, Francy Gimena |

Curso: Análisis y Diseño de Algoritmos (ADA) · 2026-2 · Entrega final: 04/12/2026
