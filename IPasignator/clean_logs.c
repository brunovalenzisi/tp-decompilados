// IPasignator/clean_logs.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

void vaciar_log(const char *filepath) {
    FILE *f = fopen(filepath, "w");
    if (!f) {
        perror(filepath);
        return;
    }
    fclose(f);
}

void buscar_y_vaciar_logs(const char *dirpath) {
    DIR *dir = opendir(dirpath);
    if (!dir) {
        perror(dirpath);
        return;
    }

    struct dirent *entry;
    char path[4096];

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        snprintf(path, sizeof(path), "%s/%s", dirpath, entry->d_name);

        struct stat st;
        if (stat(path, &st) == -1) {
            perror(path);
            continue;
        }

        if (S_ISDIR(st.st_mode)) {
            buscar_y_vaciar_logs(path);
        } else if (S_ISREG(st.st_mode)) {
            size_t len = strlen(entry->d_name);
            if (len > 4 && strcmp(entry->d_name + len - 4, ".log") == 0) {
                printf("Vaciando archivo: %s\n", path);
                vaciar_log(path);
            }
        }
    }
    closedir(dir);
}

int main(void) {
    // Ruta relativa: ../ (subir un nivel desde IPasignator)
    const char *root_path = "../";

    buscar_y_vaciar_logs(root_path);
    return 0;
}
