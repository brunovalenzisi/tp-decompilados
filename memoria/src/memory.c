#include "../include/memory.h"
#include"../include/estructuras_memoria.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>





// Simulación de marcos físicos reales



// Tabla raíz para el sistema de páginas
tabla_paginas_t* tabla_raiz_global = NULL;

//#include "../../utils/src/utils/gutils.h"
t_log* logger = NULL;

t_memoria* memoria_global = NULL;

void* g_memoria = NULL;
int g_kernel_fd = -1;


/*t_config* cargar_configuracion(char* path) {
    return config_create(path);
    g_memoria->t_config = config;  

}*/

t_config* cargar_configuracion(char* path) {
    // 1) Creas el config
    t_config* config = config_create(path);
    if (!config) {
        log_error(logger, "No se pudo cargar configuración desde %s", path);
        exit(EXIT_FAILURE);
    }
    return config;
}



t_memoria* memoria_crear(t_config* config){
    t_memoria* memoria=malloc(sizeof(t_memoria));
    memoria->config = config;
    if (!memoria) return NULL;
    int tamanio_pagina=config_get_int_value(config,"TAM_PAGINA");
    int tamanio_total=config_get_int_value(config,"TAM_MEMORIA");
    int marcos_total=tamanio_total/tamanio_pagina;
    uint32_t entradas_tabla=config_get_int_value(config,"ENTRADAS_POR_TABLA");
    uint32_t niveles_memoria=config_get_int_value(config,"CANTIDAD_NIVELES");
    uint32_t max_paginas_por_proceso = entradas_tabla ^ (niveles_memoria - 1);

    memoria->max_paginas_por_proceso=max_paginas_por_proceso;
    memoria->entradas_tabla=entradas_tabla;
    memoria->niveles_memoria=niveles_memoria;
    memoria->tamanio_pagina=tamanio_pagina;
    memoria->retardo_memoria=config_get_int_value(config,"RETARDO_MEMORIA");
    memoria->retardo_swap=config_get_int_value(config,"RETARDO_SWAP");
    memoria->tamanio_total=tamanio_total;
    memoria->path_swapp=strdup(config_get_string_value(config,"PATH_SWAPFILE"));
    memoria->path_dump=strdup(config_get_string_value(config,"DUMP_PATH"));
    memoria->path_instrucciones = strdup(config_get_string_value(config, "PATH_INSTRUCCIONES"));
    memoria->marcos_total=marcos_total;
    memoria->marcos_reservados=0;
    memoria->tamanios_por_pid = dictionary_create();
    memoria->metrics_por_pid  = dictionary_create();
    memoria->metrics  = dictionary_create();


    //seguir completando aca todos los campos que se agreguen a t_memoria(tablas de paginas, heap, etc)

    memoria->tablas_por_pid = dictionary_create();   // PID > tabla_paginas_t*
    memoria->scripts        = dictionary_create();   // PID > t_list* (instrucciones)

    size_t bits  = marcos_total;
    size_t bytes = (bits / 8) + 1;
    void*  buf   = calloc(bytes, 1);                 // memoria inicializada a 0

    memoria->tabla_raiz = crear_tabla_niveles(memoria->niveles_memoria,memoria->entradas_tabla);
    memoria->scripts    = dictionary_create();
   
    t_bitarray* ba = bitarray_create_with_mode(buf, bits, LSB_FIRST);
    for (size_t i = 0; i < bits; i++) {
        bitarray_set_bit(ba, i);  // marca cada marco como libre
    }
    memoria->marcos_libres = ba;
    memoria_global = memoria;
    memoria->memoria_fisica = calloc(tamanio_total,sizeof(char));
    pthread_mutex_init(&memoria_global->mutex, NULL);
return memoria;
}



