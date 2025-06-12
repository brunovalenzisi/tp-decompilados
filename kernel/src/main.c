#include "../include/kernel.h"
#include "../include/plani_largo_plazo.h"
#include "../include/plani_corto_plazo.h"

int main(int argc, char* argv[]) {

    cargar_config("./kernel.config");
    logger=log_create("./logs/kernel_logs.log","Kernel",true,k_config->log_level);
    
    inicializar_estructuras(); 
    inicializar_proceso_main(argv[1], argv[2]); 


    t_list* cpus_dispatch= list_create();
    t_list* cpus_interrupt= list_create();
    
    pthread_t hilo_escuchar_cnxs_cpu_dispatch;
    pthread_t hilo_escuchar_cnxs_cpu_interrupt;
    pthread_create(&hilo_escuchar_cnxs_cpu_dispatch, NULL,escuchar_cnxs_cpu_dispatch,cpus_dispatch);   //hilo escuchar conexiones cpu_DISPATCH
    pthread_create(&hilo_escuchar_cnxs_cpu_interrupt, NULL,escuchar_cnxs_cpu_interrupt,cpus_interrupt); //hilo escuchar conexiones cpu_INTERRUPT
    
while (1)
{
//no borrar, este bucle evita que finalice en proceso del kernel


}


    
    


    return 0;
}


