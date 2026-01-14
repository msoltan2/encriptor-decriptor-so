#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <string.h>
#include <time.h>

#define MAX_WORD 256


void generate_permutation(int *p, int n) {
    for (int i = 0; i < n; i++)
        p[i] = i;

    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = p[i];
        p[i] = p[j];
        p[j] = tmp;
    }
}

int read_word(char *buf, int size, int *pos, char *word) {
    int i = 0;

    while (*pos < size && (buf[*pos] == ' ' || buf[*pos] == '\n'))
        (*pos)++;

    if (*pos >= size)
        return 0;

    while (*pos < size && buf[*pos] != ' ' && buf[*pos] != '\n')
        word[i++] = buf[(*pos)++];

    word[i] = '\0';
    return i;
}

int read_int(char *buf, int *pos) {
    int val = 0;

    while (buf[*pos] == ' ' || buf[*pos] == '\n')
        (*pos)++;

    while (buf[*pos] >= '0' && buf[*pos] <= '9') {
        val = val * 10 + (buf[*pos] - '0');
        (*pos)++;
    }
    return val;
}


int main(int argc, char *argv[]) {

    if (argc == 2) {
        int fd = open(argv[1], O_RDONLY);
        struct stat st;
        fstat(fd, &st);

        char *data = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);

        FILE *out = fopen("output.enc", "w");
        FILE *perm = fopen("output.perm", "w");

        char word[MAX_WORD];
        int pos = 0;

        while (read_word(data, st.st_size, &pos, word)) {
            pid_t pid = fork();

            if (pid == 0) {
                srand(time(NULL) ^ getpid());

                int n = strlen(word);
                int p[n];
                char enc[n + 1];

                generate_permutation(p, n);

                for (int i = 0; i < n; i++)
                    enc[i] = word[p[i]];
                enc[n] = '\0';

                fprintf(out, "%s ", enc);

                fprintf(perm, "%d ", n);
                for (int i = 0; i < n; i++)
                    fprintf(perm, "%d ", p[i]);
                fprintf(perm, "\n");

                exit(0);
            }
        }

        while (wait(NULL) > 0);

        munmap(data, st.st_size);
        close(fd);
        fclose(out);
        fclose(perm);
    }

    else if (argc == 3) {
        int fd_enc = open(argv[1], O_RDONLY);
        int fd_perm = open(argv[2], O_RDONLY);

        struct stat st_enc, st_perm;
        fstat(fd_enc, &st_enc);
        fstat(fd_perm, &st_perm);

        char *enc = mmap(NULL, st_enc.st_size, PROT_READ, MAP_PRIVATE, fd_enc, 0);
        char *perm = mmap(NULL, st_perm.st_size, PROT_READ, MAP_PRIVATE, fd_perm, 0);

        FILE *out = fopen("output.dec", "w");

        int pos_enc = 0;
        int pos_perm = 0;
        char word[MAX_WORD];

        while (read_word(enc, st_enc.st_size, &pos_enc, word)) {
            int len = read_int(perm, &pos_perm);

            int p[len];
            for (int i = 0; i < len; i++)
                p[i] = read_int(perm, &pos_perm);

            char dec[len + 1];
            for (int i = 0; i < len; i++)
                dec[p[i]] = word[i];

            dec[len] = '\0';
            fprintf(out, "%s ", dec);
        }

        munmap(enc, st_enc.st_size);
        munmap(perm, st_perm.st_size);
        close(fd_enc);
        close(fd_perm);
        fclose(out);
    }

    else {
        fprintf(stderr,
            "Utilizare:\n"
            "  %s input.txt\n"
            "  %s output.enc output.perm\n",
            argv[0], argv[0]);
        return 1;
    }

    return 0;
}
