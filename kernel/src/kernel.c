#include "../include/kernel.h"
#include "../include/syscalls.h"
#include "../include/clock.h"
#include "../include/plani_medio_plazo.h"

/*Defino valores iniciales de variables globales*/
t_kernel_config * k_config = NULL;
t_log* logger = NULL; 

bool memoria_disponible=true;
uint32_t pid_contador  = 0;  
pthread_mutex_t mx_pid_contador;
pthread_mutex_t mx_check_memoria;
pthread_mutex_t mx_kernel;

t_cola *cola_new = NULL;
t_cola *cola_ready = NULL;
t_cola *cola_exec = NULL;
t_cola *cola_susp_ready = NULL;
t_cola *cola_blocked = NULL; 
t_cola* cola_desalojos_fallidos=NULL;

t_lista* lista_cpus=NULL;
t_tgp* tabla_global_procesos=NULL;
t_diccionario * diccionario_io = NULL; 


sem_t sem_iniciar_planificador_largo_plazo; 
sem_t sem_activar_rutina_lp; 
sem_t sem_hay_cpu_disponible; 
sem_t sem_hay_procesos_ready;
sem_t sem_hay_procesos_exec; 
sem_t sem_hay_procesos_blocked; 
sem_t sem_hay_procesos_suspended_ready; 
pthread_cond_t signal_memoria_liberada; 


/*--------------------*/
void cargar_config_kernel(char *path_config) {
    t_config* config = config_create(path_config);
    k_config = (t_kernel_config*) malloc(sizeof(t_kernel_config));
    k_config->log_level=cast_log_level(config_get_string_value(config, "LOG_LEVEL"));
    k_config->ip_memoria = strdup(config_get_string_value(config, "IP_MEMORIA"));
    k_config->puerto_memoria = strdup(config_get_string_value(config, "PUERTO_MEMORIA"));
    k_config->puerto_esc_dispatch = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH"));
    k_config->puerto_esc_interrupt = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT"));
    k_config->puerto_esc_io = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_IO"));
    k_config->algoritmo_pcp = strdup(config_get_string_value(config, "ALGORITMO_CORTO_PLAZO"));
    k_config->algoritmo_ingreso_ready = strdup(config_get_string_value(config, "ALGORITMO_INGRESO_A_READY"));
    k_config->alfa = atof(config_get_string_value(config, "ALFA")); 
    k_config->est_inicial = (uint32_t) atoi(config_get_string_value(config, "ESTIMACION_INICIAL")); 
    k_config->tiempo_susp = (uint32_t) atoi(config_get_string_value(config, "TIEMPO_SUSPENSION"));   
    config_destroy(config);
}

static void _destroy_list_mt (void *ptr); 
static void _destroy_list_me (void *ptr); 



void incrementar_pid_contador () {
    pthread_mutex_lock(&mx_pid_contador);
    pid_contador ++;
    pthread_mutex_unlock(&mx_pid_contador);
}

t_metricas* metricas_crear(){
t_metricas* metricas=malloc(sizeof(t_metricas));
metricas->tiempo_total_bloqueado=0;
metricas->tiempo_total_en_ejecucion=0;
metricas->tiempo_ultima_ejecucion=0;
metricas->tiempo_total_sb=0;
metricas->tiempo_total_new=0;
metricas->tiempo_total_sr=0;
metricas->tiempo_total_ready=0;
metricas->tiempo_total_suspendido=0;
metricas->timestamp_inicio_blocked=0;
metricas->timestamp_inicio_ready=0;
metricas->timestamp_inicio_sb=0;
metricas->timestamp_inicio_sr=0;
metricas->timestamp_inicio_new=0;
metricas->counter_ready=0;
metricas->counter_blocked=0;
metricas->counter_execute=0;
metricas->counter_sr=0;
metricas->counter_sb=0;
return metricas;
}

