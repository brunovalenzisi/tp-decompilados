#include "../include/kernel.h"

pthread_t hilo_planificar_largo_plazo; 

void inicializar_mutex () {
    pthread_mutex_init (&mx_pid_contador, NULL);
}


void inicializar_pid_contador () {
    pthread_mutex_lock(&mx_pid_contador);
    pid_contador = 0;     
    pthread_mutex_unlock(&mx_pid_contador);

}

void inicializar_estructuras () {
    cola_new = queue_create();
    cola_ready = queue_create();
    pthread_create(&hilo_planificar_largo_plazo, NULL, hilo_planificar_largo_plazo, (void*) algoritmo_plp);
    sem_init (&procesos_en_espera, 1, 0);
}


t_pcb * crear_pcb () {
    t_pcb *pcb = (t_pcb*) malloc (sizeof(t_pcb));
    pthread_mutex_lock(&mx_pid_contador);
    pcb->pid=pid_contador;
    pid_contador++;
    pthread_mutex_unlock(&mx_pid_contador);
    return pcb;
}

void *escuchar_cnxs_cpu_dispatch(void *arg)
{
    t_list *cpus_dispatch = (t_list *)arg;
    int socket_nvas_cxns = iniciar_servidor(config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH"));
    log_info(logger, "Servidor escuchando");

    while (1)
    {
        int socket_cliente;
        socket_cliente = accept(socket_nvas_cxns, NULL, NULL);
        log_info(logger, "Se conecto un cliente!");

        handshake_cpu_kernel hsk;
        op_code code = recibir_estructura(&hsk, deserialize_handshake_cpu_kernel, socket_cliente);

        if (code == HANDSHAKE)
        {
            log_info(logger, "NUEVO CPU DISPATCH");
            cpu *new_cpu = malloc(sizeof(cpu));
            new_cpu->id_cpu = hsk.id_cpu;
            new_cpu->socket = socket_cliente;
            list_add(cpus_dispatch, new_cpu);
            response res;
            res.msj = "CPU-DISPATCH agregado con exito";
            res.status = OK;
            enviar_estructura(&res, HANDSHAKE, serializar_response, socket_cliente);
        }
    }
}

// comentarios
// ctrl k +  ctrl c para comentarios en linux - vsc

void *escuchar_cnxs_cpu_interrupt(void *arg)
{
    t_list *cpus_interrupt = (t_list *)arg;
    int socket_nvas_cxns = iniciar_servidor(config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT"));
    log_info(logger, "Servidor escuchando");

    while (1)
    {
        int socket_cliente;
        socket_cliente = accept(socket_nvas_cxns, NULL, NULL);
        log_info(logger, "Se conecto un cliente!");

        handshake_cpu_kernel hsk;
        op_code code = recibir_estructura(&hsk, deserialize_handshake_cpu_kernel, socket_cliente);
        if (code == HANDSHAKE)
        {
            log_info(logger, "NUEVO CPU INTERRUPT");
            cpu *new_cpu = malloc(sizeof(cpu));
            new_cpu->id_cpu = hsk.id_cpu;
            new_cpu->socket = socket_cliente;
            list_add(cpus_interrupt, new_cpu);
            response res;
            res.msj = "CPU-INTERRUPT agregado con exito";
            res.status = OK;
            enviar_estructura(&res, HANDSHAKE, serializar_response, socket_cliente);
        }
    }
}


int main(int argc, char* argv[]) {
    

    saludar("kernel");
    return 0;
}
