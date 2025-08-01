#include "../include/kernel.h"
#include "../include/plani_largo_plazo.h"
#include "../include/plani_corto_plazo.h"
#include "../include/plani_medio_plazo.h"
#include "../include/syscalls.h"

static pthread_t hilo_espera_por_consola_enter; 

static void *espera_por_consola_enter (void *arg) {
    char** argumentos=(char**)arg;
    char* nombre=argumentos[1];
    uint32_t tamanio = (uint32_t) atoi(argumentos[2]);
    while (1) { 
        log_info(logger, "PLANIFICADOR_LARGO_PLAZO PARADO, ESPERA ENTER POR TECLADO"); 
        char* leido = readline(">>");
        if (leido == NULL) {
            log_warning(logger, "Entrada por teclado interrumpida.");
            return NULL;
        }
        free(leido);
        log_info(logger, "YA INGRESARON ENTER!");  
        sem_post(&sem_iniciar_planificador_largo_plazo);
    
        ejecutar_syscall_init_proc(0,nombre,tamanio);
        break; //rompó el bucle infinito
    }
    return NULL;   
}


int main(int argc, char* argv[]) {

    cargar_config_kernel("./kernel.config");
    crear_archivo_vacio("./logs/kernel_logs.log");
    logger=log_create("./logs/kernel_logs.log","Kernel",true,k_config->log_level);
    inicializar_estructuras(); 
     

    sem_t signal_finalizar_planificador;
    sem_init(&signal_finalizar_planificador,0,0);
    //estructuras planificador
    t_planificador* planificador_largo_plazo=cargar_planificador_largo_plazo();
    t_planificador* planificador_corto_plazo=cargar_planificador_corto_plazo();
    //estructuras hilo
    pthread_t hilo_escuchar_cnxs_cpu_dispatch;
    pthread_t hilo_escuchar_cnxs_cpu_interrupt;
    pthread_t hilo_planificador_largo_plazo;
    pthread_t hilo_planificador_corto_plazo;
    pthread_t hilo_planificador_mediano_plazo;
    pthread_t hilo_servidor_io;

    //hilos de escucha nuevos cpu
    pthread_create(&hilo_escuchar_cnxs_cpu_dispatch, NULL,escuchar_cnxs_cpu_dispatch,NULL);   //hilo escuchar conexiones cpu_DISPATCH
    pthread_create(&hilo_escuchar_cnxs_cpu_interrupt, NULL,escuchar_cnxs_cpu_interrupt,NULL); //hilo escuchar conexiones cpu_INTERRUPT
    pthread_create(&hilo_servidor_io, NULL,servidor_io,NULL); //hilo escuchar conexiones cpu_INTERRUPT
    //hilos de planificacion
    cargar_hilos_planificador(&hilo_planificador_corto_plazo,planificador_corto_plazo);
    cargar_hilos_planificador(&hilo_planificador_largo_plazo,planificador_largo_plazo);
  
    
    /*Primero pasa todo esto, creación por atrás de las estructuras necesarias, después un hilo
    se va a marcar como join para que solamente se quede esperando la entrada por cónsola de un ENTER para el largo 
    plazo*/
    if (pthread_create(&hilo_espera_por_consola_enter, NULL, espera_por_consola_enter, argv) != 0) {
        perror("Error al crear el hilo");
        return 1;
    }
    //espero al enter, una vez hecho se inicializaría el Planificador Largo Plazo
    pthread_join(hilo_espera_por_consola_enter, NULL);

    


    sem_wait(&signal_finalizar_planificador);
    pthread_detach(hilo_escuchar_cnxs_cpu_dispatch);
    pthread_detach(hilo_escuchar_cnxs_cpu_interrupt);
    pthread_detach(hilo_servidor_io);
    pthread_detach(hilo_planificador_corto_plazo);
    pthread_detach(hilo_planificador_largo_plazo);


    return 0;
}