t_pcb * crear_pcb (uint32_t tamanio_proceso) {
    t_pcb *pcb = (t_pcb*) malloc (sizeof(t_pcb));
    pcb->metricas=metricas_crear();
    pthread_mutex_lock(&mx_pid_contador);
    pcb->pid=pid_contador;
    pid_contador++;
    pcb->tamanio_proceso=tamanio_proceso;
    pcb->id_io=NULL;
    pcb->blocked_counter=0;
    pthread_mutex_unlock(&mx_pid_contador);
    pcb->pc=0; 
    pcb->rafaga_estimada=k_config->est_inicial; 
    pcb->tiempo_ejecucion_actual=0;
    pcb->estado=NEW;
    pthread_mutex_init(&pcb->mutex_pcb,NULL); 
  
    return pcb;
}


t_tgp* tgp_crear(){
    t_tgp* tgp=malloc(sizeof(t_tgp));
    t_lista* lista=malloc(sizeof(t_lista));
    lista->lista=list_create();
    pthread_mutex_init(&lista->mx_lista,NULL);
    tgp->lista=lista;
    tgp->size=0;
    return tgp;
}


void tgp_agregar_pcb(t_tgp* tgp,t_pcb* pcb){
    pthread_mutex_lock(&tgp->lista->mx_lista);
    list_add(tgp->lista->lista,pcb);
    pthread_mutex_unlock(&tgp->lista->mx_lista);
    tgp->size++; 
}


bool tgp_comparar_pid(void* parametro1,void* parametro2){
     t_pcb* pcb  = (t_pcb*) parametro1; 
     uint32_t* pid = (uint32_t*) parametro2; 
     return pcb->pid==*pid;
}
bool tgp_comparar_id_cpu(void* parametro1,void* parametro2){
     t_pcb* pcb  = (t_pcb*) parametro1; 
     uint32_t* id_cpu = (uint32_t*) parametro2; 
     return pcb->id_cpu==*id_cpu;
}



t_pcb* tgp_buscar_pcb_por_pid(t_tgp* tgp,uint32_t pid){

    pthread_mutex_lock(&tgp->lista->mx_lista);
    t_pcb* pcb=lista_buscar(tgp->lista->lista,&pid,tgp_comparar_pid);
    pthread_mutex_unlock(&tgp->lista->mx_lista);
    return pcb;
}

t_pcb* tgp_buscar_pcb_por_id_cpu(t_tgp* tgp,uint32_t id_cpu){

    pthread_mutex_lock(&tgp->lista->mx_lista);
    t_pcb* pcb=lista_buscar(tgp->lista->lista,&id_cpu,tgp_comparar_id_cpu);
    pthread_mutex_unlock(&tgp->lista->mx_lista);
    return pcb;
}

bool tgp_comparar_io(void* parametro1,void* parametro2){
     t_pcb* pcb  = (t_pcb*) parametro1; 
     char* modulo = (char*) parametro2;
        if(pcb->id_io!=NULL && modulo != NULL){
     return  strcmp(pcb->id_io, modulo) == 0;
        }
        else {
            return false;
        }
}

t_pcb* tgp_buscar_pcb_por_io(t_tgp* tgp,char* modulo){

    pthread_mutex_lock(&tgp->lista->mx_lista);
    t_pcb* pcb=lista_buscar(tgp->lista->lista,modulo,tgp_comparar_io);
    pthread_mutex_unlock(&tgp->lista->mx_lista);
    return pcb;
}



