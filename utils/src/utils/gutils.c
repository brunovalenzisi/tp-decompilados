#include <utils/gutils.h>



void saludar(char* quien) {
    printf("Hola desde %s!!\n", quien);
}

int iniciar_servidor(char* puerto)
{
	

	int socket_servidor;
	int err;

	struct addrinfo hints, *servinfo, *p;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	err = getaddrinfo(NULL,puerto, &hints, &servinfo);

	// Creamos el socket de escucha del servidor
	socket_servidor=socket(servinfo->ai_family,servinfo->ai_socktype,servinfo->ai_protocol);
	// Asociamos el socket a un puerto
	err=setsockopt(socket_servidor,SOL_SOCKET,SO_REUSEPORT,&(int){1},sizeof(int));
	err=bind(socket_servidor,servinfo->ai_addr,servinfo->ai_addrlen);
	// Escuchamos las conexiones entrantes
	err=listen(socket_servidor,SOMAXCONN);

	freeaddrinfo(servinfo);
	
	return socket_servidor;
}

t_log_level cast_log_level(char* nivel) {
    if (strcmp(nivel, "TRACE") == 0) return LOG_LEVEL_TRACE;
    if (strcmp(nivel, "DEBUG") == 0) return LOG_LEVEL_DEBUG;
    if (strcmp(nivel, "INFO")  == 0) return LOG_LEVEL_INFO;
    if (strcmp(nivel, "WARNING") == 0) return LOG_LEVEL_WARNING;
    if (strcmp(nivel, "ERROR") == 0) return LOG_LEVEL_ERROR;

    return LOG_LEVEL_INFO; 
}

int iniciar_cliente(char *ip, char* puerto)
{
	struct addrinfo hints;
	struct addrinfo *server_info;
	int err;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.
	int socket_cliente = 0;

	socket_cliente=socket(server_info->ai_family,server_info->ai_socktype,server_info->ai_protocol);

	// Ahora que tenemos el socket, vamos a 
	err = connect(socket_cliente,server_info->ai_addr,server_info->ai_addrlen);


	freeaddrinfo(server_info);

	return socket_cliente;
}


void crear_buffer(t_paquete* paquete)
{
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

t_paquete* crear_paquete(void)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = PAQUETE;
	crear_buffer(paquete);
	return paquete;
}

void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(int);
}



void* serializar_paquete(t_paquete* paquete, int bytes)
{
	void * paqueteSerializado = malloc(bytes);
	int desplazamiento = 0;

	memcpy(paqueteSerializado + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(paqueteSerializado + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(paqueteSerializado + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento+= paquete->buffer->size;

	return paqueteSerializado;
}
   void* serializar_msg_instruction(msg_instruction msg){
    t_paquete* paquete=crear_paquete();
    int bytes; 
    agregar_a_paquete(paquete,msg.PC,sizeof(msg.PC));
    agregar_a_paquete(paquete,msg.PID,sizeof(msg.PID));
    bytes = paquete->buffer->size + 2*sizeof(int);

    return serializar_paquete(paquete,bytes);
       

}