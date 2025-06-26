#include "../include/syscalls.h"
#include "../include/bus.h"

void ejecutar_syscall_io(uint32_t pid,uint32_t pc,char* modulo,uint32_t tiempo){
log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: IO",pid);



 /*pcb=tgp_buscar_pcb_por_id_cpu(tabla_global_procesos,cpu_asignado->id_cpu);
                pid=pcb->pid;
                estado_anterior=cast_estado_proceso(pcb->estado);
                recibir_estructura(&msg_io, deserialize_msg_syscall_io, socket_escucha);
                ejecutar_syscall_io(msg_io.modulo,msg_io.tiempo,pid);
                log_info(logger, "## (%d) - Bloqueado por IO: %s", pid, msg_io.modulo);
                pcb->estado = BLOCKED;
                log_info(logger, "## (%d) Pasa del estado %s al estado BLOCKED", pid, estado_anterior);*/



}


void ejecutar_syscall_init_proc(uint32_t pid,char* nombre,uint32_t tamanio){

log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: INIT_PROC",pid);
uint32_t pid_new_process=inicializar_proceso(nombre,tamanio);
log_info(logger,"## (%d) Se crea el proceso - Estado: NEW",pid_new_process);
}



void ejecutar_syscall_exit(uint32_t pid,uint32_t pc){
               log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: EXIT",pid);
                bus_enviar_msg_exit(pid);

 
                t_pcb* pcb=tgp_buscar_pcb_por_pid(tabla_global_procesos,pid);
                char* estado_anterior=cast_estado_proceso(pcb->estado);
                pcb->estado=FINISH;
                log_info(logger, "## (%d) Pasa del estado %s al estado EXIT", pid, estado_anterior);
                tgp_loguear_metricas(tabla_global_procesos,pid);
                cpu_liberar(pcb->id_cpu);
                sem_post(&sem_memoria_liberada);
                sem_post(&sem_memoria_liberada);//x2 por que consumen el largo y mediano plazo
                tgp_eliminar_pcb(tabla_global_procesos,pid);

}

status ejecutar_syscall_dump_memory(uint32_t pid,uint32_t pc){
log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: DUMP-MEMORY",pid);
return bus_enviar_msg_dump_memory(pid);


/*msg_syscall_dump_memory msg_dump;
                pcb=tgp_buscar_pcb_por_id_cpu(tabla_global_procesos,cpu_asignado->id_cpu);
                pid=pcb->pid;
                estado_anterior=cast_estado_proceso(pcb->estado);
                recibir_estructura(&msg_dump, deserialize_msg_syscall_dump_memory, socket_escucha);
                log_info(logger, "## (%d) - Bloqueado por DUMP-MEMORY", pid);
                pcb->estado = BLOCKED;
                log_info(logger, "## (%d) Pasa del estado %s al estado BLOCKED", pid, estado_anterior);
                status status = ejecutar_syscall_dump_memory(pid);
                if (status == OK) {
                    log_info(logger, "## (%d) Pasa del estado BLOCKED al estado READY", pid);
                    pcb->estado = READY;
                    agregar_pcb_cola_ready(pcb);
                } else {
                    ejecutar_syscall_exit(pid);
                    pcb->estado=FINISH;
                    log_info(logger, "## (%d) Pasa del estado BLOCKED al estado EXIT", pid);
                }*/
}