void tgp_eliminar_pcb(t_tgp* tgp,uint32_t pid){
    pthread_mutex_lock(&tgp->lista->mx_lista);
    t_pcb* pcb=lista_buscar(tgp->lista->lista,&pid,tgp_comparar_pid);
    list_remove_element(tgp->lista->lista,pcb);
    tgp->size--;
    pthread_mutex_unlock(&tgp->lista->mx_lista);
    destruir_pcb(pcb);

}
void tgp_loguear_metricas(t_tgp* tgp,uint32_t pid){
    pthread_mutex_lock(&tgp->lista->mx_lista);
    t_pcb* pcb=lista_buscar(tgp->lista->lista,&pid,tgp_comparar_pid);
    pthread_mutex_unlock(&tgp->lista->mx_lista);
    uint32_t tiempo_espera_promedio=pcb->metricas->tiempo_total_ready/pcb->metricas->counter_ready;
    log_info(logger,"-----------------------------Metricas proceso (%d)-----------------------------",pcb->pid);
    log_info(logger,"## (%d) - Tiempo total en EXECUTE: %d", pcb->pid,pcb->metricas->tiempo_total_en_ejecucion);    
    log_info(logger,"## (%d) - Tiempo total en NEW: %d", pcb->pid,pcb->metricas->tiempo_total_new);    
    log_info(logger,"## (%d) - Tiempo total en READY: %d", pcb->pid,pcb->metricas->tiempo_total_ready);    
    log_info(logger,"## (%d) - Tiempo de espera promedio: %d", pcb->pid,tiempo_espera_promedio);    
    log_info(logger,"## (%d) - Tiempo total en BLOCKED: %d", pcb->pid,pcb->metricas->tiempo_total_bloqueado);    
    log_info(logger,"## (%d) - Tiempo total en SUSPENDIDO-READY: %d", pcb->pid,pcb->metricas->tiempo_total_sr);    
    log_info(logger,"## (%d) - Tiempo total en SUSPENDIDO-BLOCKED: %d", pcb->pid,pcb->metricas->tiempo_total_sb);    
    log_info(logger,"## (%d) - Tiempo total en SUSPENDIDO: %d", pcb->pid,pcb->metricas->tiempo_total_suspendido);    
    log_info(logger,"## (%d) - Contador READY: %d", pcb->pid,pcb->metricas->counter_ready);    
    log_info(logger,"## (%d) - Contador BLOCKED: %d", pcb->pid,pcb->metricas->counter_blocked);    
    log_info(logger,"## (%d) - Contador SUSP_READY: %d", pcb->pid,pcb->metricas->counter_sr);    
    log_info(logger,"## (%d) - Contador SUSP_BLOCKED: %d", pcb->pid,pcb->metricas->counter_sb);    
    log_info(logger,"## (%d) - Contador EXECUTE: %d", pcb->pid,pcb->metricas->counter_execute);    
    log_info(logger,"-------------------------------------------------------------------------------");
}

t_proceso * crear_proceso(char *nombre_archivo, uint32_t tamanio_archivo){

    t_proceso * proceso = malloc(sizeof(t_proceso));
    proceso->nombre_archivo= strdup(nombre_archivo); 
    proceso->size_archivo = tamanio_archivo; 
    proceso->un_pcb = crear_pcb(tamanio_archivo);
    return proceso;
} 

t_pcb* extraer_pcb_y_destruir_proceso(t_proceso* proceso) {
    t_pcb* pcb = proceso->un_pcb;
    free(proceso->nombre_archivo);
    free(proceso);
    return pcb;
}


char* cast_estado_proceso(estado_proceso estado) {
    if (estado==BLOCKED) return "BLOCKED";
    if (estado==EXECUTE) return "EXECUTE";
    if (estado==SUSP_BLOCKED) return "SUSP_BLOCKED";
    if (estado==SUSP_READY) return "SUSP_READY";
    if (estado==NEW) return "NEW";
    if (estado==FINISH) return "FINISH";
    if (estado==READY) return "READY";
}

static void _destroy_list_me (void * ptr) {
    /*casteo inicial con la estructura pensada para las metricas de estado*/

}

static void _destroy_list_mt (void *ptr) {
    /*casteo inicial con la estructura pensada para las metricas de tiempo*/

}

void destruir_pcb (t_pcb * pcb) {
    if (pcb == NULL) return;
    if(pcb->id_io!=NULL){
        free(pcb->id_io);
    }
    free(pcb->metricas);
    free(pcb);
}


