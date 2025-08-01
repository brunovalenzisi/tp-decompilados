#include "gutils.h"



void saludar(char* quien) {
    printf("Hola desde %s!!\n", quien);
}

int iniciar_servidor(char* puerto) {
    int socket_servidor;
    int err;

    struct addrinfo hints, *servinfo, *p;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    err = getaddrinfo(NULL, puerto, &hints, &servinfo);

    // Creamos el socket de escucha del servidor
    socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    if(socket_servidor==-1){saludar("error");}
    err = setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int));
    err = bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
    err = listen(socket_servidor, SOMAXCONN);

    freeaddrinfo(servinfo);

    return socket_servidor;
}

int iniciar_cliente(char* ip, char* puerto) {
    struct addrinfo hints;
    struct addrinfo* server_info;
    int err;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    getaddrinfo(ip, puerto, &hints, &server_info);

    int socket_cliente = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    err = connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);

    freeaddrinfo(server_info);

    return socket_cliente;
}

// esta funcion reemplaza a list_find de las commons que esta mas definida y no sirve para pasarle parametros de busqueda
void* lista_buscar(t_list* lista, void* dato, bool (*comparador)(void*, void*)) {  
    t_list_iterator* iterador = list_iterator_create(lista);
    void* resultado = NULL;

    while(list_iterator_has_next(iterador)) {
        void* actual = list_iterator_next(iterador);
        if(comparador(actual, dato)) {
            resultado = actual;
            break;
        }
    }

    list_iterator_destroy(iterador);
    return resultado;
}


int esperar_cliente(int socket_servidor)
{
	// Aceptamos un nuevo cliente
	int socket_cliente = accept(socket_servidor, NULL, NULL);
	return socket_cliente;
}



//----------------------------------------------------------------- funciones para castear enums -------------------------------------------------------------------

t_log_level cast_log_level(char* nivel) {
    if (strcmp(nivel, "TRACE") == 0) return LOG_LEVEL_TRACE;
    if (strcmp(nivel, "DEBUG") == 0) return LOG_LEVEL_DEBUG;
    if (strcmp(nivel, "INFO") == 0) return LOG_LEVEL_INFO;
    if (strcmp(nivel, "WARNING") == 0) return LOG_LEVEL_WARNING;
    if (strcmp(nivel, "ERROR") == 0) return LOG_LEVEL_ERROR;

    return LOG_LEVEL_INFO;
}

char* castear_interruption_code(interruption_code ic) {
    switch (ic) {
        case 0: return "IO";
        case 1: return "Quantum";
        case 2: return "Switch_process";
        case 3: return "Kill_process";
        default: return "Interrupcion";
    }
}





//----------------------------------------------------------------------------------------------------------------------------------------------

void crear_buffer(t_paquete* paquete) {
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = 0;
    paquete->buffer->stream = NULL;
}





t_paquete* crear_paquete(op_code op_code) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = op_code;
    crear_buffer(paquete);
    return paquete;
}


void agregar_a_paquete(t_paquete* paquete, void* valor, uint32_t tamanio) {
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(uint32_t));

    memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(uint32_t), valor, tamanio);

    paquete->buffer->size += tamanio + sizeof(uint32_t);
}


