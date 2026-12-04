// Complejidad: Monte Carlo O(muestras), quicksort aleatorio promedio O(n log n), peor O(n²); espacio O(n) de pila. Sílabo ADA, semana 15: algoritmos probabilísticos. Correctitud: muestreo uniforme y partición mantienen el resultado requerido.
#pragma once
#include "algoritmos.h"
double monteCarloPi(long long muestras,unsigned semilla=12345);
double probabilidadQuiebreStock(int,double,double,int,long long,unsigned semilla=98765);
Metricas quickSortAleatorio(std::vector<int>&,unsigned semilla=12345);
std::string labProbabilisticos();