/*Inicialización de colas*/
void inicializar_colas_estado (void){
    cola_new = malloc(sizeof(t_cola));
    cola_ready = malloc(sizeof(t_cola));
    cola_susp_ready = malloc(sizeof(t_cola));
    cola_desalojos_fallidos = malloc(sizeof(t_cola));


    cola_new->cola = queue_create(); 
    pthread_mutex_init(&cola_new->mx_cola, NULL);

    cola_ready->cola = queue_create(); 
    pthread_mutex_init(&cola_ready->mx_cola, NULL);

    cola_susp_ready->cola = queue_create(); 
    pthread_mutex_init(&cola_susp_ready->mx_cola, NULL);
    
    cola_desalojos_fallidos->cola = queue_create(); 
    pthread_mutex_init(&cola_desalojos_fallidos->mx_cola, NULL);

}

void inicializar_listas(){
    lista_cpus=malloc(sizeof(t_lista));
    lista_cpus->lista=list_create();
    pthread_mutex_init(&lista_cpus->mx_lista,NULL);
    
    tabla_global_procesos=tgp_crear();
}

void inicializar_diccionarios() {
    diccionario_io = (t_diccionario *) malloc (sizeof(t_diccionario));
    diccionario_io->dic = dictionary_create(); 
    pthread_mutex_init(&diccionario_io->mx_dic, NULL);
}      


void inicializar_estructuras () {
    inicializar_colas_estado();
    inicializar_listas();
    inicializar_diccionarios();
    
    sem_init(&sem_activar_rutina_lp, 0, 0); 
    sem_init(&sem_hay_procesos_ready, 0, 0);
    sem_init(&sem_hay_procesos_exec, 0, 0); 
    sem_init(&sem_hay_procesos_suspended_ready, 0, 0); 
    sem_init(&sem_iniciar_planificador_largo_plazo, 0, 0);
    sem_init(&sem_hay_cpu_disponible, 0, 0);
    pthread_cond_init (&signal_memoria_liberada,NULL);
    pthread_mutex_init(&mx_check_memoria,NULL);
    pthread_mutex_init(&mx_pid_contador, NULL);
    pthread_mutex_init(&mx_kernel, NULL);

}

/*Productor de cola new*/

void agregar_proceso_cola_new(void *proceso)
{
    pthread_mutex_lock(&cola_new->mx_cola);
    queue_push(cola_new->cola, (void*) proceso);
    pthread_mutex_unlock(&cola_new->mx_cola);
    sem_post(&sem_activar_rutina_lp);
}
void agregar_pcb_cola_ready(void *pcb) {
    pthread_mutex_lock(&cola_ready->mx_cola);
    queue_push(cola_ready->cola, (void*) pcb);
    pthread_mutex_unlock(&cola_ready->mx_cola);
    sem_post(&sem_hay_procesos_ready);
    
}

/*Funciones relacionadas a planificadores*/
int size_cola(t_cola * cola_estado)
{
    pthread_mutex_lock(&cola_estado->mx_cola);
    int size = queue_size(cola_estado->cola);
    pthread_mutex_unlock(&cola_estado->mx_cola);
    return size; 
}


bool comparador_tamanio_proceso (void *a, void *b) {
    t_proceso* un_pcb = (t_proceso*) a;
    t_proceso* otro_pcb = (t_proceso*) b;

    return un_pcb->size_archivo < otro_pcb->size_archivo;
}

void *_min_proceso_size_cola_new (void *a, void *b) 
{
    t_proceso * un_proceso = (t_proceso *) a;
    t_proceso * otro_proceso = (t_proceso *) b;
    return un_proceso->size_archivo < otro_proceso->size_archivo? un_proceso : otro_proceso;
}



void queue_push_front(t_queue* queue, void* element) {
    list_add_in_index(queue->elements, 0, element);
}


/*Funciones de conexión*/


bool cpu_comparar_socket(void* parametro1,void* parametro2){
     cpu* nuevo_cpu = (cpu*) parametro1; 
     int* socket = (int*) parametro2; 
     return nuevo_cpu->socket_dispath==*socket;
}