void* serializar_paquete(t_paquete* paquete, int* tamanio) {
    uint32_t tamanioTotal = paquete->buffer->size + 2 * sizeof(uint32_t);
    *tamanio = tamanioTotal;

    void* paqueteSerializado = malloc(tamanioTotal);
    memset(paqueteSerializado,0,tamanioTotal);
    int desplazamiento = 0;

    memcpy(paqueteSerializado + desplazamiento, &(paquete->codigo_operacion), sizeof(paquete->codigo_operacion));
    desplazamiento += sizeof(paquete->codigo_operacion);

    memcpy(paqueteSerializado + desplazamiento, &paquete->buffer->size, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(paqueteSerializado + desplazamiento, paquete->buffer->stream, paquete->buffer->size);

    return paqueteSerializado;
}



int recibir_operacion(int socket_cliente) {
    op_code op_code;

    if (recv(socket_cliente, &op_code, sizeof(op_code), MSG_WAITALL) > 0)
        return op_code;
    else {
        close(socket_cliente);
        return -1;
    }
}

int inspeccionar_operacion(int socket_cliente) {
    op_code op_code;

    if (recv(socket_cliente, &op_code, sizeof(op_code), MSG_PEEK) > 0)
        return op_code;
    else {
        close(socket_cliente);
        return -1;
    }
}

           



void* recibir_buffer(uint32_t* size, int socket_cliente) {
    void* buffer;

    recv(socket_cliente, size, sizeof(uint32_t), MSG_WAITALL);
    buffer = malloc(*size);
    memset(buffer,0,*size);
    recv(socket_cliente, buffer, *size, MSG_WAITALL);

    return buffer;
}

//----------------------------------------------------------------- funciones de serialización -------------------------------------------------------------------

// void serializar_response(void* res, t_paquete* paquete) {
    
//     agregar_a_paquete(paquete, &res->status, sizeof(res->status));
//     agregar_a_paquete(paquete, res->msj, strlen(res->msj) + 1);
// }

void serializar_response(void *resp, t_paquete * paquete ){
    response* res = (response *) resp; 

    agregar_a_paquete(paquete, &res->status, sizeof(res->status));
    agregar_a_paquete(paquete, res->msj, strlen(res->msj) + 1);
}


void serializar_msg_buffer(void *resp, t_paquete * paquete ){
    msg_buffer* res = (msg_buffer *) resp; 

    agregar_a_paquete(paquete, &res->status, sizeof(res->status));
    agregar_a_paquete(paquete, &res->tamanio, sizeof(res->tamanio));
    agregar_a_paquete(paquete, res->buffer, res->tamanio);
}





void serializar_handshake_cpu_kernel(handshake_cpu_kernel* hsk, t_paquete* paquete) {
    agregar_a_paquete(paquete, &hsk->id_cpu, sizeof(hsk->id_cpu));
    agregar_a_paquete(paquete, &hsk->module, sizeof(hsk->module));
}

void serializar_msg_process(msg_process* msg, t_paquete* paquete) {
    agregar_a_paquete(paquete, &msg->PC, sizeof(msg->PC));
    agregar_a_paquete(paquete, &msg->PID, sizeof(msg->PID));
}

void serializar_interruption(interruption* interrupcion, t_paquete* paquete) {
    agregar_a_paquete(paquete, &interrupcion->code, sizeof(interrupcion->code));
}


//-------------------------------------------------------------------FUNCIONES DE DESCERIALIZACION----------------------------------------------------------------


void deserialize_response(void* buffer, response* res) {
    uint32_t desplazamiento = 0;
    uint32_t tamanio;

    // Leer tamaño y status
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&res->status, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    // Leer tamaño y mensaje
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    res->msj = malloc(tamanio); 
    memset(res->msj,0,tamanio); 
    memcpy(res->msj, buffer + desplazamiento, tamanio);
}


void deserialize_msg_buffer(void* buffer, msg_buffer* res) {
    uint32_t desplazamiento = 0;
    uint32_t tamanio;

    // Leer tamaño y status
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&res->status, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&res->tamanio, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    res->buffer = malloc(tamanio); 
    memset(res->buffer,0,tamanio); 
    memcpy(res->buffer, buffer + desplazamiento, tamanio);
}


void deserialize_handshake_cpu_kernel (void *buffer, void *hsk) {
    
    handshake_cpu_kernel* handshake = (handshake_cpu_kernel*) hsk;    
    uint32_t desplazamiento = 0;
    uint32_t tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&handshake->id_cpu, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&handshake->module, buffer + desplazamiento, tamanio);
    
    }

void deserialize_interruption(void* buffer, interruption* interrupcion) {
    uint32_t desplazamiento = 0;
    uint32_t tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&interrupcion->code, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;
}


void deserialize_msg_process(void* buffer,msg_process* msg){
  
    uint32_t desplazamiento = 0;
    uint32_t tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->PC, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->PID, buffer + desplazamiento, tamanio);


}





//----------------------------------------------------------------------------------------------------------------------------------------------------------------

