#include "../include/memory.h"
#include"../include/estructuras_memoria.h"

#define MARCOS_TOTAL 1024
#define TAM_PALABRA 64

void inicializar_estructuras(uint32_t pid, uint32_t tamanio);

// Simulación de marcos físicos reales
char memoria_fisica[MARCOS_TOTAL][TAM_PALABRA];

// Tabla raíz para el sistema de páginas
tabla_paginas_t* tabla_raiz_global = NULL;

//#include "../../utils/src/utils/gutils.h"
t_log* logger = NULL;



t_config* cargar_configuracion(char* path) {
    return config_create(path);
}


t_memoria* memoria_crear(t_config* config){
t_memoria* memoria=malloc(sizeof(t_memoria));
memoria->entradas_tabla=config_get_int_value(config,"ENTRADAS_POR_TABLA");
memoria->niveles_memoria=config_get_int_value(config,"CANTIDAD_NIVELES");
memoria->tamanio_pagina=config_get_int_value(config,"TAM_PAGINA");
//seguir completando aca todos los campos que se agreguen a t_memoria(tablas de paginas, heap, etc)

return memoria;


}


void manejar_comunicacion_kernel(t_clienteArgs* args) {
    while (1) {
        //op_code_test_mem codigo_operacion = recibir_operacion(args->cliente_fd);
        op_code codigo_operacion = recibir_operacion(args->cliente_fd);
        printf("Memoria recibió op_code: %d\n", codigo_operacion);
        if (codigo_operacion == -1) break;

        switch (codigo_operacion) {
            case INICIALIZAR_PROCESO: {
                msg_init_proc init_msg;
                recibir_estructura(&init_msg, deserializar_msg_init_proc, args->cliente_fd);
                inicializar_estructuras_memoria(init_msg.pid, init_msg.tamanio_proceso);
                break;
            }

            case SUSPENDER_PROCESO:
            case FINALIZAR_PROCESO:
            case DUMP_MEMORIA: {
                msg_pid pid_msg;
                recibir_estructura(&pid_msg, deserializar_msg_pid, args->cliente_fd);

                if (codigo_operacion == SUSPENDER_PROCESO)
                    suspender_proceso(pid_msg.pid);
                else if (codigo_operacion == FINALIZAR_PROCESO)
                    finalizar_proceso(pid_msg.pid);
                else
                    dump_memoria(pid_msg.pid);
                break;
            }

            default:
                log_warning(args->logger, "Operación Kernel desconocida: %d", codigo_operacion);
                break;
        }
    }

    log_info(args->logger, "Kernel desconectado");
    close(args->cliente_fd);
}



void manejar_comunicacion_cpu(t_clienteArgs* args) {
    while (1) {
        // 1) Leemos SOLO el op_code
        op_code codigo = recibir_operacion_seria(args->cliente_fd);
        if (codigo == -1) break;
        printf("Memoria recibió op_code: %d\n", codigo);

        // 2) Despachamos y, para cada caso, llamamos a recibir_payload
        switch (codigo) {

            case OBTENER_MARCO: {
                msg_entrada_a_tabla entrada_a_tabla_msg;
                
                recibir_estructura(&entrada_a_tabla_msg,deserializar_msg_entrada_a_tabla,args->cliente_fd);
                uint32_t numero_marco= obtener_marco(entrada_a_tabla_msg);
                enviar_marco(numero_marco);
                free(entrada_a_tabla_msg.entradas); // corregir para que libere todas las posiciones del array
                break;
            }
            case OBTENER_INSTRUCCION: {
                msg_process process_msg;
                

                recibir_payload(&process_msg,deserialize_msg_process,args->cliente_fd);
                printf(" PID recibido: %u\n", process_msg.PID);
                char* inst = obtener_instruccion(process_msg.PID,process_msg.PC);
                enviar_instruccion(args->cliente_fd, inst);
                free(inst);
                break;
            }
            case LEER_MEMORIA: {
                msg_leer_mem lm;
                recibir_payload(&lm,deserializar_msg_leer_mem,args->cliente_fd);
                printf("Leer memoria: dir=%u, size=%u\n",lm.direccion_fisica, lm.tamanio);
                char* val = leer_memoria(lm.direccion_fisica);
                enviar_valor(args->cliente_fd, val);
                free(val);
                break;
            }
            case ESCRIBIR_MEMORIA: {
                response* res;
                msg_write_mem wm;
                recibir_payload(&wm,deserializar_msg_write_mem,args->cliente_fd);
                printf("Escribir memoria: dir=%u, size=%u, val='%s'\n",wm.direccion_fisica, wm.tamanio, wm.valor);
                escribir_memoria(wm.direccion_fisica, wm.valor, wm.tamanio);
                res->status=OK;
                res->msj="OK";
                enviar_estructura(res,ESCRIBIR_MEMORIA,serializar_response,args->cliente_fd);

                free(wm.valor);
                break;
            }
            default:
                log_warning(logger, "Operación CPU desconocida: %d", codigo);
        }
    }
    log_info(logger, "CPU desconectada");
    close(args->cliente_fd);
}











