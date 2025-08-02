#include "../include/cpu.h"
#include "../include/tlb.h"
#include "../include/mmu.h"
#include "../include/cache.h"
#include "../include/bus.h"
#include "../include/utils_cpu.h"

bool interrumpido = false;
pthread_mutex_t mx_interrumpido;

int niveles_memoria = 0; // esto deberia salir del hanshake con memoria
int tamanio_pagina = 0;  // esto deberia salir del hanshake con memoria
int entradas_tabla = 0;  // esto deberia salir del hanshake con memoria
t_config *config;
t_log *logger;
t_cache *cache;
t_mmu *mmu;
t_tlb *tlb;



void iniciar_estructuras(){
    tlb=tlb_crear();
    mmu=mmu_crear();
    cache=cache_crear();
    pthread_mutex_init(&mx_interrumpido,NULL);
}

bool check_interrumpido(){
    bool retorno;
pthread_mutex_lock(&mx_interrumpido);
retorno=interrumpido;
pthread_mutex_unlock(&mx_interrumpido);
if(retorno){
    log_info(logger,"Llega interrupcion al puerto interrupt");
}
return retorno;
}


void switch_interrumpido(){
pthread_mutex_lock(&mx_interrumpido);
if(interrumpido){interrumpido=false;}
else{
    interrumpido=true;
    }
pthread_mutex_unlock(&mx_interrumpido);
}


void handshakeKernel(char *id_cpu, int socketKI, int socketKD)
{
    int err = 0;
    handshake_cpu_kernel hsk_dipsatch;
    handshake_cpu_kernel hsk_interrupt;

    hsk_dipsatch.id_cpu = strtoul(id_cpu, NULL, 10);  // castea char* a uint32_t
    hsk_interrupt.id_cpu = strtoul(id_cpu, NULL, 10); // castea char* a uint32_t

    hsk_dipsatch.module = CPU_DISPATCH;
    hsk_interrupt.module = CPU_INTERRUPT;

    response res;
    enviar_estructura(&hsk_dipsatch, HANDSHAKE, serializar_handshake_cpu_kernel, socketKD);

    op_code code = recibir_estructura(&res, deserialize_response, socketKD);
    if (code == HANDSHAKE && res.status == OK)
    {
        log_debug(logger, res.msj);
    }
    else
    {
        log_error(logger, res.msj);
        exit(EXIT_FAILURE);
    }

    int paquete_hsk_interrupt = enviar_estructura(&hsk_interrupt, HANDSHAKE, serializar_handshake_cpu_kernel, socketKI);
    code = recibir_estructura(&res, deserialize_response, socketKI);
    if (code == HANDSHAKE && res.status == OK)
    {
        log_debug(logger, res.msj);
    }
    else
    {
        log_error(logger, res.msj);
        exit(EXIT_FAILURE);
    }
    free(res.msj);
}

void handshakeMemoria()
{
    int socketM = iniciar_cliente(config_get_string_value(config, "IP_MEMORIA"), config_get_string_value(config, "PUERTO_MEMORIA"));
    res_hsk_cpu_memoria res;
    tipo_cliente cliente = CLIENTE_CPU;
    send(socketM, &cliente, sizeof(tipo_cliente), 0);

    recibir_estructura(&res, deserialize_res_hsk_cpu_memoria, socketM);
    if (res.status == OK)
    {
        niveles_memoria = res.niveles_memoria;
        tamanio_pagina = res.tamanio_pagina;
        entradas_tabla = res.entradas_tabla;
    }
    else
    {

        log_error(logger, "Hubo un error al conectar con memoria");
    }

    close(socketM);
}

int iniciar_comunicacion_memoria()
{
    int socketM = iniciar_cliente(config_get_string_value(config, "IP_MEMORIA"), config_get_string_value(config, "PUERTO_MEMORIA"));
    res_hsk_cpu_memoria res;
    char tipo_cliente[10] = "CPU";
    send(socketM, tipo_cliente, sizeof(tipo_cliente), 0);

    recibir_estructura(&res, deserialize_res_hsk_cpu_memoria, socketM);
    if (res.status == OK)
    {
        return socketM;
    }
    else
    {

        log_error(logger, "Hubo un error al conectar con memoria");
        close(socketM);
    }
}

void *escuchar_interrupt(void *arg)
{
    int socketKI = *((int *)arg);

    while (1)
    {
        interruption interrupcion;
        op_code code;

        code = recibir_estructura(&interrupcion, deserialize_interruption, socketKI);
        if (code == INTERRUPTION)
        {
            log_debug(logger, "Ejecucion interrumpida por planificador.");
            switch_interrumpido();
        }
    }
}

void fetch(msg_process *process, instruction *instruccion)
{   log_info(logger,"## PID: (%d) - FETCH - program Counter: %d",process->PID,process->PC);
    char *buffer = bus_enviar_msg_solicitar_instruccion(process);
    if (instruccion->data != NULL)
    {
        free(instruccion->data);
    }
    instruccion->data = strdup(buffer);
    free(buffer);
}

void *decode(instruction *ins, instruction_code *code)
{
    char **splited_instruction = split_instruction(ins);
 
    void *decoded_instruction = decode_instruction(ins, splited_instruction, code);

    for (int i = 0; splited_instruction[i] != NULL; i++) {
        free(splited_instruction[i]);
    }
    free(splited_instruction);

    return decoded_instruction;
}


