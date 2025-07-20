#ifndef _PLANI_MEDIO_PLAZO_H_
#define _PLANI_MEDIO_PLAZO_H_
#include "kernel.h"
#include "bus.h"


typedef struct {
    char* nombre_io;
    t_lista* instancias; // Lista de t_instancia_io*
    t_cola* cola_procesos; // Cola común
    int cantidad_instancias;
    sem_t signal_hay_procesos_en_cola;
    sem_t signal_hay_io_libre;
    pthread_mutex_t mx_instancias;
} t_io;


typedef struct {
    t_io* io_padre;
    t_pcb* pcb_running;
    int* socket;
    bool is_running;
    pthread_mutex_t mx_instancia;
    sem_t signal_ejecutar_io;
} t_instancia_io;



typedef struct{
    t_pcb* pcb;
    uint32_t tiempo;
}t_entrada_cola_io;




void * handshake_io(int* socket_cliente);
void *servidor_io ();
void lanzar_timmer_suspension(t_pcb* pcb);
void manejar_io(void* arg);
void manejar_instancia_io(void* arg);
void agregar_pcb_cola_susp_ready(void *pcb,bool in_head);
void io_encolar_proceso(t_pcb* pcb, char* modulo, uint32_t tiempo);


#endif