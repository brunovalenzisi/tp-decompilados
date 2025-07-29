#include "../include/memory.h"
#include"../include/estructuras_memoria.h"





// Simulación de marcos físicos reales



// Tabla raíz para el sistema de páginas
tabla_paginas_t* tabla_raiz_global = NULL;

//#include "../../utils/src/utils/gutils.h"
t_log* logger = NULL;

static t_memoria* memoria_global = NULL;


t_config* cargar_configuracion(char* path) {
    return config_create(path);
}


t_memoria* memoria_crear(t_config* config){
    t_memoria* memoria=malloc(sizeof(t_memoria));
    if (!memoria) return NULL;
    int tamanio_pagina=config_get_int_value(config,"TAM_PAGINA");
    int tamanio_total=config_get_int_value(config,"TAM_MEMORIA");
    int marcos_total=tamanio_total/tamanio_pagina;


    memoria->entradas_tabla=config_get_int_value(config,"ENTRADAS_POR_TABLA");
    memoria->niveles_memoria=config_get_int_value(config,"CANTIDAD_NIVELES");
    memoria->tamanio_pagina=tamanio_pagina;
    memoria->retardo_memoria=config_get_int_value(config,"RETARDO_MEMORIA");
    memoria->retardo_swap=config_get_int_value(config,"RETARDO_SWAP");
    memoria->tamanio_total=tamanio_total;
    memoria->path_swapp=strdup(config_get_string_value(config,"PATH_SWAPFILE"));
    memoria->path_dump=strdup(config_get_string_value(config,"DUMP_PATH"));
    memoria->path_instrucciones = strdup(config_get_string_value(config, "PATH_INSTRUCCIONES"));
    memoria->marcos_total=marcos_total;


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
           /* case INICIALIZAR_PROCESO: {
                msg_init_proc init_msg;
                response res;
                char* ruta;
                recibir_payload(&init_msg,deserializar_msg_init_proc,args->cliente_fd);
                //recibir_estructura(&init_msg, deserializar_msg_init_proc, args->cliente_fd);
                if(check_space(init_msg.tamanio_proceso)){
                inicializar_estructuras_memoria(init_msg.pid,init_msg.tamanio_proceso,init_msg.nombre);
                ruta = string_from_format("%s/%s", args->memoria->path_instrucciones, init_msg.nombre);
                status code=cargar_pseudocodigo(args->memoria,init_msg.pid,ruta);
                if(code==OK){
                res.status = OK; 
                res.msj = "OK";
                }else{
                res.status = ERROR; 
                res.msj = "no se encuentra el archivo de pseudocodigo";
                }
                }
                    else{
                    res.status=ERROR;
                    res.msj = "Lugar insuficiente";
                    }

                enviar_estructura(&res,INICIALIZAR_PROCESO,serializar_response,args->cliente_fd);
                free(ruta);
                free(init_msg.nombre);
                break;
            }*/

            case INICIALIZAR_PROCESO: {
                msg_init_proc init_msg;
                recibir_payload(&init_msg, deserializar_msg_init_proc, args->cliente_fd);
                if (!check_space(init_msg.tamanio_proceso)) {
                    response res = { .status = ERROR, .msj = "Lugar insuficiente" };
                    enviar_estructura(&res, INICIALIZAR_PROCESO, serializar_response, args->cliente_fd);
                    break;
                }
                inicializar_estructuras_memoria(init_msg.pid,init_msg.tamanio_proceso,init_msg.nombre);
                char* ruta = string_from_format("%s/%s",args->memoria->path_instrucciones,init_msg.nombre);
                status code = cargar_pseudocodigo(args->memoria, init_msg.pid, ruta);
                free(ruta);
                response res = {.status = (code == OK ? OK : ERROR),.msj    = (code == OK ? "OK" : "No pude abrir el script")};
                enviar_estructura(&res, INICIALIZAR_PROCESO, serializar_response, args->cliente_fd);
                free(init_msg.nombre);
                break;
            }


            case SUSPENDER_PROCESO:
            case FINALIZAR_PROCESO:
            case DESUSPENDER_PROCESO:
            case DUMP_MEMORIA: {
                msg_pid pid_msg;
                response res;
                recibir_payload(&pid_msg,deserializar_msg_pid,args->cliente_fd);
                //recibir_estructura(&pid_msg, deserializar_msg_pid, args->cliente_fd);
                if (codigo_operacion == SUSPENDER_PROCESO){
                    suspender_proceso(pid_msg.pid);
                    res.msj="Proceso suspendido con exito";
                    res.status=OK;
                    enviar_estructura(&res,SUSPENDER_PROCESO, serializar_response,args->cliente_fd);
                }
                else if (codigo_operacion == DESUSPENDER_PROCESO){
                    // implementar desuspender_proceso 
                    res.msj="Proceso reiniciado con exito en memoria";
                    res.status=OK;
                    enviar_estructura(&res,DESUSPENDER_PROCESO, serializar_response,args->cliente_fd);
                }
                
                else if (codigo_operacion == FINALIZAR_PROCESO){

                    finalizar_proceso(pid_msg.pid);
                    response res;
                    res.msj="Proceso finalizado en memoria";
                    res.status=OK;
                    enviar_estructura(&res,FINALIZAR_PROCESO,serializar_response,args->cliente_fd);
                }
                else{
                    dump_memoria(pid_msg.pid);
                    res.status=OK;
                    res.msj="Dump realizado con exito en memoria";
                    enviar_estructura(&res,DUMP_MEMORIA,serializar_response,args->cliente_fd);
                }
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

            /*case OBTENER_MARCO: {
                msg_entrada_a_tabla entrada_a_tabla_msg;
                
                recibir_estructura(&entrada_a_tabla_msg,deserializar_msg_entrada_a_tabla,args->cliente_fd);
                uint32_t numero_marco= obtener_marco(entrada_a_tabla_msg);
                enviar_marco(numero_marco,args->cliente_fd);
                free(entrada_a_tabla_msg.entradas); // corregir para que libere todas las posiciones del array
                break;
            }*/
            case OBTENER_MARCO: {
    // 1) Deserializo solo el payload (size + datos)
    msg_entrada_a_tabla entrada_a_tabla_msg;
    if (recibir_payload(&entrada_a_tabla_msg,
                        deserializar_msg_entrada_a_tabla,
                        args->cliente_fd) < 0) {
        log_error(logger, "Error al recibir msg_entrada_a_tabla");
        break;
    }

    // 2) Calculo el número de marco
    uint32_t numero_marco = obtener_marco(entrada_a_tabla_msg);

    // 3) Lo envío de vuelta
    enviar_marco(numero_marco, args->cliente_fd);

    // 4) Limpio el array de índices
    free(entrada_a_tabla_msg.entradas);
    break;
}
            case OBTENER_INSTRUCCION: {
                msg_process process_msg;

                recibir_payload(&process_msg,deserialize_msg_process,args->cliente_fd);
                printf(" PID recibido: %u\n", process_msg.PID);
                char* key = string_itoa(process_msg.PID);
                t_list* insts = dictionary_get(args->memoria->scripts, key);
                free(key);
                char* instruccion;
                if (!insts || process_msg.PC >= list_size(insts)) {
                    log_warning(logger,"PID %u: PC %u fuera de rango", process_msg.PID, process_msg.PC);
                    instruccion = strdup("NOOP");
                } else {
                    instruccion = strdup(list_get(insts, process_msg.PC));
                }
                response res = { .status = OK, .msj = instruccion };
                log_info(logger,"instruccion que va a enviar memoria: %s",instruccion);
                enviar_estructura(&res,OBTENER_INSTRUCCION,serializar_response,args->cliente_fd);
                free(instruccion);
                break;
            }
            case LEER_MEMORIA: {
                msg_leer_mem lm;
                recibir_payload(&lm,deserializar_msg_leer_mem,args->cliente_fd);
                printf("Leer memoria: dir=%u, size=%u\n",lm.direccion_fisica, lm.tamanio);
                void* val = leer_memoria(lm.direccion_fisica,lm.tamanio);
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
                escribir_memoria(wm.direccion_fisica, wm.valor, wm.tamanio);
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
        response res;
        res.msj="ok";
        res.status=OK;
        enviar_estructura(&res,HANDSHAKE,serializar_response,args->cliente_fd);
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
    log_info(logger,"Servicio de memoria online. Tamanio Total: %d,Numero de Marcos: %d, Tamanio de Marco: %d",memoria->tamanio_total,memoria->marcos_total,memoria->tamanio_pagina);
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

    //aca es importante devolver el status OK si salio todo bien o ERROR si hubo error, para que el kernel lo maneje adecuadamente y termine el proceso
    log_info(logger, "Realizando dump de memoria para PID %d", pid);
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
    log_info(logger, nombre);
    tabla_paginas_t* tabla = crear_tabla_niveles(memoria_global->niveles_memoria,memoria_global->entradas_tabla);
    char* key = string_itoa(pid);
    dictionary_put(memoria_global->tablas_por_pid, key, tabla);
    free(key);
}

/*uint32_t obtener_marco(msg_entrada_a_tabla entrada){
uint32_t numero_marco=0;
return numero_marco;

};*/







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


bool check_space(uint32_t tamanio) {
    uint32_t paginas_necesarias =
        (tamanio + memoria_global->tamanio_pagina - 1) / memoria_global->tamanio_pagina;

    uint32_t libres = 0;
    t_bitarray *ba = memoria_global->marcos_libres;

    for (uint32_t i = 0; i < ba->size; i++) {
        if (bitarray_test_bit(ba, i)) {
            libres++;
            if (libres >= paginas_necesarias) {
                log_info(logger, "[check_space] Se necesitan %u páginas, hay %u libres → TRUE", paginas_necesarias, libres);
                return true;
            }
        }
    }

    log_info(logger, "[check_space] Se necesitan %u páginas, pero solo hay %u libres → FALSE", paginas_necesarias, libres);
    return false;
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