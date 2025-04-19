#include "../include/kernel.h"

void inicializar_mutex () {
    pthread_mutex_init (&mx_pid_contador);
}


void inicializar_pid_contador () {
    pthread_mutex_lock(&mx_pid_contador);
    pid_contador = 0;     
    pthread_mutex_unlock(&mx_pid_contador);

}




int main(int argc, char* argv[]) {
    saludar("kernel");
    return 0;
}