bool cpu_comparar_id(void* parametro1,void* parametro2){
     cpu* nuevo_cpu = (cpu*) parametro1; 
     uint32_t* id = (uint32_t*) parametro2; 
     return nuevo_cpu->id_cpu==*id;
}

bool cpu_esta_disponible(void* elemento, void* dato) {
    cpu* cpu_encontrado = (cpu*)elemento;
    bool* disponible = (bool*)dato;
    return cpu_encontrado->disponible == *disponible;
}



cpu* cpu_buscar_por_socket(int socket) {
    pthread_mutex_lock(&lista_cpus->mx_lista);
    cpu* encontrado = lista_buscar(lista_cpus->lista, &socket, cpu_comparar_socket);
    pthread_mutex_unlock(&lista_cpus->mx_lista);
    return encontrado;
}


cpu* cpu_buscar_por_id(uint32_t pid) {
    pthread_mutex_lock(&lista_cpus->mx_lista);
    cpu* encontrado = lista_buscar(lista_cpus->lista, &pid, cpu_comparar_id);
    pthread_mutex_unlock(&lista_cpus->mx_lista);
    return encontrado;
}


void cpu_liberar(t_pcb* pcb){
cpu* cpu=cpu_buscar_por_id(pcb->id_cpu);
pthread_mutex_lock(&pcb->mutex_pcb);
pcb->id_cpu=1000;
pthread_mutex_unlock(&pcb->mutex_pcb);
cpu->disponible=true;
    
reintentar_procesos_en_cola_desalojos_fallidos();
sem_post(&sem_hay_cpu_disponible);
log_info(logger,"## (%d) - Libero cpu id: %d",pcb->pid,cpu->id_cpu);
}

cpu* cpu_obtener_libre() {
    pthread_mutex_lock(&lista_cpus->mx_lista);
    bool estado_buscado = true;
    cpu* cpu_libre = (cpu*)lista_buscar(lista_cpus->lista, &estado_buscado, cpu_esta_disponible);
    if(cpu_libre!=NULL){
        list_remove_element(lista_cpus->lista,cpu_libre);
        list_add(lista_cpus->lista,cpu_libre);
    }
    pthread_mutex_unlock(&lista_cpus->mx_lista);
    return cpu_libre;
}





void escuchar_devoluciones_cpu(void* arg){
    
    int socket_escucha = *(int*)arg;
    op_code code;

    while (1) {
        code = inspeccionar_operacion(socket_escucha);
        
        if (code == -1) {
            log_info(logger, "CPU desconectada");
            break;
        }
        

        switch (code) {
            case PETICION_IO: {
                msg_syscall_io msg_io;
                recibir_estructura(&msg_io, deserialize_msg_syscall_io, socket_escucha);
                pthread_mutex_lock(&mx_kernel);
                ejecutar_syscall_io(msg_io.pid,msg_io.pc,msg_io.modulo,msg_io.tiempo);
                pthread_mutex_unlock(&mx_kernel);
                free(msg_io.modulo);
                break;
            }

            case DUMP_MEMORIA: {
                msg_syscall_dump_memory msg_dump;
                recibir_estructura(&msg_dump, deserialize_msg_syscall_dump_memory, socket_escucha);
                pthread_mutex_lock(&mx_kernel);
                ejecutar_syscall_dump_memory(msg_dump.pid,msg_dump.pc);
                pthread_mutex_unlock(&mx_kernel);
                break;
                }
             
            

            case INICIALIZAR_PROCESO:
            msg_syscall_init_proc msg_init_proc;
            recibir_estructura(&msg_init_proc,deserialize_msg_syscall_init_proc,socket_escucha);
            pthread_mutex_lock(&mx_kernel);
            ejecutar_syscall_init_proc(msg_init_proc.pid, msg_init_proc.nombre_archivo,msg_init_proc.tamanio);
            pthread_mutex_unlock(&mx_kernel);
            free(msg_init_proc.nombre_archivo);
                break;

            case FINALIZAR_PROCESO:
                uint32_t time_stamp=clock_get_time_stamp();
                msg_syscall_exit msg_exit;
                recibir_estructura(&msg_exit,deserialize_msg_syscall_exit,socket_escucha);
                pthread_mutex_lock(&mx_kernel);
                t_pcb* pcb=tgp_buscar_pcb_por_pid(tabla_global_procesos,msg_exit.pid);
                pcb->pc=msg_exit.pc;
                uint64_t tiempo_ejecutado = clock_get_elapsed_time(time_stamp, pcb->time_stamp_inicio_ejecucion);
                pcb->metricas->tiempo_total_en_ejecucion += tiempo_ejecutado;
                pcb->tiempo_ejecucion_actual += tiempo_ejecutado;
                cpu_liberar(pcb);
                ejecutar_syscall_exit(msg_exit.pid,msg_exit.pc);
                pthread_mutex_unlock(&mx_kernel);
                break;

            case DEVOLUCION_PROCESO:
            msg_process proceso; 
            recibir_estructura(&proceso,deserialize_msg_process,socket_escucha);
            pthread_mutex_lock(&mx_kernel);
            ejecutar_syscall_actualizar_pcb(proceso.PID,proceso.PC);  
            pthread_mutex_unlock(&mx_kernel);
            break;

            default:
                log_warning(logger, "Código de operación desconocido: %d", code);
                break;
        }
    }
}