status execute(msg_process *process, void *decoded_instruction, instruction_code code, void **mensaje_devolucion)
{
    
    switch (code)
    {
    case IC_DUMP_MEMORY:
        *mensaje_devolucion=malloc(sizeof(msg_syscall_dump_memory));
        return ejecutar_dump_memory(decoded_instruction);
        break;
    case IC_EXIT:
        *mensaje_devolucion=malloc(sizeof(msg_syscall_exit));
        return ejecutar_exit(decoded_instruction);
        break;
    case IC_INIT_PROC:
        *mensaje_devolucion=malloc(sizeof(msg_syscall_init_proc));
        return ejecutar_init_proc(decoded_instruction, *mensaje_devolucion);
        break;
    case IC_IO:
        *mensaje_devolucion=malloc(sizeof(msg_syscall_io));
        return ejecutar_io(decoded_instruction, *mensaje_devolucion);
        break;
    case IC_GOTO:
        return ejecutar_goto(decoded_instruction, process);
        break;
    case IC_NOOP:
        return ejecutar_noop(decoded_instruction);
        break;
    case IC_READ:
        return ejecutar_read(decoded_instruction, process);
        break;
    case IC_WRITE:
        return ejecutar_write(decoded_instruction, process);
        break;
    }
   
}

void devolver_proceso(op_code oc, void *mensaje_devolucion, msg_process *process, int socket_dispatch)
{

    switch (oc)
    {
    case DUMP_MEMORIA :
            msg_syscall_dump_memory* msg_dump=(msg_syscall_dump_memory*)mensaje_devolucion;
            msg_dump->pc=process->PC;
            msg_dump->pid=process->PID;
            bus_devolver_proceso_a_kernel(oc,msg_dump,socket_dispatch);
            free(msg_dump);


        break;
    case FINALIZAR_PROCESO:
            msg_syscall_exit* msg_exit=(msg_syscall_exit*)mensaje_devolucion;
            log_debug(logger,"pid exit: %d",process->PID);
            msg_exit->pid=process->PID;
            msg_exit->pc=process->PC;
            bus_devolver_proceso_a_kernel(oc,msg_exit,socket_dispatch);
            free(msg_exit);

        break;
    case INICIALIZAR_PROCESO:
    msg_syscall_init_proc*msg_init_proc=(msg_syscall_init_proc*)mensaje_devolucion;
    msg_init_proc->pid=process->PID;
    msg_init_proc->pc =process->PC;
    bus_devolver_proceso_a_kernel(oc,msg_init_proc,socket_dispatch);
    free(msg_init_proc->nombre_archivo);
    free(msg_init_proc);

        break;
  
    case PETICION_IO:
    msg_syscall_io* msg_io=(msg_syscall_io*)mensaje_devolucion;
    msg_io->pid=process->PID;
    msg_io->pc=process->PC;
    log_debug(logger,"pid: %d pc: %d modulo: %s tiempo: %d",msg_io->pid,msg_io->pc,msg_io->modulo,msg_io->tiempo);
    bus_devolver_proceso_a_kernel(oc,msg_io,socket_dispatch);
    free(msg_io->modulo);
    free(msg_io);
        break;


    case DEVOLUCION_PROCESO : //caso blqueo por interrupt
     bus_devolver_proceso_a_kernel(oc,process,socket_dispatch);
        break;
    }
}

op_code castear_ic_oc(instruction_code ic){
    switch (ic)
    {
    case IC_INIT_PROC :return INICIALIZAR_PROCESO;
        break;
    case IC_DUMP_MEMORY :return DUMP_MEMORIA;
        break;
    case IC_EXIT :return FINALIZAR_PROCESO;
        break;
    case IC_IO :return PETICION_IO;
        break;
    default:
        return DEVOLUCION_PROCESO;
    }


}

void ejecutar(msg_process *process,int socket_dispatch)
{

        instruction* instruction=malloc(sizeof(instruction));
        void *decoded_instruction=NULL; //liberado en execute
        void *mensaje_devolucion=NULL; //liberado en devolver_proceso
        status status;
        instruction_code code;
    while (1)
    {   
        fetch(process, instruction); // aca obtengo la instruccion en el campo instruction->data
        
        decoded_instruction = decode(instruction, &code);
        log_info(logger,"PID: (%d) - Ejecutando: %s",process->PID,instruction->data);
        status = execute(process, decoded_instruction, code, &mensaje_devolucion);
       
        if (code != IC_GOTO)
        {
            process->PC++;
        }
        if (code == IC_INIT_PROC)
        {
            devolver_proceso(INICIALIZAR_PROCESO,mensaje_devolucion,process,socket_dispatch);
        }
        if (status == INTERRUPTED || check_interrumpido()){
            break;
        }
       
    }
    if(status==INTERRUPTED){
    devolver_proceso(castear_ic_oc(code),mensaje_devolucion,process,socket_dispatch);
    }
    else{
    devolver_proceso(DEVOLUCION_PROCESO,mensaje_devolucion,process,socket_dispatch);
    switch_interrumpido();
    }
       cache_desalojar_proceso(cache,process->PID);
       tlb_vaciar(tlb);
       free(instruction->data); 
       free(instruction); 
}
