#include "../include/plani_corto_plazo.h"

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
return pcb_a->rafaga_estimada >= pcb_b->rafaga_estimada;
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
    cpu* cpu=cpu_obtener_libre();
    cpu->disponible=false;
    pcb->id_cpu=cpu->id_cpu;
    return cpu->socket_dispath;
};





void *rutina_planificar_corto_plazo_fifo(){
log_info(logger,"Planificador corto fifo plazo iniciado con exito");
while(1){
sem_wait(&sem_hay_procesos_ready);
sem_wait(&sem_hay_cpu_disponible);
t_pcb* pcb=cola_ready_desencolar_fifo();
int socket_cpu=asignar_proceso_a_cpu(pcb);
pcb_cambiar_estado(pcb,EXECUTE);    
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
bus_enviar_proceso_a_cpu(pcb,socket_cpu);
}
};

void *rutina_planificar_corto_plazo_srt(){
log_info(logger,"Planificador corto plazo srt iniciado con exito");
while (1)
{
    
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
