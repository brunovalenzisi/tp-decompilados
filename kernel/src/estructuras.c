#include "../include/estructuras.h"
t_cola * cola_pruebas = NULL; 

static bool _satisface_en_cola (t_cola * cola, bool (*conditon) (void*),  puntero_funcion_bool funcion_bool); 
static void * _desencolar_cola (t_cola *cola);
static void _encolar_cola (t_cola * cola, void * element); 
static void _encolar_primero (t_cola * cola, void * element ); 
static void _remover_element_cola_por_parametro (t_cola * cola, void* element); 
static void * _obtener_copia (t_cola * cola, int pos); 
static void * _determinar_elemento_bajo_criterio (t_cola * cola, bool (*comparator)(void *, void *));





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

/*------------------------------STATIC FUNCTIONS ------------------------------------*/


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
    list_sort(cola->cola->elements, comparator);
    _ret = queue_pop(cola->cola->elements);
    pthread_mutex_unlock (&cola->mx_cola);
    return _ret; 
}