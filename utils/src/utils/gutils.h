#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_

/**/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>/*Posix thread*/
#include <stdint.h>
#include <semaphore.h>
#include <commons/log.h>
#include <commons/config.h>
#include <string.h>
#include <sys/socket.h>  // para socket(), bind(), listen(), SOL_SOCKET, SOCK_STREAM
#include <netinet/in.h>  // para AF_INET, estructuras como sockaddr_in
#include <netdb.h> 
#include <unistd.h> 

/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/
//-------------------------------------------------------------estructuras mensaje------------------------------------------------------------------

typedef struct{

  uint32_t PID;
  uint32_t PC;

}msg_instruction;







//---------------------------------------------------------------------------------------------------------------------------------------------------



//-------------------------------------------------------------serializar / desserializar------------------------------------------------------------


typedef enum
{
	MENSAJE,
	PAQUETE
}op_code;

typedef struct
{
	int size;
	void* stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;















//---------------------------------------------------------------------------------------------------------------------------------------------------




void saludar(char* quien);
t_log_level cast_log_level(char* nivel); // para "Castear" el string que devuelve el config a t_log_level
int iniciar_servidor(char* puerto);
int iniciar_cliente(char *ip, char* puerto);
void* serializar_msg_instruction(msg_instruction msg);


#endif
