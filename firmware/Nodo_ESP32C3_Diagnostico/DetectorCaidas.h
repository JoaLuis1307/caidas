#pragma once
#include <Arduino.h>
void activarAlerta(bool auxilioManual = false);
void cancelarAlerta();
void controlarBuzzer();
float calcularOrientacion();
void registrarImpacto();
void detectarCaida();
