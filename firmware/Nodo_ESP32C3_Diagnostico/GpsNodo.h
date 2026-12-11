#pragma once
#include <Arduino.h>
bool ubicacionGPSValida();
void mostrarUbicacionGPS();
void solicitarUbicacionGPS();
void leerGPS();
void inicializarGPS();
double latitudGPS();
double longitudGPS();
bool satelitesGPSValidos();
unsigned long numeroSatelitesGPS();
unsigned long caracteresGPS();
unsigned long sentenciasValidasGPS();
unsigned long sentenciasConFixGPS();
unsigned long checksumFallidoGPS();
