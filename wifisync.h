#pragma once
#include <Arduino.h>
#include "pet.h"
#include "weather.h"
#include "stackchan.h"

// Wi-Fi: la hora por NTP, el tiempo
// real para el fondo y, con USB, el control por voz desde Stack-chan.
//
// Configuracion: la placa abre un punto de acceso "TamaPoke" con una pagina
// (192.168.4.1) donde se escriben la red, la contraseña y (opcional) la ciudad
// y el punto de acceso MCP de xiaozhi.me desde el movil.
// Se guardan en la NVS y la placa no enseña nunca las redes ni las claves.
//
// Tarea de red (nucleo 0, no congela la pantalla): el tiempo cada hora; con
// USB y punto MCP configurado se queda conectada y atiende a xiaozhi (MCP por
// WebSocket): Stack-chan ve unas herramientas (estado, comer, jugar...) y las
// ordenes se ejecutan en el bucle principal (netTakeCommand/netGiveResult).

#define WIFI_AP_NAME "TamaPoke"

bool wifiHasCreds();
void wifiPortalStart(bool easyRegions);  // la casilla de las regiones faciles sale como esta
bool wifiPortalActive();
bool wifiPortalLoop();  // atiende la pagina; true justo cuando se guardo una red
bool wifiPortalEasy();  // tras guardar: como dejaron la casilla de las regiones faciles (issue #13)
void wifiPortalStop();

void netBegin();            // arranca la tarea de red (al final de setup)
void netRadioTake();        // la pagina "Meet" se queda la radio (para Stack-chan y el movil)
void netRadioGive();        // y la devuelve: la tarea de red vuelve a conectar
void netSetUsb(bool usb);   // con USB se queda conectada para Stack-chan
void netSetAwake(bool awake);  // con bateria, tambien mientras la placa esta despierta (power.h netStayOnline)
bool netRadioOn();         // la radio Wi-Fi esta encendida: la CPU no debe hacer light sleep
bool netSleepTake();        // antes de dormir la CPU: true solo con la radio apagada (y no se enciende hasta netSleepGive)
void netSleepGive();
Weather weatherNow();       // el ultimo tiempo (valid = false si no hay o es viejo)
void weatherRefresh();      // pedir el tiempo ya (consola WX)
// hora UTC recibida del NTP desde la ultima llamada (al arrancar y cada hora,
// con el tiempo): el bucle principal corrige el reloj con ella
bool netTimeTake(uint32_t &utc);
// la ciudad del portal, cuando la tarea de red la busca: 1 = puesta (hora y tiempo ya van
// con ella), 2 = no se encontro; 0 = nada nuevo desde la ultima llamada
uint8_t netPlaceNews();
bool mcpConfigured();
bool mcpOnline();           // xiaozhi conectado ahora mismo
uint32_t netStackFree();    // lo minimo que le ha quedado libre a la pila de la tarea de red (bytes; HEALTH)

// orden de Stack-chan para el bucle principal: tool = MCP_* (stackchan.h)
struct NetCmd {
  uint32_t seq;
  uint8_t tool, a, b;  // a, b: argumentos (stackchanArgs)
};
bool netTakeCommand(NetCmd &c);                      // no bloquea
void netGiveResult(uint32_t seq, const char *text);  // respuesta para Stack-chan
