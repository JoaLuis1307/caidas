#pragma once
#include <Arduino.h>
class CloudLocation;
#include "EstadoNodos.h"
extern bool conectadoD1, conectadoD2;
extern bool gpsValidoD1, gpsValidoD2;
extern bool caidaD1, caidaD2;
// Variables sincronizadas con el Thing de Arduino Cloud (11 propiedades).
extern float bpm_t1, oxino_t1;
extern float bpm_t2, oxigeno_t2;
extern CloudLocation ubicacion_t1, ubicacion_t2;
extern String texto_aviso;
extern bool cloudIniciado;
bool credencialesCloudCompletas();
void iniciarCloud();
void prepararVariablesCloud(const PanelNodos::Estado* nodos,uint32_t ahora);

void atenderCloud();
bool cloudConectado();
