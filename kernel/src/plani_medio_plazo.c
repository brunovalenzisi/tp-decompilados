#include "../include/plani_medio_plazo.h"
#include "../include/syscalls.h"
#include <poll.h>


t_io* io_crear(char* nombre){
    t_io* nuevo_io=malloc(sizeof(t_io));
    nuevo_io->nombre_io=strdup(nombre);
    nuevo_io->cantidad_instancias=0;
    nuevo_io->instancias=malloc(sizeof(t_lista));
    nuevo_io->instancias->lista=list_create();
    pthread_mutex_init(&nuevo_io->instancias->mx_lista,NULL);
    nuevo_io->cola_procesos=malloc(sizeof(t_cola));
    nuevo_io->cola_procesos->cola=queue_create();
    pthread_mutex_init(&nuevo_io->cola_procesos->mx_cola,NULL);
    sem_init(&nuevo_io->signal_hay_procesos_en_cola,0,0);
    sem_init(&nuevo_io->signal_hay_io_libre,0,0);
    return nuevo_io;
}

t_instancia_io* io_crear_instancia(t_io* io_padre,int* socket) {
    t_instancia_io* nueva_instancia = malloc(sizeof(t_instancia_io));
    nueva_instancia->socket = socket;
    nueva_instancia->pcb_running=NULL;    
    nueva_instancia->is_running = false;
    nueva_instancia->io_padre=io_padre;
    pthread_mutex_init(&nueva_instancia->mx_instancia, NULL);
    sem_init(&nueva_instancia->signal_ejecutar_io,0,0);
    return nueva_instancia;
}

void io_agregar_instancia(t_io* io, t_instancia_io* instancia){
    pthread_mutex_lock(&io->instancias->mx_lista);
    list_add(io->instancias->lista, instancia);
    pthread_mutex_unlock(&io->instancias->mx_lista);
    pthread_mutex_lock(&io->mx_instancias);
    io->cantidad_instancias++;
    pthread_mutex_unlock(&io->mx_instancias);
    sem_post(&io->signal_hay_io_libre);
}

t_entrada_cola_io* io_crear_entrada(t_pcb* pcb,uint32_t tiempo){
t_entrada_cola_io* nueva_entrada=malloc(sizeof(t_entrada_cola_io));
nueva_entrada->pcb=pcb;
nueva_entrada->tiempo=tiempo;
return nueva_entrada;
}

void io_eliminar_entrada(t_entrada_cola_io* entrada){
free(entrada);
}




void io_eliminar_instancia(t_io* io,t_instancia_io* instancia){
    log_info(logger,"Instancia de %s desconectada",io->nombre_io);
    pthread_mutex_lock(&io->instancias->mx_lista);
    list_remove_element(io->instancias->lista,instancia);
    pthread_mutex_unlock(&io->instancias->mx_lista);
  
    if (io->cantidad_instancias > 0){
    io->cantidad_instancias--;
    }
   
    close(*instancia->socket);
    free(instancia->socket);
    sem_destroy(&instancia->signal_ejecutar_io);
    pthread_mutex_destroy(&instancia->mx_instancia); 
    free(instancia);
    if(io->cantidad_instancias==0){
        io_eliminar(io);
    }
}

void io_eliminar(t_io* io) {
    if (!io) return;
    pthread_mutex_lock(&diccionario_io->mx_dic);
    dictionary_remove(diccionario_io->dic,io->nombre_io);
    pthread_mutex_unlock(&diccionario_io->mx_dic);
    if (io->cola_procesos) {
        while (!queue_is_empty(io->cola_procesos->cola)) {
            t_entrada_cola_io* entrada = queue_pop(io->cola_procesos->cola);
            free(entrada);
        }
        queue_destroy(io->cola_procesos->cola);
        pthread_mutex_destroy(&io->cola_procesos->mx_cola);
        free(io->cola_procesos);
    }

    if (io->instancias) {
        while (!list_is_empty(io->instancias->lista)) {
            t_instancia_io* instancia = list_get(io->instancias->lista, 0);
            io_eliminar_instancia(io, instancia);  
        }
        list_destroy(io->instancias->lista);
        pthread_mutex_destroy(&io->instancias->mx_lista);
        free(io->instancias);
    }

    pthread_mutex_destroy(&io->mx_instancias);
    sem_destroy(&io->signal_hay_io_libre);
    sem_destroy(&io->signal_hay_procesos_en_cola);
    free(io->nombre_io);
    free(io);
}



