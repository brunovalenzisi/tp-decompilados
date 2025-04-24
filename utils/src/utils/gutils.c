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