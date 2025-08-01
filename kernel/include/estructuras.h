#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include <utils/gutils.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>


typedef enum{
    NEW,
    READY,
    EXECUTE,
    BLOCKED,
    SUSP_BLOCKED,
    SUSP_READY,
    FINISH
}estado_proceso;


typedef struct{
    uint64_t tiempo_total_en_ejecucion;
    uint64_t tiempo_ultima_ejecucion;
    uint64_t tiempo_total_bloqueado;
    uint64_t tiempo_total_new;
    uint64_t tiempo_total_suspendido;
    uint64_t tiempo_total_sr;
    uint64_t tiempo_total_sb;
    uint64_t tiempo_total_ready;
    uint64_t timestamp_inicio_new;
    uint64_t timestamp_inicio_ready;
    uint64_t timestamp_inicio_blocked;
    uint64_t timestamp_inicio_sr;
    uint64_t timestamp_inicio_sb;
    uint64_t counter_ready;
    uint64_t counter_blocked;
    uint64_t counter_sr;
    uint64_t counter_sb;
    uint64_t counter_execute;


}t_metricas;

typedef struct
{   uint32_t tamanio_proceso;
    uint32_t pid;
    uint32_t pc;
    uint32_t rafaga_estimada;
    uint64_t tiempo_ejecucion_actual;
    uint64_t time_stamp_inicio_ejecucion;
    t_metricas* metricas;
    uint8_t id_cpu; 
    char*  id_io;
    uint64_t blocked_counter;
    estado_proceso estado;
    pthread_mutex_t pcb_mx; //mutex para cada pcb 
} t_pcb;



typedef struct
{
    char *nombre_archivo;
    uint32_t size_archivo;
    t_pcb *un_pcb;
} t_proceso;


typedef struct
{
    t_queue *cola;
    pthread_mutex_t mx_cola;

} t_cola;


typedef struct
{
    t_list *lista;
    pthread_mutex_t mx_lista;
} t_lista;


typedef bool (*puntero_funcion_bool)(t_list* l, bool (*)(void*));

        
        /// @brief Evalúa si la cola está vacía.
        /// @param cola 
        bool cola_es_vacia(t_cola *cola);

       /// @brief Remueve el pcb pasado por parámetro de la cola. 
        // ES NECESARIO DECREMENTAR EL SEMÁFORO CONTADOR DE LA COLA DESPUÉS 
        //     DE UTILIZAR ESTA FUNCIÓN
        /// @param cola 
        /// @param pcb 
        void remover_pcb_cola_por_parametro(t_cola *cola, t_pcb *pcb);

        /// @brief Evalúa si algún elemento de la cola cumple condition. 
        /// @param cola 
        /// @param condition 
        bool cola_alguno_satisface(t_cola* cola, bool (*condition)(void*));

        /// @brief Evalúa si TODOS los elementos de la cola cumplen condition.
        /// @param cola 
        /// @param condition 
        bool cola_todos_satisfacen(t_cola* cola, bool (*condition)(void*));

        /// @brief Evalúa el tamaño de la cola.
        /// @param cola 
        int size_cola(t_cola *cola);    

        /// @brief Destruye la cola y libera el mutex de la estructura t_cola *
        /// @param cola 
        void destruir_cola (t_cola * cola);

        // Funciones para PCB y Proceso

        /// @brief saca el primer pcb que ingreso a la cola.
        /// @brief ES NECESARIO DECREMENTAR EL SEMÁFORO CONTADOR UNA VEZ UTILIZADA LA FUNCIÓN 
        /// @param cola 
        /// @return el primer pcb que ingreso a la cola. 
        t_pcb *desencolar_pcb_cola(t_cola *cola);


        void encolar_pcb_cola(t_cola *cola, t_pcb *pcb);
        t_proceso *desencolar_proceso_cola(t_cola *cola);
        void encolar_proceso_cola(t_cola *cola, t_proceso *proceso);
        t_pcb *obtener_pcb_copia(t_cola *cola, int pos);


        /// @brief Extrae un pcb de la cola dado algún criterio de comparación. 
        /// @param cola 
        /// @param criterio 
        /// @return t_pcb *. No pertenecerá a la lista una vez utilizada esta función
        t_pcb * determinar_pcb_bajo_criterio (t_cola * cola, bool (*criterio) (void*, void *));
        void agregar_proceso_cola_bajo_criterio (t_cola * cola, t_proceso * proceso, bool (*criterio)(void*, void *)); 
        t_proceso * determinar_proceso_bajo_operacion(t_cola * cola, void* (*operacion)(void*, void*));

        /// @brief Devuelve una copia del proceso perteneciente a la cola que contiene el dato a buscar. 
        /// @param cola 
        /// @param dato 
        /// @param comparador función que comprueba si el dato pertenece al proceso. 
        /// @return 
        t_proceso * buscar_proceso_cola_contiene_dato (t_cola * cola, void * dato, bool (*comparador)(void *, void *) );


#endif