void manejar_cliente(t_clienteArgs* args) {
        
    t_memoria* memoria=args->memoria;
    char tipo_cliente[10] = {0};
    int bytes = recv(args->cliente_fd, tipo_cliente, sizeof(tipo_cliente), 0);

    if (bytes <= 0) {
        printf(" Error recibiendo tipo de cliente\n");
        close(args->cliente_fd);
        return;
    }

    printf(" Tipo cliente recibido: '%s'\n", tipo_cliente);

    // RESPONDER AL HANDSHAKE

    if (strcmp(tipo_cliente, "KERNEL") == 0) {
        send(args->cliente_fd, "OK", strlen("OK") + 1, 0);
        printf(" Conexión aceptada del Kernel\n");
        manejar_comunicacion_kernel(args);
    } else if (strcmp(tipo_cliente, "CPU") == 0) {
        res_hsk_cpu_memoria res;
        res.status=OK;
        res.entradas_tabla=memoria->entradas_tabla;
        res.niveles_memoria=memoria->niveles_memoria;
        res.tamanio_pagina=memoria->tamanio_pagina;
        enviar_estructura(&res,HANDSHAKE,serializar_res_hsk_cpu_memoria,args->cliente_fd);
        printf(" Conexión aceptada de una CPU\n");
        manejar_comunicacion_cpu(args);
    } else {
        printf("Tipo de cliente no reconocido: '%s'\n", tipo_cliente);
        close(args->cliente_fd);
    }
}


void* manejar_cliente_wrapper(void* arg) {
    t_clienteArgs* args = (t_clienteArgs*) arg;
    manejar_cliente(args);
    free(args);
    return NULL;
}

void iniciar_servicio_memoria(t_memoria* memoria, t_log* logger_ext, char* puerto) {
    int servidor_fd = iniciar_servidor(puerto);
    logger = logger_ext;
    log_info(logger,"Servicio de memoria online");
    tabla_raiz_global = crear_tabla_niveles(3, 16); // 3 niveles, 16 entradas por tabla

    while (1) {
        int cliente_fd = aceptar_cliente(servidor_fd);
        

        t_clienteArgs* args = malloc(sizeof(t_clienteArgs));
        args->cliente_fd = cliente_fd;
        args->logger = logger;
        args->memoria = memoria;

        pthread_t hilo;
        pthread_create(&hilo, NULL, manejar_cliente_wrapper, args);
        pthread_detach(hilo);
    }
}

//FUNCIONES VACIAS

void suspender_proceso(uint32_t pid) {
    log_info(logger, "Suspendiendo proceso %d", pid);
}

void finalizar_proceso(uint32_t pid) {
    log_info(logger, "Finalizando proceso %d", pid);
}

void dump_memoria(uint32_t pid) {
    log_info(logger, "Realizando dump de memoria para PID %d", pid);
}

char* obtener_instruccion(uint32_t pid, uint32_t pc) {
    log_info(logger, "Obteniendo instrucción para PID: %d, PC: %d", pid, pc);
    return strdup("NOOP");  // Siempre retorna la misma para test
}


void enviar_instruccion(int fd, char* instruccion) {
    response res;
    res.status=OK;
    res.msj=instruccion;
    enviar_estructura(&res,OBTENER_INSTRUCCION,serializar_response,fd);
    printf("[debug] Enviando instrucción '%s' al socket %d\n", instruccion, fd);
}


char* leer_memoria(uint32_t direccion_fisica) {
    if (direccion_fisica >= MARCOS_TOTAL) {
        log_warning(logger, "Intento de lectura fuera de rango");
        return strdup("<INVALID>");
    }
    printf("📖 DEBUG: lectura de marco %d = '%s'\n", direccion_fisica, memoria_fisica[direccion_fisica]);
    return strdup(memoria_fisica[direccion_fisica]);
}


void enviar_valor(int fd, char* valor) {
    response res;
    res.status=OK;
    res.msj=valor;
    enviar_estructura(&res,LEER_MEMORIA,serializar_msg_leer_mem,fd);
       
}

void escribir_memoria(uint32_t direccion_fisica, char* valor, uint32_t tamanio) {
    printf(" DEBUG: escritura en marco %d -> '%s' (%d bytes)\n", direccion_fisica, valor, tamanio);
    if (direccion_fisica >= MARCOS_TOTAL) {
        log_warning(logger, "Intento de escritura fuera de rango");
        return;
    }

    strncpy(memoria_fisica[direccion_fisica], valor, TAM_PALABRA);
    memoria_fisica[direccion_fisica][TAM_PALABRA - 1] = '\0'; // seguridad
    log_info(logger, "Escribiendo en marco %d: '%s'", direccion_fisica, memoria_fisica[direccion_fisica]);
}

void inicializar_estructuras_memoria(uint32_t pid, uint32_t tamanio) {
    log_info(logger, "Inicializando estructuras para PID %d (tamanio %d)", pid, tamanio);
    // tabla_raiz_global ya creada
}

uint32_t obtener_marco(msg_entrada_a_tabla entrada){
uint32_t numero_marco=0;
return numero_marco;

};


void enviar_marco( uint32_t numero_marco){




};
