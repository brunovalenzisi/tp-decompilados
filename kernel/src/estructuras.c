#include "../include/estructuras.h"
t_cola * cola_pruebas = NULL; 

static bool _satisface_en_cola (t_cola * cola, bool (*conditon) (void*),  puntero_funcion_bool funcion_bool); 
static void * _desencolar_cola (t_cola *cola);
static void _encolar_cola (t_cola * cola, void * element); 
static void _encolar_primero (t_cola * cola, void * element ); 
static void _remover_element_cola_por_parametro (t_cola * cola, void* element); 
static void * _obtener_copia (t_cola * cola, int pos); 
static void * _determinar_elemento_bajo_criterio (t_cola * cola, bool (*comparator)(void *, void *));
static void _agregar_element_cola_bajo_criterio (t_cola * cola, void * element, bool (*criterio) (void *, void *) ); 
static void * _determinar_elemento_bajo_operacion_sin_ordenar (t_cola *cola, void* (*operacion) (void*, void *));
static void* _cola_buscar(t_cola * cola, void* dato, bool (*comparador)(void*, void*)); 



bool cola_es_vacia (t_cola  *cola) {
    pthread_mutex_lock (&cola->mx_cola); 
    bool b = queue_is_empty(cola->cola);
    pthread_mutex_unlock (&cola->mx_cola);
    return b;
}

void remover_pcb_cola_por_parametro(t_cola * cola, t_pcb *pcb) {
    _remover_element_cola_por_parametro(cola, (void*)pcb); 
}


bool cola_alguno_satisface(t_cola* cola, bool (*condition)(void*)) {
    return _satisface_en_cola(cola, condition, list_any_satisfy); 
}

bool cola_todos_satisfacen(t_cola* cola, bool (*condition)(void*)) {
    return _satisface_en_cola(cola, condition, list_all_satisfy); 
}

int size_cola(t_cola * cola)
{
    pthread_mutex_lock(&cola->mx_cola);
    int size = queue_size(cola->cola);
    pthread_mutex_unlock(&cola->mx_cola);
    return size; 
}

void destruir_cola (t_cola * cola) {
    pthread_mutex_lock(&cola->mx_cola);
    queue_destroy(cola->cola); 
    pthread_mutex_unlock(&cola->mx_cola);
    pthread_mutex_destroy(&cola->mx_cola);
    free(cola); 
}

/*----------------------------- FUNCIONES ESTRUCTURAS ---------------------------------*/

t_pcb * desencolar_pcb_cola  (t_cola  *cola) {
    return (t_pcb *) _desencolar_cola(cola); 
}

void encolar_pcb_cola (t_cola *cola, t_pcb * pcb) {
    _encolar_cola(cola, (void *) pcb);
}

t_proceso * desencolar_proceso_cola (t_cola  * cola) {
    return (t_proceso*) _desencolar_cola(cola); 
}

void encolar_proceso_cola (t_cola *cola, t_proceso * proceso) {
    _encolar_cola(cola, (void *) proceso);
}

t_pcb * obtener_pcb_copia (t_cola * cola, int pos ) {
    return (t_pcb *) _obtener_copia(cola, pos); 
}

t_pcb * determinar_pcb_bajo_criterio (t_cola * cola, bool (*criterio) (void*, void *)) {
    return (t_pcb*) _determinar_elemento_bajo_criterio(cola, criterio); 
}

void agregar_proceso_cola_bajo_criterio (t_cola * cola, t_proceso * proceso, bool (*criterio)(void*, void *)) {
    _agregar_element_cola_bajo_criterio(cola, (void *) proceso, criterio); 
}

t_proceso * determinar_proceso_bajo_operacion(t_cola * cola, void* (*operacion)(void*, void*)) {
    return (t_proceso*)_determinar_elemento_bajo_operacion_sin_ordenar(cola, operacion);
}

t_proceso * buscar_proceso_cola_contiene_dato (t_cola * cola, void * dato, bool (*comparador)(void *, void *) ) {
    return (t_proceso*)_cola_buscar(cola, dato, comparador); 
}

 
/*------------------------------STATIC FUNCTIONS ------------------------------------*/



static void _agregar_element_cola_bajo_criterio (t_cola * cola, void * element, bool (*criterio) (void *, void *) ) {
    pthread_mutex_lock (&cola->mx_cola); 
    if (queue_is_empty(cola->cola)) {
        queue_push(cola->cola, (void *) element); 
    }  else {
        list_add_sorted (cola->cola->elements, element, criterio);
    }
    pthread_mutex_unlock (&cola->mx_cola); 
}

static void _remover_element_cola_por_parametro(t_cola * cola, void * element) {
    pthread_mutex_lock (&cola->mx_cola); 
    list_remove_element(cola->cola->elements, element);
    pthread_mutex_unlock (&cola->mx_cola); 
}  


static bool _satisface_en_cola (t_cola * cola, bool (*conditon) (void*),  puntero_funcion_bool funcion_bool)  {
    pthread_mutex_lock (&cola->mx_cola); 
    bool b = funcion_bool(cola->cola->elements, conditon); 
    pthread_mutex_unlock (&cola->mx_cola); 
    return b;
}   

static void * _desencolar_cola (t_cola *  cola) {
    void * _ret = NULL; 
    pthread_mutex_lock (&cola->mx_cola); 
    _ret =  queue_pop(cola->cola);
    pthread_mutex_unlock (&cola->mx_cola);
    return _ret;
}

static void * _obtener_copia (t_cola * cola, int pos) {
    void * _ret =  NULL; 
    pthread_mutex_lock (&cola->mx_cola); 
    _ret =  list_get (cola->cola->elements, pos);
    pthread_mutex_unlock (&cola->mx_cola);
    return _ret; 
}

static void _encolar_cola (t_cola * cola, void * element) {
    pthread_mutex_lock (&cola->mx_cola); 
    queue_push(cola->cola, element);
    pthread_mutex_unlock (&cola->mx_cola);
}

static void _encolar_primero (t_cola * cola, void * element ) {
    pthread_mutex_lock (&cola->mx_cola); 
    list_add_in_index(cola->cola->elements, 0, element);    
    pthread_mutex_unlock (&cola->mx_cola);
}


static void * _determinar_elemento_bajo_criterio (t_cola * cola, bool (*comparator)(void *, void *)){
    void *_ret = NULL; 
    pthread_mutex_lock (&cola->mx_cola);
    if  (queue_size (cola->cola) > 1) 
        list_sort(cola->cola->elements, comparator);
    _ret = queue_pop (cola->cola);
    pthread_mutex_unlock (&cola->mx_cola);
    return _ret; 
}

static void * _determinar_elemento_bajo_operacion_sin_ordenar (t_cola *cola, void* (*operacion) (void*, void *)){
    void* _ret = NULL; 
    pthread_mutex_lock (&cola->mx_cola);
    if  (queue_size (cola->cola) > 1) {
        _ret = list_fold1(cola->cola->elements, operacion);         
    } else {
        _ret = queue_pop (cola->cola);
    }
    pthread_mutex_unlock (&cola->mx_cola);
    return _ret;
}

static void* _cola_buscar(t_cola * cola, void* dato, bool (*comparador)(void*, void*)) {  
    void *_ret = NULL; 
    pthread_mutex_lock(&cola->mx_cola);
    _ret = lista_buscar(cola->cola->elements, dato, comparador);
    pthread_mutex_unlock(&cola->mx_cola);
   return _ret;
}