bool comparar_id_cpu(void* parametro1,void* parametro2){
     cpu* nuevo_cpu = (cpu*) parametro1; 
     uint32_t* id = (uint8_t*) parametro2; 
     return nuevo_cpu->id_cpu==*id;
}


void agregar_cpu(uint32_t id_cpu, int socket, int type) {
    pthread_mutex_lock(&lista_cpus->mx_lista);
    cpu* nuevo_cpu = lista_buscar(lista_cpus->lista, &id_cpu, comparar_id_cpu);

    if (nuevo_cpu == NULL) {
        nuevo_cpu = malloc(sizeof(cpu));
        nuevo_cpu->disponible = true;
        nuevo_cpu->id_cpu = id_cpu;
        if (type == 0) {
            nuevo_cpu->socket_dispath = socket;
        } else if (type == 1) {
            nuevo_cpu->socket_interrupt = socket;
        }
        list_add(lista_cpus->lista, nuevo_cpu);
    } else {
        if (type == 0) {
            nuevo_cpu->socket_dispath = socket;
        } else if (type == 1) {
            nuevo_cpu->socket_interrupt = socket;
        }
    }

    pthread_mutex_unlock(&lista_cpus->mx_lista);

    if (type == 0) {
        log_info(logger, "Cpu disponible id: %d", nuevo_cpu->id_cpu);
        sem_post(&sem_hay_cpu_disponible);
    }
}







void *escuchar_cnxs_cpu_dispatch()
{   
    
    
    int  socket_nvas_cxns = iniciar_servidor(k_config->puerto_esc_dispatch);
    
    log_info(logger, "Servidor Dispatch/Kernel escuchando");

    while (1)
    {  
        int* socket_cliente=malloc(sizeof(int));
        *socket_cliente = accept(socket_nvas_cxns, NULL, NULL);
        log_info(logger, "Se conecto un cliente!");

        handshake_cpu_kernel hsk;
        op_code code = recibir_estructura(&hsk, deserialize_handshake_cpu_kernel, *socket_cliente);

        if (code == HANDSHAKE)
        {   
            log_info(logger, "NUEVO CPU DISPATCH");
            agregar_cpu(hsk.id_cpu,*socket_cliente,0);   
            response res;
            res.msj = "CPU-DISPATCH agregado con exito";
            res.status = OK;
            enviar_estructura(&res, HANDSHAKE, serializar_response, *socket_cliente);
            pthread_t hilo_escucha_devoluciones_cpu;
            pthread_create(&hilo_escucha_devoluciones_cpu, NULL,escuchar_devoluciones_cpu,socket_cliente);
            // este hilo se abre  PARA ESCUCHAR EN EL SOCKET CREADO  (socket_cliente)EN BUCLE LAS RESPUESTAS DE LAS INTERRUPCIONES (LA DEVOLUCION DE LOS PID + PC + motivo)
            // Y ENCOLARLOS EN UNA COLA GLOBAL (LAS RESPUESTAS DE TODOS LOS CPU VAN A LA MISMA COLA) DE RESPUESTAS PARA IR ATENDIENDOLAS EN ORDEN
        }
    }
}

