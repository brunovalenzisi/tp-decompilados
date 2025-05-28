#include "../include/kernel.h"
#include "../include/plani_largo_plazo.h"
#include "../include/plani_corto_plazo.h"

int main(int argc, char* argv[]) {

    cargar_config("./kernel.config");
    logger=log_create("./logs/kernel_logs.log","Kernel",true,k_config->log_level);
    
    t_proceso *proceso_kernel = malloc(sizeof(t_proceso));
    proceso_kernel->archivo= strdup(argv[1]); 
    proceso_kernel->tamanio = (uint32_t) atoi(argv[2]);



    t_list* cpus_dispatch= list_create();
    t_list* cpus_interrupt= list_create();
    
    pthread_t hilo_escuchar_cnxs_cpu_dispatch;
    pthread_t hilo_escuchar_cnxs_cpu_interrupt;
    pthread_t hilo_planificar_largo_plazo; 
    saludar(k_config->ip_memoria);
    pthread_create(&hilo_escuchar_cnxs_cpu_dispatch, NULL,escuchar_cnxs_cpu_dispatch,cpus_dispatch);   //hilo escuchar conexiones cpu_DISPATCH
    pthread_create(&hilo_escuchar_cnxs_cpu_interrupt, NULL,escuchar_cnxs_cpu_interrupt,cpus_interrupt); //hilo escuchar conexiones cpu_INTERRUPT


    if (pthread_create(&hilo_planificar_largo_plazo, NULL, inicializar_planificador_largo_plazo, proceso_kernel) != 0) {
        perror("Error al crear hilo");
        return EXIT_FAILURE;
    }
    /*Funciona solo con el Join, ver después como es esto*/
    pthread_join(hilo_planificar_largo_plazo,NULL); 
    

    // while (1)
    // {
        
    // }
    

    return 0;
}