int io_queue_size(t_io* io){
    int size=0;
    pthread_mutex_lock(&io->cola_procesos->mx_cola);
    size=queue_size(io->cola_procesos->cola);
    pthread_mutex_unlock(&io->cola_procesos->mx_cola);
    return size;
}

bool esta_libre(void* elemento) {
    t_instancia_io* instancia = (t_instancia_io*)elemento;
    return instancia->is_running == false;
}


t_instancia_io* io_obtener_instancia(t_io* io) {
    t_instancia_io* instancia = NULL;
    pthread_mutex_lock(&io->mx_instancias);
    if(io->cantidad_instancias > 0) {
        pthread_mutex_lock(&io->instancias->mx_lista);
        instancia = list_find(io->instancias->lista, esta_libre);
        if(instancia!=NULL){
            list_remove_element(io->instancias->lista,instancia);
            list_add(io->instancias->lista,instancia);
        }
        pthread_mutex_unlock(&io->instancias->mx_lista);
    }
    pthread_mutex_unlock(&io->mx_instancias);
    if(instancia!=NULL){

        pthread_mutex_lock(&instancia->mx_instancia);
        instancia->is_running=true;
        pthread_mutex_unlock(&instancia->mx_instancia);
    }
    return instancia;
}



void pcb_suspender_proceso(t_pcb* pcb){

        pcb_cambiar_estado(pcb,SUSP_BLOCKED);
        bus_enviar_msg_suspender_proceso(pcb->pid);
         pthread_mutex_lock(&mx_check_memoria);
         memoria_disponible=true;
        pthread_mutex_unlock(&mx_check_memoria);
        pthread_cond_broadcast(&signal_memoria_liberada);
}

void* rutina_hilo_timmer_suspension(void* arg){
     t_pcb* pcb = (t_pcb*) arg;
     uint64_t snapshot=pcb->blocked_counter;
    usleep(k_config->tiempo_susp * 1000);
    
    if(pcb->estado==BLOCKED && pcb->blocked_counter==snapshot){
        pcb_suspender_proceso(pcb);
       
    }
    return NULL;
}



 void lanzar_timmer_suspension(t_pcb* pcb){
    pthread_t hilo_timmer;
     pthread_create(&hilo_timmer, NULL,rutina_hilo_timmer_suspension,pcb);
     pthread_detach(hilo_timmer);
 }




 

void io_encolar_proceso(t_pcb* pcb, char* modulo, uint32_t tiempo) {
    pthread_mutex_lock(&diccionario_io->mx_dic);
    t_io* io = dictionary_get(diccionario_io->dic, modulo);
    pthread_mutex_unlock(&diccionario_io->mx_dic);
  


    if (io!=NULL && io->instancias>0) {
        t_entrada_cola_io* nueva_entrada=io_crear_entrada(pcb,tiempo);
               free(pcb->id_io);
               pcb->id_io=strdup(modulo);
               pthread_mutex_lock(&io->cola_procesos->mx_cola);
               queue_push(io->cola_procesos->cola,nueva_entrada);
               pthread_mutex_unlock(&io->cola_procesos->mx_cola);
               sem_post(&io->signal_hay_procesos_en_cola);
        }
    
    else{      
        log_info(logger,"#(%d) El dispositivo io solicitado no existe",pcb->pid);
        ejecutar_syscall_exit(pcb->pid,pcb->pc);                                 //el diccionario no tiene el io=>se termina el proceso

    }
}

void io_reencolar_proceso(t_io* io,t_entrada_cola_io* entrada){
    pthread_mutex_lock(&io->cola_procesos->mx_cola);
    queue_push_front(io->cola_procesos->cola,entrada);
    pthread_mutex_unlock(&io->cola_procesos->mx_cola);
    sem_post(&io->signal_hay_procesos_en_cola);
}