void manejar_comunicacion_kernel(t_clienteArgs* args) {
    while (1) {
        //op_code_test_mem codigo_operacion = recibir_operacion(args->cliente_fd);
        op_code codigo_operacion = recibir_operacion(args->cliente_fd);
        printf("Memoria recibió op_code: %d\n", codigo_operacion);
        if (codigo_operacion == -1) break;
        usleep(args->memoria->retardo_memoria*1000);

        switch (codigo_operacion) { //modifique estas lineas para que reciba el nombre del programa por mensaje(al comienzo memoria no sabe que pid le corresponde a cada programa)


            case INICIALIZAR_PROCESO: {
                msg_init_proc init_msg;
                recibir_payload(&init_msg, deserializar_msg_init_proc, args->cliente_fd);
                pthread_mutex_lock(&args->memoria->mutex);
                if (!check_space(init_msg.tamanio_proceso)) {
                    pthread_mutex_unlock(&args->memoria->mutex);
                    response res = { .status = LUGAR_INSUFICIENTE, .msj = "Lugar insuficiente" };
                    enviar_estructura(&res, INICIALIZAR_PROCESO, serializar_response, args->cliente_fd);
                    break;
                }

                log_info(logger,"## PID: %u - Proceso Creado - Tamaño: %u",init_msg.pid, init_msg.tamanio_proceso);
                reservar_paginas_proceso(init_msg.tamanio_proceso);
                inicializar_estructuras_memoria(init_msg.pid,init_msg.tamanio_proceso,init_msg.nombre);
                char* ruta = string_from_format("%s/%s",args->memoria->path_instrucciones,init_msg.nombre);
                status code = cargar_pseudocodigo(args->memoria, init_msg.pid, ruta);
                free(ruta);
                // suponiendo que init_msg.tamanio_proceso es el tamaño en bytes:
                char* key = string_itoa(init_msg.pid);
                dictionary_put(memoria_global->tamanios_por_pid,key,(void*)(uintptr_t)init_msg.tamanio_proceso);
                metrics_t* met = calloc(1, sizeof(metrics_t));
                dictionary_put(memoria_global->metrics, key, met);
                pthread_mutex_unlock(&args->memoria->mutex);
                
                response res = {.status = (code == OK ? OK : ERROR),.msj    = (code == OK ? "OK" : "No pude abrir el script")};
                enviar_estructura(&res, INICIALIZAR_PROCESO, serializar_response, args->cliente_fd);
                free(key);
                free(init_msg.nombre);
                break;
            }

            case SUSPENDER_PROCESO: {
                // 1) Leo el PID que me manda el Kernel
                msg_pid pid_msg;
                recibir_payload(&pid_msg, deserializar_msg_pid, args->cliente_fd);
                pthread_mutex_lock(&args->memoria->mutex);
                swap_suspend(pid_msg.pid);
                pthread_mutex_unlock(&args->memoria->mutex);
                response res = {.status = OK,.msj    = "Proceso suspendido en SWAP"};
                enviar_estructura(&res,SUSPENDER_PROCESO,serializar_response,args->cliente_fd);
                break;
            }

            case DESUSPENDER_PROCESO: {
                msg_pid pid_msg;
                recibir_payload(&pid_msg, deserializar_msg_pid, args->cliente_fd);
                pthread_mutex_lock(&args->memoria->mutex);
                swap_resume(pid_msg.pid);
                pthread_mutex_unlock(&args->memoria->mutex);
                response res = {.status = OK,.msj    = "Proceso restaurado desde SWAP"};
                enviar_estructura(&res,DESUSPENDER_PROCESO,serializar_response,args->cliente_fd);
                break;
            }
            case FINALIZAR_PROCESO: {

                msg_pid pid_msg;
                recibir_payload(&pid_msg, deserializar_msg_pid, args->cliente_fd);
                pthread_mutex_lock(&args->memoria->mutex);
                finalizar_proceso(pid_msg.pid);
                pthread_mutex_unlock(&args->memoria->mutex);
                response res;
                res.msj="Proceso finalizado en memoria";
                res.status=OK;
                enviar_estructura(&res,FINALIZAR_PROCESO,serializar_response,args->cliente_fd);
                break;
            }
            case DUMP_MEMORIA: {
                msg_pid pid_msg;
                response res;
                recibir_payload(&pid_msg,deserializar_msg_pid,args->cliente_fd);
                pthread_mutex_lock(&args->memoria->mutex);
                dump_memoria(pid_msg.pid);
                pthread_mutex_unlock(&args->memoria->mutex);
                res.status=OK;
                res.msj="Dump realizado con exito en memoria";
                enviar_estructura(&res,DUMP_MEMORIA,serializar_response,args->cliente_fd);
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
        usleep(args->memoria->retardo_memoria*1000);
        printf("Memoria recibió op_code: %d\n", codigo);


        // 2) Despachamos y, para cada caso, llamamos a recibir_payload
        switch (codigo) {
            case OBTENER_MARCO: {
            msg_entrada_a_tabla entrada_a_tabla_msg;
            if (recibir_payload(&entrada_a_tabla_msg,deserializar_msg_entrada_a_tabla,args->cliente_fd) < 0) {
                log_error(logger, "Error al recibir msg_entrada_a_tabla");
                break;
            }
            pthread_mutex_lock(&args->memoria->mutex);
            char* key = string_itoa(entrada_a_tabla_msg.pid);
            metrics_t* met = dictionary_get(memoria_global->metrics, key);
            if (!met) {
                log_error(logger, "No se encontraron métricas para PID %s", key);
            } else {
            met->accesos_tablas += entrada_a_tabla_msg.cantidad_entradas;  // cada nivel de tabla
            met->instr_solicitadas += 1;                      // cada vez que piden un marco
            }
            free(key);
            uint32_t numero_marco = obtener_marco(entrada_a_tabla_msg);
            pthread_mutex_unlock(&args->memoria->mutex);
            enviar_marco(numero_marco, args->cliente_fd);
            free(entrada_a_tabla_msg.entradas);
            break;
            }

            case OBTENER_INSTRUCCION: {
                msg_process process_msg;

                recibir_payload(&process_msg,(deserializador_t)deserialize_msg_process,args->cliente_fd);
                printf(" PID recibido: %u\n", process_msg.PID);
                char* key = string_itoa(process_msg.PID);
                pthread_mutex_lock(&args->memoria->mutex);
                t_list* insts = dictionary_get(args->memoria->scripts, key);
                free(key);
                char* instruccion;
                if (!insts || process_msg.PC >= list_size(insts)) {
                    log_warning(logger,"PID %u: PC %u fuera de rango", process_msg.PID, process_msg.PC);
                    instruccion = strdup("NOOP");
                } else {
                    instruccion = strdup(list_get(insts, process_msg.PC));
                }
                pthread_mutex_unlock(&args->memoria->mutex);
                response res = { .status = OK, .msj = instruccion };
                log_info(logger,"## PID: %u - Obtener instrucción: %u - Instrucción: %s",process_msg.PID,process_msg.PC,instruccion);
                enviar_estructura(&res,OBTENER_INSTRUCCION,serializar_response,args->cliente_fd);
                free(instruccion);
                break;
            }
            case LEER_MEMORIA: {
                msg_leer_mem lm;
                recibir_payload(&lm,deserializar_msg_leer_mem,args->cliente_fd);
                printf("Leer memoria: dir=%u, size=%u\n",lm.direccion_fisica, lm.tamanio);
                log_info(logger,"## PID: %u - Lectura - Dir. Física: %u - Tamaño: %u",lm.pid, lm.direccion_fisica, lm.tamanio);
                log_info(logger,"pid: %d",lm.pid);
                char* key = string_itoa(lm.pid);
                pthread_mutex_lock(&args->memoria->mutex);
                metrics_t* met = dictionary_get(memoria_global->metrics, key);
                if (!met) {
                    log_error(logger, "No se encontraron métricas para PID %s", key);
                } else {
                met->lecturas += 1;
                }
                free(key);
                void* val = leer_memoria(lm.direccion_fisica,lm.tamanio);
                pthread_mutex_unlock(&args->memoria->mutex);
                msg_buffer res;
                res.tamanio=lm.tamanio;
                res.buffer=val;
                res.status=OK;
                enviar_valor(args->cliente_fd, res);
                free(val);
                break;
            }
            case ESCRIBIR_MEMORIA: {
                response res;
                msg_write_mem wm;
                recibir_payload(&wm,deserializar_msg_write_mem,args->cliente_fd);
                printf("Escribir memoria: dir=%u, size=%u, val='%s'\n",wm.direccion_fisica, wm.tamanio, wm.valor);
                log_info(logger,"## PID: %u - Escritura - Dir. Física: %u - Tamaño: %u",wm.pid, wm.direccion_fisica, wm.tamanio);
                char* key = string_itoa(wm.pid);
                pthread_mutex_lock(&args->memoria->mutex);
                metrics_t* met = dictionary_get(memoria_global->metrics, key);
                if (!met) {
                    log_error(logger, "No se encontraron métricas para PID %s", key);
                } else {
                    met->escrituras += 1;
                }
                free(key);
                escribir_memoria(wm.direccion_fisica, wm.valor, wm.tamanio);
                pthread_mutex_unlock(&args->memoria->mutex);
                res.status=OK;
                res.msj="OK";
                enviar_estructura(&res,ESCRIBIR_MEMORIA,serializar_response,args->cliente_fd);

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

    printf(" Tipo cliente recibido: %d",args->cliente);

    // RESPONDER AL HANDSHAKE

    if (args->cliente==CLIENTE_KERNEL) {
        response res;
        g_kernel_fd = args->cliente_fd;
        res.msj="ok";
        res.status=OK;
        enviar_estructura(&res,HANDSHAKE,serializar_response,args->cliente_fd);
        printf(" Conexión aceptada del Kernel\n");
        log_info(logger, "## Kernel Conectado - FD del socket: %d", args->cliente_fd);
        manejar_comunicacion_kernel(args);
    } else if (args->cliente==CLIENTE_CPU) {
        res_hsk_cpu_memoria res;
        res.status=OK;
        res.entradas_tabla=memoria->entradas_tabla;
        res.niveles_memoria=memoria->niveles_memoria;
        res.tamanio_pagina=memoria->tamanio_pagina;
        enviar_estructura(&res,HANDSHAKE,(serializador_t)serializar_res_hsk_cpu_memoria,args->cliente_fd);
        printf(" Conexión aceptada de una CPU\n");
        log_info(logger, "## CPU Conectada - FD del socket: %d", args->cliente_fd);
        manejar_comunicacion_cpu(args);
    } else {
        printf("Tipo de cliente no reconocido: %d", args->cliente);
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
    // 1) Arranca servidor y loggea
    int servidor_fd = iniciar_servidor(puerto);
    logger = logger_ext;
    log_info(logger, "Servicio de memoria online");

    // 2) Inicializa tu tabla raíz como antes
    tabla_raiz_global = crear_tabla_niveles(memoria->niveles_memoria,
                                            memoria->entradas_tabla);

    // 3) Configura el buffer de swap: apunta g_memoria al inicio de tu memoria física
    //    Si tu memoria física es char memoria_fisica[MARCOS_TOTAL][TAM_PALABRA]:
    g_memoria = memoria->memoria_fisica;

    // 4) Inicializa el módulo de swap
    //    Lee la ruta desde tu config (ej: PATH_SWAPFILE)
     const char* swap_path = config_get_string_value(memoria->config,"PATH_SWAPFILE");
    swap_init(swap_path, logger);

    // 5) Registra los callbacks que ya implementaste
    swap_set_paginas_por_pid(  paginas_por_pid      );
    swap_set_liberar_marcos(   liberar_marcos       );
    swap_set_hay_espacio(      hay_espacio_wrapper  );
    swap_set_asignar_marcos(   asignar_marcos       );
    swap_set_obtener_marco(    obtener_marco_wrapper);
    swap_set_send_ok(          enviar_ok_a_kernel   );
    swap_set_send_error(       enviar_error_a_kernel);
    swap_set_send_ok   (swap_send_ok);
    swap_set_send_error(swap_send_error);

    // 6) Ahora continúas aceptando clientes normalmente
    while (1) {
        int cliente_fd = aceptar_cliente(servidor_fd);
          tipo_cliente tipo_cliente;
         int bytes = recv(cliente_fd, &tipo_cliente, sizeof(tipo_cliente), 0);

     if (bytes <= 0) {
        printf(" Error recibiendo tipo de cliente\n");
        close(cliente_fd);
        
    }else{
        t_clienteArgs* args = malloc(sizeof(t_clienteArgs));
        args->cliente_fd = cliente_fd;
        args->logger    = logger;
        args->memoria   = memoria;
        args->cliente=tipo_cliente;

        pthread_t hilo;
        pthread_create(&hilo, NULL, manejar_cliente_wrapper, args);
        pthread_detach(hilo);

    }

    }

    // Nunca llega aquí, pero si lo hiciera:
    swap_destroy();
    pthread_mutex_destroy(&memoria_global->mutex);
}

//FUNCIONES VACIAS

/*void suspender_proceso(uint32_t pid) {
    log_info(logger, "Suspendiendo proceso %d", pid);
}*/

void finalizar_proceso(uint32_t pid) {
    log_info(logger, "## (%u) - Solicitó syscall: FINALIZAR_PROCESO", pid);
    char* key = string_itoa(pid);
    metrics_t* met = dictionary_remove(memoria_global->metrics, key);
    uint32_t tamanio = dictionary_get(memoria_global->tamanios_por_pid, key);
    liberar_paginas_proceso(tamanio);
     if (met) {
        log_info(logger,
             "## PID: %u - Proceso Destruido - Métricas - "
            "Acc.T.Pag: %u; Inst.Sol.: %u; "
            "SWAP: %u; Mem.Prin.: %u; Lec.Mem.: %u; Esc.Mem.: %u",
            pid,
            met->accesos_tablas,
            met->instr_solicitadas,
            met->swap_downs,
            met->swap_ups,
            met->lecturas,
            met->escrituras
        );
         free(met);
    } else {
        log_warning(logger, "No encontré métricas para PID %u", pid);
    }
    liberar_marcos(pid);
    t_list* scripts = dictionary_remove(memoria_global->scripts, key);
    if (scripts) {
        list_destroy_and_destroy_elements(scripts, free);
    }
    free(key);
    swap_clean(pid);
    log_info(logger, "## (%u) - Finaliza el proceso", pid);

}

void dump_memoria(uint32_t pid) {
    log_info(logger, "## PID: %u - Memory Dump solicitado", pid);
    const char* dump_dir = config_get_string_value(memoria_global->config, "DUMP_PATH");

    // Crear directorio si no existe
    struct stat st = {0};
    if (stat(dump_dir, &st) == -1) {
        if (mkdir(dump_dir, 0755) != 0) {
            log_error(logger, "No se pudo crear el directorio %s: %s", dump_dir, strerror(errno));
            return;
        }
    }

    time_t now = time(NULL);
    char* filename = string_from_format("%s/%u-%ld.dmp", dump_dir, pid, now);
    FILE* f = fopen(filename, "wb");
    if (!f) {
        perror("fopen");  // Para debug en consola
        log_error(logger, "Error creando dump file %s", filename);
        free(filename);
        return;
    }

    t_list* paginas = paginas_por_pid(pid);
    for (int i = 0; i < list_size(paginas); ++i) {
        pagina_t* p = list_get(paginas, i);
        fwrite((char*)g_memoria + p->marco * memoria_global->tamanio_pagina,
               memoria_global->tamanio_pagina, 1, f);
        free(p);
    }

    list_destroy(paginas);
    fclose(f);
    free(filename);
    log_info(logger, "## PID: %u - Memory Dump completado", pid);
}



char* obtener_instruccion(uint32_t pid, uint32_t pc) {
    // Convierte el PID a string para usarlo de clave
    char* key = string_itoa(pid);
    t_list* insts = dictionary_get(memoria_global->scripts, key);
    free(key);

    if (!insts) {
        log_warning(logger, "PID %u no registrado", pid);
        return strdup("NOOP");
    }
    if (pc >= list_size(insts)) {
        log_warning(logger, "PID %u: PC %u fuera de rango (total=%u)",
                    pid, pc, list_size(insts));
        return strdup("NOOP");
    }
    // Duplicá la cadena para que el caller la pueda free()
    return strdup(list_get(insts, pc));
}

void enviar_instruccion(int fd, char* instruccion) {
    response res;
    res.status=OK;
    res.msj=instruccion;
    enviar_estructura(&res,OBTENER_INSTRUCCION,serializar_response,fd);
    printf("[debug] Enviando instrucción '%s' al socket %d\n", instruccion, fd);
}


/*char* leer_memoria(uint32_t direccion_fisica) {
    if (direccion_fisica >= MARCOS_TOTAL) {
        log_warning(logger, "Intento de lectura fuera de rango");
        return strdup("<INVALID>");
    }
    printf("📖 DEBUG: lectura de marco %d = '%s'\n", direccion_fisica, memoria_fisica[direccion_fisica]);
    return strdup(memoria_fisica[direccion_fisica]);
}*/

/*void escribir_memoria(uint32_t direccion_fisica, char* valor, uint32_t tamanio) {
    printf(" DEBUG: escritura en marco %d -> '%s' (%d bytes)\n", direccion_fisica, valor, tamanio);
    if (direccion_fisica >= MARCOS_TOTAL) {
        log_warning(logger, "Intento de escritura fuera de rango");
        return;
    }

    strncpy(memoria_fisica[direccion_fisica], valor, TAM_PALABRA);
    memoria_fisica[direccion_fisica][TAM_PALABRA - 1] = '\0'; // seguridad
    log_info(logger, "Escribiendo en marco %d: '%s'", direccion_fisica, memoria_fisica[direccion_fisica]);
}*/



void escribir_memoria(uint32_t direccion_fisica, char* valor, uint32_t tamanio) {
    uint32_t nro_marco = direccion_fisica / memoria_global->tamanio_pagina;
    uint32_t offset = direccion_fisica % memoria_global->tamanio_pagina;

    if (nro_marco >= memoria_global->marcos_total) {
        log_warning(logger, "Dirección fuera del rango de memoria física");
        return;
    }

    if (offset + tamanio > memoria_global->tamanio_pagina) {
        log_warning(logger, "Escritura se pasa del marco %u (offset %u + %u bytes > %u)",
                    nro_marco, offset, tamanio, memoria_global->tamanio_pagina);
        return;
    }

 
    memcpy(memoria_global->memoria_fisica + direccion_fisica, valor, tamanio);

    log_debug(logger, "Escritura OK: marco %u, offset %u, %u bytes -> '%.*s'",
              nro_marco, offset, tamanio, tamanio, valor);
}




/*void escribir_memoria(uint32_t direccion_fisica, char* valor, uint32_t tamanio) {
    uint32_t nro_marco = direccion_fisica / TAM_PALABRA;
    uint32_t offset = direccion_fisica % TAM_PALABRA;

    if (nro_marco >= MARCOS_TOTAL) {
        log_warning(logger, "Dirección fuera del rango de memoria");
        return;
    }

    if (offset + tamanio > TAM_PALABRA) {
        log_warning(logger, "Escritura se pasa del marco %u (offset %u + %u bytes > %u)",
                    nro_marco, offset, tamanio, TAM_PALABRA);
        return;
    }

    memcpy(memoria_fisica[nro_marco] + offset, valor, tamanio);

    log_debug(logger, "Escritura OK: marco %u, offset %u, %u bytes -> '%.*s'",
              nro_marco, offset, tamanio, tamanio, valor);
}*/


void mostrar_posiciones_null(char* buffer, size_t tamanio) {
    printf("Posiciones de '\\0' en el buffer:\n");
    for (size_t i = 0; i < tamanio; i++) {
        if (buffer[i] == '\0') {
            printf(" - Posición %zu\n", i);
        }
    }
}


void* leer_memoria(uint32_t direccion_fisica, uint32_t tamanio) {
    uint32_t marco = direccion_fisica / memoria_global->tamanio_pagina;
    uint32_t desplazamiento = direccion_fisica % memoria_global->tamanio_pagina;

    if (marco >= memoria_global->marcos_total || desplazamiento + tamanio > memoria_global->tamanio_pagina) {
        log_warning(logger, "Lectura fuera de rango");
        return NULL;
    }

    void* buffer = malloc(tamanio);
    if (!buffer) {
        log_error(logger, "Fallo al reservar memoria para lectura");
        return NULL;
    }

    memset(buffer, 0, tamanio);
    memcpy(buffer, memoria_global->memoria_fisica + direccion_fisica, tamanio);

    return buffer;
}

/*void* leer_memoria(uint32_t direccion_fisica, uint32_t tamanio) {
    
    uint32_t marco = direccion_fisica / TAM_PALABRA;
    uint32_t desplazamiento = direccion_fisica % TAM_PALABRA;

    if (marco >= MARCOS_TOTAL || desplazamiento + tamanio > TAM_PALABRA) {
        log_warning(logger, "Lectura fuera de rango");
        return NULL;
    }

    // Reservar buffer con espacio para \0 extra
    void* buffer = malloc(tamanio);
    memset(buffer,0,tamanio);
    if (!buffer) {
        log_error(logger, "Fallo al reservar memoria para lectura");
        return NULL;
    }

    memcpy(buffer, memoria_fisica[marco] + desplazamiento, tamanio);
    return buffer;
}*/








void enviar_valor(int fd, msg_buffer msg) {
    enviar_estructura(&msg,LEER_MEMORIA,serializar_msg_buffer,fd);
}


void inicializar_estructuras_memoria(uint32_t pid, uint32_t tamanio,char* nombre) {
    log_info(logger, "Inicializando estructuras para PID %d (tamanio %d)", pid, tamanio);
    //log_info(logger, "Script: %s", nombre);
    tabla_paginas_t* tabla = crear_tabla_niveles(memoria_global->niveles_memoria,memoria_global->entradas_tabla);
    char* key = string_itoa(pid);
    dictionary_put(memoria_global->tablas_por_pid, key, tabla);
    metrics_t* m = calloc(1, sizeof(metrics_t));
    dictionary_put(memoria_global->metrics, key, m);
    free(key);
}








//};
status cargar_pseudocodigo(t_memoria* memoria, uint32_t pid, const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) {
        log_error(logger, "No pude abrir %s para PID %u", path, pid);
        return ERROR;
    }

    t_list* insts = list_create();
    char* linea = NULL;
    size_t len = 0;
    ssize_t read;
    while ((read = getline(&linea, &len, f)) != -1) {
        if (read > 0 && linea[read-1] == '\n')
            linea[read-1] = '\0';
        list_add(insts, string_duplicate(linea));
    }
    free(linea);
    fclose(f);

    char* key = string_itoa(pid);
    dictionary_put(memoria->scripts, key, insts);
    free(key);
    return OK;
}

void reservar_paginas_proceso(uint32_t tamanio){
 uint32_t paginas_necesarias = (tamanio + memoria_global->tamanio_pagina - 1) / memoria_global->tamanio_pagina;
 memoria_global->marcos_reservados+=paginas_necesarias;
 log_info(logger,"Paginas reservadas: %d" , paginas_necesarias);
}

void liberar_paginas_proceso(uint32_t tamanio){
 uint32_t paginas_liberadas = (tamanio + memoria_global->tamanio_pagina - 1) / memoria_global->tamanio_pagina;
 memoria_global->marcos_reservados-=paginas_liberadas;
 log_info(logger,"Paginas liberadas: %d" , paginas_liberadas);
}


bool check_space(uint32_t tamanio) {

    uint32_t paginas_necesarias = (tamanio + memoria_global->tamanio_pagina - 1) / memoria_global->tamanio_pagina;
    uint32_t marcos_disponibles=memoria_global->marcos_total-memoria_global->marcos_reservados;
    log_info(logger,"CHECKSPACE: disponibles: %d , requeridas: %d",marcos_disponibles,paginas_necesarias);

  return marcos_disponibles>=paginas_necesarias;
    


}


// reserva el primer bit=1 y lo marca a 0; retorna índice o -1
static int reservar_marco_libre(t_memoria* m) {
    for (size_t i = 0; i < m->marcos_total; i++) {
        if (bitarray_test_bit(m->marcos_libres, i)) {
            bitarray_clean_bit(m->marcos_libres, i);
            return i;
        }
    }
    return -1;
}

uint32_t obtener_marco(msg_entrada_a_tabla entrada) {
    uint32_t E = memoria_global->entradas_tabla;
    uint32_t nro_pagina = 0;

    for (uint32_t i = 0; i < entrada.cantidad_entradas; i++) {
        nro_pagina = nro_pagina * E + entrada.entradas[i];
    }
    char* key = string_itoa(entrada.pid);
    tabla_paginas_t* tabla = dictionary_get(memoria_global->tablas_por_pid, key);
    free(key);

    uint32_t marco = obtener_marco_pagina(tabla,memoria_global->niveles_memoria,memoria_global->entradas_tabla,nro_pagina);
    if (marco == UINT32_MAX) {
        int libre = reservar_marco_libre(memoria_global);
        if (libre < 0) {
            log_error(logger, "No hay marcos libres para PID %u", entrada.pid);
            return 0;
        }
        marco = libre;
        asignar_marco_pagina(tabla,memoria_global->niveles_memoria,memoria_global->entradas_tabla,nro_pagina,marco);
        log_info(logger, "Asignado marco %u a pagina %u (PID %u)",marco, nro_pagina, entrada.pid);
    }

    return marco;
}
void enviar_marco(uint32_t numero_marco, int cliente_fd) {
    msg_frame m = { .frame = numero_marco };
    enviar_estructura(&m,OBTENER_MARCO,serializar_msg_frame,cliente_fd);
}


// -----------------------------------------------------------------------------
// Wrappers para integrar swap_module con tus estructuras
// -----------------------------------------------------------------------------

// Deben ir en memory.c, antes de iniciar_servicio_memoria

// Función auxiliar para destruir recursivamente una tabla multinivel
static void tabla_destroy_rec(tabla_paginas_t* tabla,
                              uint32_t niveles_restantes,
                              uint32_t entradas_por_tabla) {
    if (!tabla) return;

    if (niveles_restantes > 1) {
        // Nivel intermedio: destruyo cada subtabla
        for (uint32_t i = 0; i < entradas_por_tabla; ++i) {
            entrada_t ent = tabla->entradas[i];
            tabla_paginas_t* sub = (tabla_paginas_t*)ent.puntero_a_tabla;
            tabla_destroy_rec(sub, niveles_restantes - 1, entradas_por_tabla);
        }
    }

    // Finalmente libero este nivel
    free(tabla->entradas);
    free(tabla);
}

// Función pública para destruir
void destruir_tabla(tabla_paginas_t* tabla,
                    uint32_t niveles_restantes,
                    uint32_t entradas_por_tabla) {
    tabla_destroy_rec(tabla, niveles_restantes, entradas_por_tabla);
}


// Recorre recursivamente para extraer todas las páginas asignadas a un PID
static void recorrer(tabla_paginas_t* tabla,
                     uint32_t nivel_actual,
                     uint32_t virt_page,
                     uint32_t pid,
                     t_list* lista) {
    for (uint32_t i = 0; i < memoria_global->entradas_tabla; ++i) {
        entrada_t ent = tabla->entradas[i];
        uint32_t nueva_vp = virt_page * memoria_global->entradas_tabla + i;

        if (nivel_actual == memoria_global->niveles_memoria) {
            // Hoja: si está presente, recojo el marco
            if (ent.presente) {
                pagina_t* p = malloc(sizeof(pagina_t));
                p->pid        = pid;
                p->nro_pagina = nueva_vp;
                p->marco      = ent.nro_marco;
                list_add(lista, p);
            }
        } else {
            // Nivel intermedio: bajo a la subtabla
            tabla_paginas_t* sub = (tabla_paginas_t*)ent.puntero_a_tabla;
            if (sub) {
                recorrer(sub,
                         nivel_actual + 1,
                         nueva_vp,
                         pid,
                         lista);
            }
        }
    }
}

// Entrada pública para obtener lista de páginas de un PID
t_list* paginas_por_pid(uint32_t pid) {
    t_list* lista = list_create();
    char* key = string_itoa(pid);
    tabla_paginas_t* raiz = dictionary_get(memoria_global->tablas_por_pid, key);
    free(key);

    if (raiz) {
        recorrer(raiz, 1, 0, pid, lista);
    }
    return lista;
}

// Libera todos los marcos usados por el PID y destruye su tabla
void liberar_marcos(uint32_t pid) {
    // 1) Libero los marcos del bitarray
    t_list* paginas = paginas_por_pid(pid);
    for (int i = 0; i < list_size(paginas); ++i) {
        pagina_t* p = list_get(paginas, i);
        bitarray_set_bit(memoria_global->marcos_libres, p->marco);
        free(p);
    }
    list_destroy(paginas);

    // 2) Quito y destruyo la tabla multinivel
    char* key = string_itoa(pid);
    tabla_paginas_t* raiz = dictionary_remove(memoria_global->tablas_por_pid, key);
    free(key);
    if (raiz) {
        destruir_tabla(raiz,memoria_global->niveles_memoria,memoria_global->entradas_tabla);
    }
}

// 3) ¿Hay espacio libre para recargar PID?
//    Asume que guardaste el tamanio de cada pid en un dict PID->uint32_t
int hay_espacio_wrapper(uint32_t pid) {
    char* key = string_itoa(pid);
    // Recupero el tamaño original (guardado como uintptr_t)
    uint32_t tamanio = (uint32_t)(uintptr_t)
        dictionary_get(memoria_global->tamanios_por_pid, key);
    free(key);
    return check_space(tamanio) ? 1 : 0;
}
// 4) Preasigna marcos (no es necesario si get_marco ya reserva)
void asignar_marcos(uint32_t pid) {
    // nada
}

// 5) Adaptador de obtener_marco(pid, nro_pagina)
uint32_t obtener_marco_wrapper(uint32_t pid, uint32_t nro_pagina) {
    msg_entrada_a_tabla e = {
        .pid = pid,
        .cantidad_entradas = 1,
        .entradas = malloc(sizeof(uint32_t))
    };
    e.entradas[0] = nro_pagina;
    uint32_t m = obtener_marco(e);
    free(e.entradas);
    return m;
}

// 6) Notificaciones OK/ERROR de vuelta al Kernel
void enviar_ok_a_kernel(uint32_t pid) {
    response r = { .status = OK, .msj = "" };
    enviar_estructura(&r, SUSPENDER_PROCESO, serializar_response, g_kernel_fd);
}
void enviar_error_a_kernel(uint32_t pid) {
    response r = { .status = ERROR, .msj = "" };
    enviar_estructura(&r, SUSPENDER_PROCESO, serializar_response, g_kernel_fd);
}


void suspender_proceso(uint32_t pid) {
    swap_suspend(pid);
}

void desuspender_proceso(uint32_t pid) {
    swap_resume(pid);
}