int enviar_estructura(void* estructura, op_code code, serializador_t serializador, int socket) {
    t_paquete* paquete = crear_paquete(code);
    int enviados;
    int tamanio_paquete;
    serializador(estructura, paquete);  // puntero a la funcion de serializacion
    void* buffer = serializar_paquete(paquete, &tamanio_paquete);
    enviados = send(socket, buffer, tamanio_paquete, 0);
    


    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
    free(buffer);

    return enviados;
}

op_code recibir_estructura(void* estructura, deserializador_t deserializador, int socket) {
    op_code code = recibir_operacion(socket);
    uint32_t size;
    void* buffer = recibir_buffer(&size, socket);

    deserializador(buffer, estructura);
    free(buffer);

    return code;
}





int aceptar_cliente(int socket_servidor) {
    int cliente_fd = accept(socket_servidor, NULL,NULL);

    if (cliente_fd == -1) {
        perror("Error al aceptar cliente");
    }

    return cliente_fd;
}



//-----------------Lectura de memoria-----------------------


/*
void serializar_msg_leer_mem(void* estructura, t_paquete* paquete) {
    msg_leer_mem* msg = (msg_leer_mem*)estructura;
    crear_buffer(paquete);
    agregar_a_paquete(paquete, &(msg->pid), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(msg->direccion_fisica), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(msg->tamanio), sizeof(uint32_t));
}


void deserializar_msg_leer_mem(void* buffer, void* estructura) {
    msg_leer_mem* msg = (msg_leer_mem*)estructura;

    int offset = 0;
    uint32_t tamanio;

    memcpy(&tamanio, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&(msg->pid), buffer + offset, tamanio);
    offset += tamanio;

    memcpy(&tamanio, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&(msg->direccion_fisica), buffer + offset, tamanio);
    offset += tamanio;

    memcpy(&tamanio, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&(msg->tamanio), buffer + offset, tamanio);
}*/

void serializar_msg_leer_mem(void* estructura, t_paquete* paquete) {
    msg_leer_mem* msg = (msg_leer_mem*)estructura;
    crear_buffer(paquete);
    // 1) PID
    agregar_a_paquete(paquete, &msg->pid,             sizeof(msg->pid));
    // 2) Dirección física
    agregar_a_paquete(paquete, &msg->direccion_fisica, sizeof(msg->direccion_fisica));
    // 3) Tamaño
    agregar_a_paquete(paquete, &msg->tamanio,         sizeof(msg->tamanio));
}

void deserializar_msg_leer_mem(void* buffer, void* estructura) {
    msg_leer_mem* msg = (msg_leer_mem*)estructura;
    uint32_t offset = 0;
    uint32_t campo_tam;

    // PID
    memcpy(&campo_tam, (char*)buffer + offset, sizeof(campo_tam));
    offset += sizeof(campo_tam);
    memcpy(&msg->pid, (char*)buffer + offset, campo_tam);
    offset += campo_tam;

    // Dirección física
    memcpy(&campo_tam, (char*)buffer + offset, sizeof(campo_tam));
    offset += sizeof(campo_tam);
    memcpy(&msg->direccion_fisica, (char*)buffer + offset, campo_tam);
    offset += campo_tam;

    // Tamaño
    memcpy(&campo_tam, (char*)buffer + offset, sizeof(campo_tam));
    offset += sizeof(campo_tam);
    memcpy(&msg->tamanio, (char*)buffer + offset, campo_tam);
}



void serializar_msg_syscall_io(void* estructura, t_paquete* paquete){

    msg_syscall_io* msg = (msg_syscall_io*)estructura;
    crear_buffer(paquete);
    agregar_a_paquete(paquete, &(msg->pid), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(msg->pc), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(msg->tiempo), sizeof(uint32_t));
    agregar_a_paquete(paquete, msg->modulo, strlen(msg->modulo) + 1);

}
void deserialize_msg_syscall_io(void *buffer, void *estructura){
     msg_syscall_io* msg = (msg_syscall_io*) estructura;    
    uint32_t desplazamiento = 0;
    uint32_t tamanio;
    
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;
    
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pc, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;
    
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->tiempo, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;


    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    msg->modulo = malloc(tamanio);  
    memcpy(msg->modulo, buffer + desplazamiento, tamanio);



}