t_entrada_cola_io* io_desencolar_proceso(t_io* io){
    t_entrada_cola_io* entrada=NULL;
pthread_mutex_lock(&io->cola_procesos->mx_cola);
if(queue_size(io->cola_procesos->cola)>0){
    entrada=queue_pop(io->cola_procesos->cola);
}
pthread_mutex_unlock(&io->cola_procesos->mx_cola);
return entrada;
}



/*recibo conexiones de clientes io y los agrego a una lista */
void *servidor_io () {

    int  socket_nvas_cxns = iniciar_servidor(k_config->puerto_esc_io);
    
    log_info(logger, "Servidor IO escuchando");
    while (1) {
        int* socket_cliente=malloc(sizeof(int));
        *socket_cliente = accept(socket_nvas_cxns, NULL, NULL);
        handshake_io(socket_cliente);

}
}


void *handshake_io (int* socket_cliente) {

    response res;
    op_code code =  recibir_estructura(&res, deserialize_response, *socket_cliente);
    switch (code)
    {
        case MODULO_IO:
            char* nombre_io=res.msj;
            
            pthread_mutex_lock(&diccionario_io->mx_dic);
            if(dictionary_has_key(diccionario_io->dic,nombre_io)){
                pthread_t hilo_manejar_instancia;
                t_io* io_existente=dictionary_get(diccionario_io->dic,nombre_io);
                t_instancia_io* nueva_instancia=io_crear_instancia(io_existente,socket_cliente);
                io_agregar_instancia(io_existente,nueva_instancia);
                pthread_create(&hilo_manejar_instancia, NULL,manejar_instancia_io,nueva_instancia);
                pthread_detach(hilo_manejar_instancia);
            }
            else{
            pthread_t hilo_manejar_io;
            pthread_t hilo_manejar_instancia;
            t_io* nuevo_io= io_crear(nombre_io);
            t_instancia_io* nueva_instancia=io_crear_instancia(nuevo_io,socket_cliente);
            io_agregar_instancia(nuevo_io,nueva_instancia);
            dictionary_put(diccionario_io->dic,nombre_io,nuevo_io);
            pthread_create(&hilo_manejar_io, NULL,manejar_io,nuevo_io);
            pthread_create(&hilo_manejar_instancia, NULL,manejar_instancia_io,nueva_instancia);
            pthread_detach(hilo_manejar_instancia);
            pthread_detach(hilo_manejar_io);
            }
            pthread_mutex_unlock(&diccionario_io->mx_dic);
            enviar_estructura(&res,MODULO_IO,serializar_response,*socket_cliente);
            log_info(logger,"Nuevo dispositivo io conectado: %s",res.msj);
            break;
    }    
            free(res.msj);
    return NULL;
}

void agregar_pcb_cola_susp_ready(void *pcb,bool in_head) {
    pthread_mutex_lock(&cola_susp_ready->mx_cola);
    if(in_head){
        list_add_in_index(cola_susp_ready->cola->elements, 0, pcb);
    }
    else{
    queue_push(cola_susp_ready->cola, (void*) pcb);
    }
    pthread_mutex_unlock(&cola_susp_ready->mx_cola);
    sem_post(&sem_activar_rutina_lp);
    
}


void terminar_procesos_asociados(t_io* io){

  t_pcb* pcb= tgp_buscar_pcb_por_io(tabla_global_procesos,io->nombre_io);
    while(pcb!=NULL){
        ejecutar_syscall_exit(pcb->pid,pcb->pc);
        pcb=tgp_buscar_pcb_por_io(tabla_global_procesos,io->nombre_io);
    }
}

void io_liberar_instancia(t_instancia_io* instancia){

    pthread_mutex_lock(&instancia->mx_instancia);
        instancia->is_running=false;
        instancia->pcb_running=NULL;
        pthread_mutex_unlock(&instancia->mx_instancia);
        sem_post(&instancia->io_padre->signal_hay_io_libre);
}