// comentarios
// ctrl k +  ctrl c para comentarios en linux - vsc

void *escuchar_cnxs_cpu_interrupt()
{
    

    int socket_nvas_cxns = iniciar_servidor (k_config->puerto_esc_interrupt);
    log_info(logger, "Servidor Interrupt/Kernel escuchando");

    while (1)
    {
        int* socket_cliente=malloc(sizeof(int));
        
       *socket_cliente = accept(socket_nvas_cxns, NULL, NULL);
        log_info(logger, "Se conecto un cliente!");

        handshake_cpu_kernel hsk;
        op_code code = recibir_estructura(&hsk, deserialize_handshake_cpu_kernel, *socket_cliente);
        if (code == HANDSHAKE)
        {
            log_info(logger, "NUEVO CPU INTERRUPT");
            agregar_cpu(hsk.id_cpu,*socket_cliente,1);
            response res;
            res.msj = "CPU-INTERRUPT agregado con exito";
            res.status = OK;
            enviar_estructura(&res, HANDSHAKE, serializar_response, *socket_cliente);
        }
    }
}

uint32_t inicializar_proceso(char * archivo_pseudo, uint32_t tamanio_proceso) {
    t_proceso *proceso = crear_proceso(archivo_pseudo, tamanio_proceso);
    tgp_agregar_pcb(tabla_global_procesos,proceso->un_pcb);
    proceso->un_pcb->metricas->timestamp_inicio_new=clock_get_time_stamp();
    agregar_proceso_cola_new (proceso);
    return proceso->un_pcb->pid;
}


int32_t handshake_kernel_memoria (int fd_conexion, op_code_kernel codigo_op) {
    size_t bytes;
    op_code_kernel resultado_handshake; 
    
    bytes = send (fd_conexion, &codigo_op, sizeof(int), 0 );
    bytes = recv (fd_conexion, &resultado_handshake, sizeof(int), 0);

    if (resultado_handshake == NO_OK_HANDSHAKE) {
        close(fd_conexion); 
        return -1;
    } 

    return 0; 

}   

int cargar_hilos_planificador (pthread_t* hilo, t_planificador* planificador) {
 if (pthread_create(hilo, NULL, planificador->rutina, NULL) != 0) {
        perror("Error al crear hilo");
        return EXIT_FAILURE;
    }
    return 0; //caso exito
}