void serializar_msg_syscall_init_proc(void* estructura, t_paquete* paquete){

    msg_syscall_init_proc* msg = (msg_syscall_init_proc*)estructura;
    crear_buffer(paquete);
    agregar_a_paquete(paquete, &(msg->pid), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(msg->pc), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(msg->tamanio), sizeof(uint32_t));
    agregar_a_paquete(paquete, msg->nombre_archivo, strlen(msg->nombre_archivo) + 1);

}

void deserialize_msg_syscall_init_proc(void *buffer, void *estructura){
     msg_syscall_init_proc* msg = (msg_syscall_init_proc*) estructura;    
    uint32_t desplazamiento = 0;
    uint32_t tamanio;
    
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;
    
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pc, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->tamanio, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    msg->nombre_archivo = malloc(tamanio);  
    memcpy(msg->nombre_archivo, buffer + desplazamiento, tamanio);

}



void serializar_msg_syscall_exit(void* estructura, t_paquete* paquete){

    msg_syscall_exit* msg = (msg_syscall_exit*)estructura;
    crear_buffer(paquete);
    agregar_a_paquete(paquete, &(msg->pid), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(msg->pc), sizeof(uint32_t));

}

void deserialize_msg_syscall_exit(void *buffer, void *estructura){
    msg_syscall_exit* msg = (msg_syscall_exit*) estructura;    
    uint32_t desplazamiento = 0;
    uint32_t tamanio;
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;
    
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pc, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

  
}


void serializar_msg_syscall_dump_memory(void* estructura, t_paquete* paquete){

    msg_syscall_dump_memory* msg = (msg_syscall_dump_memory*)estructura;
    crear_buffer(paquete);
    agregar_a_paquete(paquete, &(msg->pid), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(msg->pc), sizeof(uint32_t));
    

}

void deserialize_msg_syscall_dump_memory(void *buffer, void *estructura){
     msg_syscall_dump_memory* msg = (msg_syscall_dump_memory*) estructura;    
    uint32_t desplazamiento = 0;
    uint32_t tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;
    
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pc, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    
}






//-----------------Escritura de memoria de memoria-----------------------


/*
// Serializar
void serializar_msg_write_mem(void* e, t_paquete* p) {
  msg_write_mem* m = e;
  // Asumimos paquete creado y buffer vacío:
  agregar_a_paquete(p, &m->pid, sizeof(uint32_t));
  agregar_a_paquete(p, &m->direccion_fisica, sizeof(uint32_t));
  agregar_a_paquete(p, &m->tamanio, sizeof(uint32_t));
  agregar_a_paquete(p,  m->valor, m->tamanio);
}

// Deserializar
void deserializar_msg_write_mem(void* buffer, void* estructura) {
    msg_write_mem* msg = (msg_write_mem*)estructura;
    uint32_t offset = 0;
    uint32_t field_size;


    memcpy(&field_size, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&msg->pid, buffer + offset, field_size);
    offset += field_size;

   
    memcpy(&field_size, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    // ahora copio exactamente esos 4 bytes en msg->direccion_fisica
    memcpy(&msg->direccion_fisica, buffer + offset, field_size);
    offset += field_size;

    // 2) Tamaño del valor
    //    [4 bytes size][4 bytes valor]
    memcpy(&field_size, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&msg->tamanio, buffer + offset, field_size);
    offset += field_size;

    // 3) Valor en sí
    //    [4 bytes size][<tamanio> bytes de datos]
    memcpy(&field_size, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    msg->valor = malloc(field_size);
    memcpy(msg->valor, buffer + offset, field_size);

}*/
// Serializar msg_write_mem (escribe memoria)
void serializar_msg_write_mem(void* estructura, t_paquete* paquete) {
    msg_write_mem* msg = (msg_write_mem*)estructura;
    crear_buffer(paquete);
    // 1) PID
    agregar_a_paquete(paquete, &msg->pid,             sizeof(msg->pid));
    // 2) Dirección física
    agregar_a_paquete(paquete, &msg->direccion_fisica, sizeof(msg->direccion_fisica));
    // 3) Tamaño
    agregar_a_paquete(paquete, &msg->tamanio,         sizeof(msg->tamanio));
    // 4) Datos
    agregar_a_paquete(paquete,  msg->valor,           msg->tamanio);
}

