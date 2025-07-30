#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <unistd.h>

#define MAX_IP_LEN    64
#define MAX_PATH_LEN 1024
#define MODULE_COUNT   4

static const char *dirs[MODULE_COUNT] = {
    "../cpu",
    "../kernel",
    "../memoria",
    "../io"
};
static const char *keys[MODULE_COUNT] = {
    "IP_CPU=",
    "IP_KERNEL=",
    "IP_MEMORIA=",
    "IP_IO="
};
static char ips[MODULE_COUNT][MAX_IP_LEN];

/**
 * Reemplaza en `filepath` cualquier línea que empiece por `key`
 * por "key""ip"\n
 */
int replace_ips_in_file(const char *filepath, const char *key, const char *ip) {
    char tmpfile[MAX_PATH_LEN];
    snprintf(tmpfile, sizeof(tmpfile), "%s.tmp", filepath);

    FILE *fin  = fopen(filepath, "r");
    FILE *fout = fopen(tmpfile, "w");
    if (!fin || !fout) {
        fprintf(stderr, "Error abriendo %s o %s: %s\n",
                filepath, tmpfile, strerror(errno));
        if (fin)  fclose(fin);
        if (fout) fclose(fout);
        return -1;
    }

    char line[4096];
    size_t keylen = strlen(key);
    while (fgets(line, sizeof(line), fin)) {
        if (strncmp(line, key, keylen) == 0) {
            fprintf(fout, "%s%s\n", key, ip);
        } else {
            fputs(line, fout);
        }
    }

    fclose(fin);
    fclose(fout);

    if (rename(tmpfile, filepath) != 0) {
        fprintf(stderr, "Error renombrando %s → %s: %s\n",
                tmpfile, filepath, strerror(errno));
        return -1;
    }
    return 0;
}

/**
 * Recorre todos los *.config en la carpeta `dir`,
 * e invoca replace_ips_in_file() para cada key/ip.
 */
int process_dir(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) {
        fprintf(stderr, "No puedo abrir directorio %s: %s\n",
                dir, strerror(errno));
        return -1;
    }

    struct dirent *ent;
    char filepath[MAX_PATH_LEN];
    while ((ent = readdir(d))) {
        size_t n = strlen(ent->d_name);
        if (n > 7 && strcmp(ent->d_name + n - 7, ".config") == 0) {
            snprintf(filepath, sizeof(filepath), "%s/%s",
                     dir, ent->d_name);
            printf("Procesando %s\n", filepath);
            for (int k = 0; k < MODULE_COUNT; k++) {
                replace_ips_in_file(filepath, keys[k], ips[k]);
            }
        }
    }
    closedir(d);
    return 0;
}

int main(void) {
    // 1) Pedir las IPs al usuario
    printf("=== Asignador de IPs ===\n");
    for (int i = 0; i < MODULE_COUNT; i++) {
        printf("IP para %s: ", keys[i] + 3);  // saltea "IP_"
        if (!fgets(ips[i], sizeof(ips[i]), stdin)) {
            fprintf(stderr, "Error leyendo IP para %s\n", keys[i]);
            return EXIT_FAILURE;
        }
        ips[i][strcspn(ips[i], "\r\n")] = '\0';
    }

    // 2) Procesar cada carpeta
    for (int i = 0; i < MODULE_COUNT; i++) {
        process_dir(dirs[i]);
    }

    printf("¡Listo!\n");
    return EXIT_SUCCESS;
}
