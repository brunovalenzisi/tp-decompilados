#ifndef _CPU_H_
#define _CPU_H_

#include <utils/gutils.h>

extern bool interrumpido; 
extern t_config* config;
extern t_log* logger;




void handshakeKernel(char* id_cpu, int socketKI, int socketKD);

/**
 * @brief Realiza el handshake con la Memoria (a implementar).
 */
void handshakeMemoria();

/**
 * @brief Escucha por interrupciones enviadas desde el Kernel.
 * @param arg Puntero al socket de interrupciones.
 * @return NULL.
 */
void* escuchar_interrupt(void* arg);

/**
 * @brief Función principal que inicializa la configuración, los logs y los sockets para la CPU.
 * @param argc Número de argumentos.
 * @param argv Arreglo de argumentos.
 * @return 0 si el programa se ejecuta correctamente.
 */

// Variables globales

extern bool interrumpido;  // Estado de la interrupción
extern t_config* config;   // Configuración cargada desde archivo
extern t_log* logger;      // Logger para la CPU


#endif