void actualizar_metricas(t_pcb* pcb,estado_proceso nuevo_estado){
    uint64_t timestamp=clock_get_time_stamp();
    uint64_t tiempo_ejecutado=clock_get_elapsed_time(timestamp,pcb->time_stamp_inicio_ejecucion);
    switch (nuevo_estado)
    {
    case BLOCKED:
    pcb->metricas->counter_blocked++;
        pcb->metricas->timestamp_inicio_blocked=timestamp;
        pcb->tiempo_ejecucion_actual+=tiempo_ejecutado;
        pcb->metricas->tiempo_total_en_ejecucion+=tiempo_ejecutado;
        pcb->metricas->tiempo_ultima_ejecucion=tiempo_ejecutado;
        break;
    case READY:
         pcb->metricas->counter_ready++;
        pcb->metricas->timestamp_inicio_ready=timestamp;
        if(pcb->estado==SUSP_READY){
            pcb->metricas->tiempo_total_sr+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_sr);
            pcb->metricas->tiempo_total_suspendido+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_sr);
        }
        else if(pcb->estado==BLOCKED){
            pcb->metricas->tiempo_total_bloqueado+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_blocked);
        }
        else if(pcb->estado==EXECUTE){
            pcb->tiempo_ejecucion_actual+=tiempo_ejecutado;
            pcb->metricas->tiempo_total_en_ejecucion+=tiempo_ejecutado;

        }
        break;
        
    case SUSP_BLOCKED:
        pcb->metricas->counter_sb++;
        pcb->metricas->timestamp_inicio_sb=timestamp;
        pcb->metricas->tiempo_total_bloqueado+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_blocked);
        break;
    case SUSP_READY:
    pcb->metricas->counter_sr++;
        pcb->metricas->timestamp_inicio_sr=timestamp;
        pcb->metricas->tiempo_total_sb+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_sb);
        pcb->metricas->tiempo_total_suspendido+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_sb);
        break;
    case EXECUTE:
    pcb->metricas->counter_execute++;
        pcb->metricas->tiempo_total_ready+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_ready);
        pcb->time_stamp_inicio_ejecucion=timestamp;
        break;
    case FINISH:
        if(pcb->estado==EXECUTE){
            pcb->metricas->tiempo_total_en_ejecucion+=tiempo_ejecutado;
        }
       else if(pcb->estado==BLOCKED  ){
         pcb->metricas->tiempo_total_bloqueado+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_blocked);

        }
        else if(pcb->estado==SUSP_BLOCKED){
         pcb->metricas->tiempo_total_sb+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_sb);
         pcb->metricas->tiempo_total_bloqueado+=clock_get_elapsed_time(timestamp,pcb->metricas->timestamp_inicio_sb);
        }
        
        break;
   
    }
}


void pcb_cambiar_estado(t_pcb* pcb,estado_proceso nuevo_estado){
    pthread_mutex_lock(&pcb->mutex_pcb);
     char* char_estado_anterior=cast_estado_proceso(pcb->estado);
     char* char_nuevo_estado=cast_estado_proceso(nuevo_estado);
     actualizar_metricas(pcb,nuevo_estado);
     log_info(logger, "## (%d) - Pasa del estado %s al estado %s",pcb->pid,char_estado_anterior,char_nuevo_estado);
     pcb->estado=nuevo_estado;
    pthread_mutex_unlock(&pcb->mutex_pcb);
    if(nuevo_estado==BLOCKED){
        lanzar_timmer_suspension(pcb);
    }
}

void pcb_time_stamp(t_pcb* pcb, uint64_t time_stamp){
pcb->time_stamp_inicio_ejecucion=clock_get_time_stamp();
}




void pcb_recalcular_rafaga(t_pcb* pcb) {
    double alfa = k_config->alfa;
    double nueva_rafaga_estimada = alfa*pcb->metricas->tiempo_ultima_ejecucion+(1 - alfa) * pcb->rafaga_estimada;
    pthread_mutex_lock(&pcb->mutex_pcb);
    pcb->rafaga_estimada = (uint32_t) round(nueva_rafaga_estimada);
    pcb->tiempo_ejecucion_actual = 0;
    log_info(logger,"## (%d) - Nueva rafaga estimada: %d",pcb->pid,pcb->rafaga_estimada);
    pthread_mutex_unlock(&pcb->mutex_pcb);
}

void encolar_desalojo_fallido(t_pcb* pcb){
log_info(logger,"# (%d) A cola desalojos fallidos",pcb->pid);
pthread_mutex_lock(&cola_desalojos_fallidos->mx_cola);
queue_push(cola_desalojos_fallidos->cola,pcb);
pthread_mutex_unlock(&cola_desalojos_fallidos->mx_cola);
}


void reintentar_procesos_en_cola_desalojos_fallidos(){
    pthread_mutex_lock(&cola_desalojos_fallidos->mx_cola);

    while (!queue_is_empty(cola_desalojos_fallidos->cola)) {
        t_pcb* extraido = (t_pcb*)queue_pop(cola_desalojos_fallidos->cola);
        agregar_pcb_cola_ready(extraido); 
    }

    pthread_mutex_unlock(&cola_desalojos_fallidos->mx_cola);
}




