#include "../include/tlb.h"
#include "../include/cpu.h"


/*t_tlb* tlb_crear() {
    int cantidad_entradas = config_get_int_value(config, "ENTRADAS_TLB");
    size_t size = sizeof(t_tlb) + sizeof(bool) * cantidad_entradas;
    t_tlb* tlb = malloc(size);
 
    tlb->cantidad_entradas = cantidad_entradas;
    tlb->entradas = list_create();
    // Inicializar el bitmap en false
    memset(tlb->bitmap_entradas, false, sizeof(bool) * cantidad_entradas);

    return tlb;
}

void tlb_eliminar(t_tlb* tlb) {
    if (tlb == NULL) return;

    // Liberar cada elemento de la lista y luego la lista misma
    if (tlb->entradas != NULL) {
        list_destroy_and_destroy_elements(tlb->entradas, free);
    }

    // Liberar la estructura completa, incluyendo el arreglo flexible
    free(tlb);
}



/*bool comparar_direccion_logica(void* element, void* context) {
    t_entrada_tlb* entrada = (t_entrada_tlb*) element;
    uint32_t* dir = (uint32_t*) context;
    return entrada->pagina_virtual == *dir;
}



t_entrada_tlb* tlb_buscar_entrada(t_tlb* tlb, uint32_t direccion_logica) {

    return (t_entrada_tlb*) list_find(tlb->entradas, comparar_direccion_logica);
}*/
