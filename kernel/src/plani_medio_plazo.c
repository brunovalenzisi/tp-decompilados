#include "../include/plani_medio_plazo.h"

/*esto vendría por algún puerto de cpu a kernel
cambiarle el nombre una vez reubicada y terminada en otro archivo
*/
static void simulacion_syscall_io (char * nombre_io, uint32_t milisegundos, uint8_t id_cpu); 
static bool  existencia_io  (char *nombre );
/*estas funciones no van ir en este archivo, ya que va a ser utilizada en muchos contextos*/
static void trancisionar_a_exit (t_pcb * pcb);
static void  trancisionar_a_blocked (t_pcb * pcb );
/*esta función va a ir a en otro archivo, seguramente alguno en el que se junten todas las funciones de syscalls */
static t_pcb * determinar_pcb_syscall (uint8_t id_cpu); 

/*rutina */




static  void trancisionar_a_blocked (t_pcb *pcb ) {

}

static  void trancisionar_a_exit (t_pcb *pcb ) {
}

static void simulacion_syscall_io (char *nombre_io, uint32_t milisegundos, uint8_t id_cpu) {
    t_pcb * pcb_determinado = determinar_pcb_syscall (id_cpu); 
    if (!existencia_io(nombre_io)){
        trancisionar_a_exit (pcb_determinado); 
    }    
    trancisionar_a_blocked (pcb_determinado);

}



static t_pcb * determinar_pcb_syscall (uint8_t id_cpu) {
    t_pcb * pcb_determinado = NULL; 
    /*bloqueamos la cola de exec*/
    pthread_mutex_lock(&cola_exec->mx_cola);
    /*una vez sacado el proceso de exec, se decrementa el semáforoc contador y el mutex */
    sem_wait(&sem_hay_procesos_exec);
    pthread_mutex_unlock(&cola_exec->mx_cola);
    return pcb_determinado; 
} 



static bool existencia_io (char * nombre) {
    /*hay que crear una variable, que almacaene las 
    IO que se van conectando al Sistema, algo parecido como 
    con CPU*/

    return true; 
}