void deserializar_msg_write_mem(void* buffer, void* estructura) {
    msg_write_mem* msg = (msg_write_mem*) estructura;
    char* buf = (char*) buffer;
    uint32_t offset = 0;
    uint32_t field_len = 0;

    // PID
    memcpy(&field_len, buf + offset, sizeof(field_len));
    offset += sizeof(field_len);
    memcpy(&msg->pid, buf + offset, field_len);
    offset += field_len;

    // Dirección física
    memcpy(&field_len, buf + offset, sizeof(field_len));
    offset += sizeof(field_len);
    memcpy(&msg->direccion_fisica, buf + offset, field_len);
    offset += field_len;

    // Tamaño
    memcpy(&field_len, buf + offset, sizeof(field_len));
    offset += sizeof(field_len);
    memcpy(&msg->tamanio, buf + offset, field_len);
    offset += field_len;

    // Valor
    memcpy(&field_len, buf + offset, sizeof(field_len));
    offset += sizeof(field_len);
    msg->valor = malloc(field_len);
    memcpy(msg->valor, buf + offset, field_len);
}






//-----------------PID-----------------------

void serializar_msg_pid(void* estructura, t_paquete* paquete) {
    msg_pid* msg = (msg_pid*)estructura;
    crear_buffer(paquete);  // asegurate que el buffer existe
    agregar_a_paquete(paquete, &(msg->pid), sizeof(uint32_t));
}


void deserializar_msg_pid(void* buffer, void* estructura) {
    msg_pid* msg = (msg_pid*)estructura;
    uint32_t desplazamiento = 0;
    uint32_t tamanio;

    // 1) Leemos el prefijo de tamaño (uint32_t) que indica cuántos bytes ocupa el PID
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    // 2) Ahora sí copiamos el PID real (tamanio debe ser sizeof(uint32_t))
    memcpy(&msg->pid, buffer + desplazamiento, tamanio);
}



//-----------------Escritura para tamaño PID-----------------------



//fue modificada para agregar el nombre del archivo en el mensaje (inicialmente memoria no sabe que pid corresponde a cada programa,
// memoria se lo asigna cuando recibe el pid junto con el nombre del archivo de pseudocodigo en la peticion de iniciar porceso)
/*void serializar_msg_init_proc(void* estructura, t_paquete* paquete) {
    msg_init_proc* msg = (msg_init_proc*)estructura;
    paquete->buffer->size = sizeof(uint32_t) * 2;
    paquete->buffer->stream = malloc(paquete->buffer->size);

    int offset = 0;
    memcpy(paquete->buffer->stream + offset, &(msg->pid), sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, &(msg->tamanio_proceso), sizeof(uint32_t));
}


void deserializar_msg_init_proc(void* buffer, void* estructura) {
    msg_init_proc* msg = (msg_init_proc*)estructura;

    int offset = 0;
    memcpy(&(msg->pid), buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&(msg->tamanio_proceso), buffer + offset, sizeof(uint32_t));
}


*/


void serializar_msg_init_proc(void* estructura, t_paquete* paquete) {
    
    msg_init_proc* msg = (msg_init_proc*)estructura;
    
    agregar_a_paquete(paquete,&msg->pid,sizeof(msg->pid));
    agregar_a_paquete(paquete,&msg->tamanio_proceso,sizeof(msg->tamanio_proceso));
    agregar_a_paquete(paquete, msg->nombre, strlen(msg->nombre) + 1);
}



void deserializar_msg_init_proc(void* buffer, void* estructura) {
    msg_init_proc* msg = (msg_init_proc*)estructura;
    uint32_t desplazamiento = 0;
    uint32_t tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;
    
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->tamanio_proceso, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    // Leer tamaño y mensaje
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    msg->nombre = malloc(tamanio);  
    memcpy(msg->nombre, buffer + desplazamiento, tamanio);
}







/// Devuelve el op_code o -1 si hubo error.
// NO toca el payload ni llama a ningún deserializador.
op_code recibir_operacion_seria(int socket) {
    op_code code;
    ssize_t n = recv(socket, &code, sizeof(code), MSG_WAITALL);
    if (n <= 0) return -1;
    return code;
}

