// Complejidad: mergesort O(n log n), espacio O(n); Monte Carlo O(muestras/hilos). Sílabo ADA, semanas 16-17: paralelismo. Correctitud: se combinan segmentos ordenados y se suman conteos independientes.
#pragma once
#include "algoritmos.h"
Metricas mergeSortParalelo(std::vector<int>&,int umbralHilos=4);
double monteCarloPiParalelo(long long,int);
std::string labParalelo();
