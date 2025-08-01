/* test_loader.c */
#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>

#define MAX_PATH_LEN 1024
#define BUF_SIZE     8192
#define MAX_PRUEBAS  16

// POSIX strdup implementation
char *strdup_posix(const char *s) {
    size_t len = strlen(s) + 1;
    char *p = malloc(len);
    if (p) memcpy(p, s, len);
    return p;
}

// Copy file from src to dst (overwrite if exists)
int copy_file(const char *src, const char *dst) {
    FILE *fin = fopen(src, "rb");
    if (!fin) {
        fprintf(stderr, "Error abriendo '%s': %s\n", src, strerror(errno));
        return -1;
    }
    FILE *fout = fopen(dst, "wb");
    if (!fout) {
        fprintf(stderr, "Error creando '%s': %s\n", dst, strerror(errno));
        fclose(fin);
        return -1;
    }
    char buffer[BUF_SIZE];
    size_t n;
    while ((n = fread(buffer, 1, BUF_SIZE, fin)) > 0) {
        if (fwrite(buffer, 1, n, fout) != n) {
            fprintf(stderr, "Error escribiendo en '%s': %s\n", dst, strerror(errno));
            fclose(fin);
            fclose(fout);
            return -1;
        }
    }
    fclose(fin);
    fclose(fout);
    return 0;
}

// Determine target directory based on filename (case-insensitive)
const char* target_dir(const char *fname) {
    char lower[MAX_PATH_LEN];
    size_t i;
    for (i = 0; i < strlen(fname) && i < MAX_PATH_LEN-1; i++) {
        lower[i] = tolower((unsigned char)fname[i]);
    }
    lower[i] = '\0';
    if (strcmp(lower, "kernel.config") == 0)   return "../kernel/";
    if (strcmp(lower, "memoria.config") == 0)  return "../memoria/";
    if (strcmp(lower, "io.config") == 0)       return "../io/";
    if (strncmp(lower, "cpu", 3) == 0 && strstr(lower, ".config"))
        return "../cpu/";
    return NULL;
}

int main(void) {
    struct dirent *ent;
    char *pruebas[MAX_PRUEBAS];
    int count = 0;

    // List subdirectories as tests
    DIR *d = opendir(".");
    if (!d) {
        perror("No puedo abrir directorio actual");
        return EXIT_FAILURE;
    }
    while ((ent = readdir(d)) && count < MAX_PRUEBAS) {
        if (ent->d_name[0] == '.') continue;
        char pathbuf[MAX_PATH_LEN];
        snprintf(pathbuf, sizeof(pathbuf), "%s", ent->d_name);
        struct stat st;
        if (stat(pathbuf, &st) == 0 && S_ISDIR(st.st_mode)) {
            pruebas[count++] = strdup_posix(ent->d_name);
        }
    }
    closedir(d);

    if (count == 0) {
        fprintf(stderr, "No se encontraron carpetas de prueba.\n");
        return EXIT_FAILURE;
    }

    // Show menu
    printf("Seleccione la prueba a cargar:\n");
    for (int i = 0; i < count; i++) {
        printf("  %d) %s\n", i+1, pruebas[i]);
    }
    printf("Ingrese número y presione Enter: ");
    int sel;
    if (scanf("%d", &sel) != 1 || sel < 1 || sel > count) {
        fprintf(stderr, "Selección inválida.\n");
        return EXIT_FAILURE;
    }
    while (getchar() != '\n');

    const char *selected = pruebas[sel-1];
    printf("Cargando configuraciones de '%s'...\n", selected);

    // Open selected test folder
    DIR *d2 = opendir(selected);
    if (!d2) {
        fprintf(stderr, "No puedo abrir '%s': %s\n", selected, strerror(errno));
        return EXIT_FAILURE;
    }
    // Process each file
    while ((ent = readdir(d2))) {
        if (ent->d_name[0] == '.') continue;
        char fullcfg[MAX_PATH_LEN];
        snprintf(fullcfg, sizeof(fullcfg), "%s/%s", selected, ent->d_name);
        struct stat st;
        if (stat(fullcfg, &st) != 0 || !S_ISREG(st.st_mode)) continue;
        const char *tgt = target_dir(ent->d_name);
        printf("Archivo encontrado: %s -> ", ent->d_name);
        if (tgt) {
            char dst[MAX_PATH_LEN];
            snprintf(dst, sizeof(dst), "%s%s", tgt, ent->d_name);
            printf("copiando a %s\n", dst);
            if (copy_file(fullcfg, dst) != 0) {
                fprintf(stderr, "Error copiando %s\n", ent->d_name);
            }
        } else {
            printf("ninguna carpeta objetivo.\n");
        }
    }
    closedir(d2);

    // Cleanup
    for (int i = 0; i < count; i++) free(pruebas[i]);

    printf("Configuraciones cargadas.\n");
    return EXIT_SUCCESS;
}