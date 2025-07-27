#include "../include/plani_corto_plazo.h"
#include "../include/clock.h"
#include "../include/bus.h"

t_pcb* cola_ready_desencolar_fifo(){
t_pcb* pcb=NULL;
pthread_mutex_lock(&cola_ready->mx_cola);
pcb=queue_pop(cola_ready->cola);
pthread_mutex_unlock(&cola_ready->mx_cola);
return pcb;
};


bool tiene_menor_rafaga(void* a, void* b){
t_pcb* pcb_a=(t_pcb*)a;
t_pcb* pcb_b=(t_pcb*)b;
return pcb_a->rafaga_estimada < pcb_b->rafaga_estimada;
}

t_pcb* cola_ready_desencolar_sjf(){
t_pcb* pcb=NULL;
pthread_mutex_lock(&cola_ready->mx_cola);
list_sort(cola_ready->cola->elements,tiene_menor_rafaga);
pcb=queue_pop(cola_ready->cola);
pthread_mutex_unlock(&cola_ready->mx_cola);
return pcb;
};

int asignar_proceso_a_cpu(t_pcb* pcb){
    int socket=-1;
    cpu* cpu=cpu_obtener_libre();
    if(cpu!=NULL){
    cpu->disponible=false;
    pcb->id_cpu=cpu->id_cpu;
    socket=cpu->socket_dispath;
    }
    return socket;
};



t_pcb* check_desalojo(t_pcb* pcb_nuevo) {
    t_pcb* candidato = NULL;
    uint32_t time_stamp=clock_get_time_stamp();
    uint32_t rafaga_nuevo = pcb_nuevo->rafaga_estimada;
    log_info(logger,"*** desalojo: Rafaga estimada nuevo proceso (%d): %d",pcb_nuevo->pid,pcb_nuevo->rafaga_estimada);

    pthread_mutex_lock(&tabla_global_procesos->lista->mx_lista);
    t_list_iterator* iterador = list_iterator_create(tabla_global_procesos->lista->lista);

    uint32_t max_diferencia = 0;

    while (list_iterator_has_next(iterador)) {
        t_pcb* actual = list_iterator_next(iterador);

        if (actual->estado == EXECUTE) {
            uint32_t tiempo_en_cpu = clock_get_elapsed_time(time_stamp, actual->time_stamp_inicio_ejecucion);
            uint32_t ejecutado_total = actual->tiempo_ejecucion_actual + tiempo_en_cpu;
    log_info(logger,"*** desalojo: Tiempo en cpu candidato (%d): %d",actual->pid,tiempo_en_cpu);
    log_info(logger,"*** desalojo: Tiempo ejecutado total candidato (%d): %d",actual->pid,ejecutado_total);

            uint32_t restante_actual = (actual->rafaga_estimada > ejecutado_total)
                                       ? actual->rafaga_estimada - ejecutado_total
                                       : 0;
    log_info(logger,"*** desalojo: Tiempo restante candidato (%d): %d",actual->pid,restante_actual);

           
            if (rafaga_nuevo < restante_actual) {
                uint32_t diferencia = restante_actual - rafaga_nuevo;

                if (diferencia > max_diferencia) {
                    max_diferencia = diferencia;
                    candidato = actual; 
                }
            }
        }
    }

    list_iterator_destroy(iterador);
    pthread_mutex_unlock(&tabla_global_procesos->lista->mx_lista);
    if(candidato!=NULL){
        log_info(logger,"## (%d) - Desalojado por SRT",candidato->pid);
    }

    return candidato;
}




void desalojar_proceso(t_pcb* pcb_a_desalojo){
   
bus_suspender_proceso_en_ejecucion(pcb_a_desalojo->pid);
}





void *rutina_planificar_corto_plazo_fifo(){
log_info(logger,"Planificador corto fifo plazo iniciado con exito");
while(1){
sem_wait(&sem_hay_procesos_ready);
sem_wait(&sem_hay_cpu_disponible);
t_pcb* pcb=cola_ready_desencolar_fifo();
int socket_cpu=asignar_proceso_a_cpu(pcb);
pcb_cambiar_estado(pcb,EXECUTE);
pcb_time_stamp(pcb,clock_get_time_stamp());    
bus_enviar_proceso_a_cpu(pcb,socket_cpu);
}

};

void *rutina_planificar_corto_plazo_sjf(){
log_info(logger,"Planificador corto plazo sjf iniciado con exito");
while (1)
{
sem_wait(&sem_hay_procesos_ready);
sem_wait(&sem_hay_cpu_disponible);
t_pcb* pcb=cola_ready_desencolar_sjf();
int socket_cpu=asignar_proceso_a_cpu(pcb);
pcb_cambiar_estado(pcb,EXECUTE);
pcb_time_stamp(pcb,clock_get_time_stamp());    
bus_enviar_proceso_a_cpu(pcb,socket_cpu);
}
};

void *rutina_planificar_corto_plazo_srt(){
log_info(logger,"Planificador corto plazo srt iniciado con exito");

while (1)
{
sem_wait(&sem_hay_procesos_ready);
uint32_t timestamp=clock_get_time_stamp();   
t_pcb* pcb=cola_ready_desencolar_sjf();
int socket_cpu=asignar_proceso_a_cpu(pcb);

if(socket_cpu>=0){
sem_wait(&sem_hay_cpu_disponible);
pcb_cambiar_estado(pcb,EXECUTE);    
pcb_time_stamp(pcb,timestamp);    
bus_enviar_proceso_a_cpu(pcb,socket_cpu);
}
else{
t_pcb* proceso_a_desalojo=check_desalojo(pcb);
    if(proceso_a_desalojo!=NULL){
desalojar_proceso(proceso_a_desalojo);
sem_wait(&sem_hay_cpu_disponible);
socket_cpu=asignar_proceso_a_cpu(pcb);
pcb_cambiar_estado(pcb,EXECUTE);    
pcb_time_stamp(pcb,timestamp);    
bus_enviar_proceso_a_cpu(pcb,socket_cpu);
}
else{
encolar_desalojo_fallido(pcb);
}
}
}
};


t_planificador* cargar_planificador_corto_plazo () {
    t_planificador * planificador = malloc(sizeof(t_planificador));
    planificador->algoritmo = string_duplicate(k_config->algoritmo_pcp);
    if (string_equals_ignore_case(planificador->algoritmo, "FIFO")) {
        planificador->rutina = rutina_planificar_corto_plazo_fifo;
    }else if (string_equals_ignore_case((char*)planificador->algoritmo, "SJF")) {
        planificador->rutina = rutina_planificar_corto_plazo_sjf;
    }else if (string_equals_ignore_case((char*)planificador->algoritmo, "SRT")) {
        planificador->rutina = rutina_planificar_corto_plazo_srt;
    }
    else{
        log_error(logger,"La rutina de planificacion no esta configurada correctamente");
    }
    return planificador;
}
