/* ipassignator_recursive.c */
#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>

#define MAX_IP_LEN    64
#define MAX_PATH_LEN 1024
#define MODULE_COUNT   4

static const char *module_paths[MODULE_COUNT] = {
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

/** Replace lines starting with key in filepath with key+ip */
int replace_ips_in_file(const char *filepath, const char *key, const char *ip) {
    char tmpfile[MAX_PATH_LEN];
    snprintf(tmpfile, sizeof(tmpfile), "%s.tmp", filepath);

    FILE *fin  = fopen(filepath, "r");
    FILE *fout = fopen(tmpfile, "w");
    if (!fin || !fout) {
        fprintf(stderr, "Error opening %s or %s: %s\n",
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
        fprintf(stderr, "Error renaming %s to %s: %s\n",
                tmpfile, filepath, strerror(errno));
        return -1;
    }
    printf("Updated: %s\n", filepath);
    return 0;
}

/** Recursively traverse directories starting at 'dir', processing *.config files */
void traverse_and_process(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) {
        fprintf(stderr, "Cannot open directory %s: %s\n", dir, strerror(errno));
        return;
    }
    struct dirent *ent;
    while ((ent = readdir(d))) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
            continue;
        char path[MAX_PATH_LEN];
        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);
        struct stat st;
        if (stat(path, &st) != 0) {
            continue;
        }
        if (S_ISDIR(st.st_mode)) {
            traverse_and_process(path);
        } else if (S_ISREG(st.st_mode)) {
            size_t n = strlen(ent->d_name);
            if (n > 7 && strcmp(ent->d_name + n - 7, ".config") == 0) {
                for (int k = 0; k < MODULE_COUNT; k++) {
                    replace_ips_in_file(path, keys[k], ips[k]);
                }
            }
        }
    }
    closedir(d);
}

int main(void) {
    printf("=== IP Asignator Recursivo ===\n");
    // 1) Ask for IPs for each module
    for (int i = 0; i < MODULE_COUNT; i++) {
        printf("IP para %s: ", keys[i] + 3);
        if (!fgets(ips[i], sizeof(ips[i]), stdin)) {
            fprintf(stderr, "Error reading IP for %s\n", keys[i]);
            return EXIT_FAILURE;
        }
        ips[i][strcspn(ips[i], "\r\n")] = '\0';
    }

    // 2) Process configs in module directories
    for (int i = 0; i < MODULE_COUNT; i++) {
        printf("Processing module directory: %s\n", module_paths[i]);
        traverse_and_process(module_paths[i]);
    }

    // 3) Process configs in current directory and subdirectories
    printf("Processing current directory tree...\n");
    traverse_and_process(".");

    printf("¡Listo! Todas las configuraciones fueron actualizadas.\n");
    return EXIT_SUCCESS;
}