#include "../include/plani_corto_plazo.h"








void *rutina_planificar_corto_plazo(char* mode){
log_info(logger,"Planificador corto plazo iniciado con exito");
sem_wait(&sem_hay_procesos_ready);
sem_wait(&sem_hay_cpu_disponible);


};



t_planificador* cargar_planificador_corto_plazo () {
    t_planificador * planificador = malloc(sizeof(t_planificador));
    planificador->algoritmo = string_duplicate(k_config->algoritmo_pcp);
    planificador->rutina=rutina_planificar_corto_plazo;
    return planificador;

}