/*mostrar_estado_io(t_io* io){
    pthread_mutex_lock(&io->mx_instancias);
    pthread_mutex_lock(&io->instancias->mx_lista);
    t_list_iterator* iterator= list_iterator_create(io->instancias->lista);
    while(list_iterator_has_next(iterator)){
        t_instancia_io* instancia=list_iterator_next(iterator);
        log_info(logger,"estado instancia: %d = %d",*instancia->socket,instancia->is_running);
    }
        list_iterator_destroy(iterator);
    pthread_mutex_unlock(&io->instancias->mx_lista);
    pthread_mutex_unlock(&io->mx_instancias);
}*/




void manejar_io(void* arg){
    t_io* io = (t_io*)arg;
    log_info(logger,"Manejando nuevo io: %s",io->nombre_io);

    
    while(1){
        sem_wait(&io->signal_hay_procesos_en_cola);
        sem_wait(&io->signal_hay_io_libre);
        //mostrar_estado_io(io);
        t_instancia_io* instancia= io_obtener_instancia(io);
        sem_post(&instancia->signal_ejecutar_io);
    }
}

bool coneccion_activa(int socket) {
    struct pollfd pfd = {
        .fd = socket,
        .events = POLLIN
    };

    int resultado = poll(&pfd, 1, 0); // timeout 0 → no bloqueante

    if (resultado < 0) {
        // Error en poll: algo anda mal con el socket
        return false;
    }

    if (resultado == 0) {
        // No hay datos disponibles, pero la conexión sigue viva
        return true;
    }

    // Hay algo para leer (o se cerró la conexión)
    char buffer;
    int bytes = recv(socket, &buffer, 1, MSG_PEEK);

    if (bytes == 0) {
        // Desconexión limpia
        return false;
    }

    if (bytes < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // No hay datos ahora, pero el socket sigue vivo
            return true;
        } else {
            // Otro error → conexión caída
            return false;
        }
    }

    // Hay datos y el socket sigue activo
    return true;
}


void manejar_instancia_io(void* arg){
    t_instancia_io* instancia = (t_instancia_io*)arg;
    log_info(logger,"Manejando nueva instancia de %s, socket: %d",instancia->io_padre->nombre_io,*instancia->socket);
    
    while(1){
          if(coneccion_activa(*instancia->socket)){
        sem_wait(&instancia->signal_ejecutar_io);
        t_entrada_cola_io* entrada= io_desencolar_proceso(instancia->io_padre);
        bus_enviar_proceso_a_io(entrada->pcb->pid,entrada->tiempo,*instancia->socket);
        log_info(logger,"la pcb esta asociada a: %s",entrada->pcb->id_io);
        response res;
        op_code code=recibir_estructura(&res,deserialize_response,*instancia->socket);
        if(code==FIN_IO){
            if(entrada->pcb->estado==SUSP_BLOCKED){
            pcb_cambiar_estado(entrada->pcb,SUSP_READY);
            agregar_pcb_cola_susp_ready(entrada->pcb,false);
        }
        else{
            pcb_cambiar_estado(entrada->pcb,READY);
            agregar_pcb_cola_ready(entrada->pcb);
        }
            log_info(logger,"## (%d) - IO realizada con exito en: %s",entrada->pcb->pid,instancia->io_padre->nombre_io);
            free(entrada->pcb->id_io);
            entrada->pcb->id_io=NULL;
            io_liberar_instancia(instancia);
            io_eliminar_entrada(entrada);
            free(res.msj);
        }
        else{
           io_reencolar_proceso(instancia->io_padre,entrada);
        }
        }
        else{
            pthread_mutex_lock(&instancia->io_padre->mx_instancias);
            if(instancia->io_padre->cantidad_instancias<=1){ //no quedan instancias disponibles
                terminar_procesos_asociados(instancia->io_padre);
           }
           pthread_mutex_unlock(&instancia->io_padre->mx_instancias);
           io_eliminar_instancia(instancia->io_padre,instancia);
           break;
        }
    }
}


