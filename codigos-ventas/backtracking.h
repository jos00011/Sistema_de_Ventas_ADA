// Complejidad: N-reinas O(n!) peor caso, Sudoku O(9^E), bin packing exponencial; espacio O(n+E). Sílabo ADA, semana 13: backtracking y poda. Correctitud: la búsqueda prueba cada opción válida y retrocede al violar restricciones.
#pragma once
#include "algoritmos.h"
bool nReinas(int,std::vector<int>&,long long&);
bool resolverSudoku(std::vector<std::vector<int>>&,long long&);
int empaquetarPedidos(const std::vector<int>&,int,std::vector<std::vector<int>>&,long long&);
std::string labBacktracking();