// Lee el payload completo (size + datos), lo deserializa y libera el buffer.
// Estructura y deserializador deben ser válidos.
int recibir_payload(void* estructura,deserializador_t deserializador,int socket) {
    uint32_t payload_size;
    if (recv(socket, &payload_size, sizeof(payload_size), MSG_WAITALL) <= 0)
        return -1;
    void* payload = malloc(payload_size);
    if (!payload) return -1;
    if (recv(socket, payload, payload_size, MSG_WAITALL) <= 0) {
        free(payload);
        return -1;
    }
    deserializador(payload, estructura);
    free(payload);
    return 0;
}





void* serializar_res_hsk_cpu_memoria(void* resp,t_paquete* paquete ){
res_hsk_cpu_memoria* res = (res_hsk_cpu_memoria *) resp;

agregar_a_paquete(paquete, &res->status, sizeof(res->status));
agregar_a_paquete(paquete, &res->entradas_tabla, sizeof(res->entradas_tabla));
agregar_a_paquete(paquete, &res->niveles_memoria, sizeof(res->niveles_memoria));
agregar_a_paquete(paquete, &res->tamanio_pagina, sizeof(res->tamanio_pagina));

}

void deserialize_res_hsk_cpu_memoria(void* buffer,res_hsk_cpu_memoria* res){
   uint32_t desplazamiento = 0;
   uint32_t tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&res->status, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&res->entradas_tabla, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&res->niveles_memoria, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;
    
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&res->tamanio_pagina, buffer + desplazamiento, tamanio);
}


void serializar_msg_entrada_a_tabla(void* estructura, t_paquete* paquete){
    msg_entrada_a_tabla* msg = (msg_entrada_a_tabla*)estructura;
    
    agregar_a_paquete(paquete, &msg->pid,             sizeof(msg->pid));
    agregar_a_paquete(paquete, &msg->desplazamiento, sizeof(msg->desplazamiento));
    agregar_a_paquete(paquete, &msg->cantidad_entradas, sizeof(msg->cantidad_entradas));
    agregar_a_paquete(paquete, &msg->pid, sizeof(msg->pid));
    agregar_a_paquete(paquete, msg->entradas, sizeof(*msg->entradas) * msg->cantidad_entradas);

};
void deserializar_msg_entrada_a_tabla(void* buffer, void* estructura){
    msg_entrada_a_tabla* msg=(msg_entrada_a_tabla*)estructura;
    int32_t desplazamiento = 0;
    uint32_t tamanio;

    // PID
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t)); desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pid, buffer + desplazamiento, tamanio);         
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->desplazamiento, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->cantidad_entradas, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(&msg->pid, buffer + desplazamiento, tamanio);
    desplazamiento += tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    msg->entradas=malloc(tamanio);
    memcpy(msg->entradas,buffer + desplazamiento, tamanio);
};





void serializar_msg_frame(void* e, t_paquete* paquete) {
    msg_frame* m = (msg_frame*) e;
    crear_buffer(paquete);
    agregar_a_paquete(paquete, &m->frame, sizeof(m->frame));
}

void deserializar_msg_frame(void* buffer, void* e) {
    msg_frame* m = (msg_frame*) e;
    uint32_t desplazamiento = 0, tamanio;

    // Leer el prefijo de tamaño
    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    // Leer el valor del frame
    memcpy(&m->frame, buffer + desplazamiento, tamanio);
}


/*KERNEL --- IO*/

void serializar_msg_pid_io(void* estructura, t_paquete* paquete) {
    msg_pid_io* msg = (msg_pid_io*)estructura;
    crear_buffer(paquete);
    agregar_a_paquete(paquete, &(msg->tiempo_peticion), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(msg->pid), sizeof(uint32_t));
}


void descerializar_msg_pid_io(void* buffer, void* estructura) {
    msg_pid_io* msg = (msg_pid_io*)estructura;

    int offset = 0;
    uint32_t tamanio;

    memcpy(&tamanio, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&(msg->tiempo_peticion), buffer + offset, tamanio);
    offset += tamanio;

    memcpy(&tamanio, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&(msg->pid), buffer + offset, tamanio);
}

void crear_archivo_vacio(const char* path) {
    FILE* f = fopen(path, "w");  // "w" crea o trunca
    if (f == NULL) {
        perror("Error al crear el archivo");
        return -1;
    }
    fclose(f);
}