#pragma once
#include <Arduino.h>
bool biometriaReciente();
void calcularBiometria();
void leerMAX30102();
void inicializarBiometria();
// Aplica un nivel de calibracion del MAX30102 (0 SUAVE, 1 NORMAL, 2 FUERTE).
bool aplicarPerfilMAX(uint8_t perfil, bool guardar = true);
