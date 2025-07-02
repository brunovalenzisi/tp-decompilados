#include "../include/syscalls.h"
#include "../include/bus.h"
#include "../include/clock.h"

void ejecutar_syscall_io(uint32_t pid,uint32_t pc,char* modulo,uint32_t tiempo){
log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: IO",pid);
t_pcb* pcb;
uint64_t time_stamp=clock_get_time_stamp();


 /*pcb=tgp_buscar_pcb_por_id_cpu(tabla_global_procesos,cpu_asignado->id_cpu);
                pid=pcb->pid;
                estado_anterior=cast_estado_proceso(pcb->estado);
                recibir_estructura(&msg_io, deserialize_msg_syscall_io, socket_escucha);
                ejecutar_syscall_io(msg_io.modulo,msg_io.tiempo,pid);
                log_info(logger, "## (%d) - Bloqueado por IO: %s", pid, msg_io.modulo);
                pcb->estado = BLOCKED;
                log_info(logger, "## (%d) Pasa del estado %s al estado BLOCKED", pid, estado_anterior);*/
                uint64_t tiempo_ejecutado = clock_get_elapsed_time(time_stamp, pcb->time_stamp_inicio_ejecucion);
                pcb->metricas->tiempo_total_en_ejecucion += tiempo_ejecutado;
                pcb->tiempo_ejecucion_actual += tiempo_ejecutado;
                pcb_recalcular_rafaga(pcb); //tener en cuenta cuando se implemente esta syscall

}



void ejecutar_syscall_init_proc(uint32_t pid,char* nombre,uint32_t tamanio){

log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: INIT_PROC",pid);
uint32_t pid_new_process=inicializar_proceso(nombre,tamanio);
log_info(logger,"## (%d) Se crea el proceso - Estado: NEW",pid_new_process);
}



void ejecutar_syscall_exit(uint32_t pid,uint32_t pc){
               uint32_t time_stamp=clock_get_time_stamp();
               log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: EXIT",pid);
                bus_enviar_msg_exit(pid);
                t_pcb* pcb=tgp_buscar_pcb_por_pid(tabla_global_procesos,pid);
                pcb->pc=pc;
                uint64_t tiempo_ejecutado = clock_get_elapsed_time(time_stamp, pcb->time_stamp_inicio_ejecucion);
                pcb->metricas->tiempo_total_en_ejecucion += tiempo_ejecutado;
                pcb->tiempo_ejecucion_actual += tiempo_ejecutado;
                pcb_cambiar_estado(pcb,FINISH);
                tgp_loguear_metricas(tabla_global_procesos,pid);
                cpu_liberar(pcb);
                pthread_mutex_lock(&mx_check_memoria);
                memoria_disponible=true;
                pthread_mutex_unlock(&mx_check_memoria);
                pthread_cond_broadcast(&signal_memoria_liberada);//señal a todos los proceso que esperen memoria(largo y mediano plazo) 
                tgp_eliminar_pcb(tabla_global_procesos,pid);

}

status ejecutar_syscall_dump_memory(uint32_t pid,uint32_t pc){
    uint32_t time_stamp=clock_get_time_stamp();
 t_pcb* pcb=tgp_buscar_pcb_por_pid(tabla_global_procesos,pid);
 pcb->pc=pc;
log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: DUMP-MEMORY",pid);
log_info(logger, "## (%d) - Bloqueado por DUMP-MEMORY", pid);
pcb_cambiar_estado(pcb,BLOCKED);
uint64_t tiempo_ejecutado = clock_get_elapsed_time(time_stamp, pcb->time_stamp_inicio_ejecucion);
pcb->metricas->tiempo_total_en_ejecucion += tiempo_ejecutado;
pcb->tiempo_ejecucion_actual += tiempo_ejecutado;
pcb_recalcular_rafaga(pcb); 
cpu_liberar(pcb);
status stat=bus_enviar_msg_dump_memory(pid);
                if (stat == OK) {
                    pcb_cambiar_estado(pcb,READY);
                    agregar_pcb_cola_ready(pcb);
                } else {
                    ejecutar_syscall_exit(pid,pc);
                }
}


void ejecutar_syscall_actualizar_pcb(uint32_t pid,uint32_t pc){
    uint32_t time_stamp=clock_get_time_stamp();
t_pcb* pcb=tgp_buscar_pcb_por_pid(tabla_global_procesos,pid);
pcb->pc=pc;
uint64_t tiempo_ejecutado = clock_get_elapsed_time(time_stamp, pcb->time_stamp_inicio_ejecucion);
pcb->metricas->tiempo_total_en_ejecucion += tiempo_ejecutado;
pcb->tiempo_ejecucion_actual += tiempo_ejecutado;
pcb_cambiar_estado(pcb,READY);
agregar_pcb_cola_ready(pcb);
cpu_liberar(pcb);
}