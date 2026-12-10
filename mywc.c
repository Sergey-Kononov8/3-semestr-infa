#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <time.h>
#include <ctype.h>
#include <sys/select.h>

double time_diff(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Использование: %s <программа> [аргументы...]\n", argv[0]);
        return 1;
    }

    struct timespec t1, t2;
    struct rusage usage;
    int status;
    
    int fd_out[2];
    int fd_err[2];

    if (pipe(fd_out) < 0 || pipe(fd_err) < 0) {
        perror("pipe");
        return 1;
    }

    clock_gettime(CLOCK_MONOTONIC, &t1);

    pid_t p = fork();                       

    if (p < 0) {
        perror("fork");
        return 1;
    }

    if (p == 0) {
        close(fd_out[0]); 
        close(fd_err[0]);
        
        dup2(fd_out[1], 1); 
        dup2(fd_err[1], 2);
        
        close(fd_out[1]);
        close(fd_err[1]);
        
        execvp(argv[1], &argv[1]);
        perror("execvp");
        _exit(1);
    }

    close(fd_out[1]); 
    close(fd_err[1]);

    long bytes_out = 0, bytes_err = 0; 
    long words = 0, lines = 0;        
    
    char buf[4096];
    ssize_t n;
    int in_words = 0;

    fd_set read_fds;
    int max_fd = (fd_out[0] > fd_err[0]) ? fd_out[0] : fd_err[0];
    int open_pipes = 2;

    while (open_pipes > 0) {
        FD_ZERO(&read_fds);
        FD_SET(fd_out[0], &read_fds);
        FD_SET(fd_err[0], &read_fds);

        if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) < 0) {
            perror("select");
            break;
        }

        if (FD_ISSET(fd_out[0], &read_fds)) {
            n = read(fd_out[0], buf, sizeof(buf));
            if (n > 0) {
                bytes_out += n; 
                for (int i = 0; i < n; i++) {
                    if (buf[i] == '\n') lines++;
                    if (isspace(buf[i])) in_words = 0;
                    else if (!in_words++) words++;
                }
            } else if (n == 0) {
                close(fd_out[0]);
                open_pipes--;
            }
        }

        if (FD_ISSET(fd_err[0], &read_fds)) {
            n = read(fd_err[0], buf, sizeof(buf));
            if (n > 0) {
                bytes_err += n; 
                for (int i = 0; i < n; i++) {
                    if (buf[i] == '\n') lines++;
                    if (isspace(buf[i])) in_words = 0;
                    else if (!in_words++) words++;
                }
            } else if (n == 0) {
                close(fd_err[0]);
                open_pipes--;
            }
        }
    }
    
    if (wait4(p, &status, 0, &usage) < 0) {
        perror("wait4");
        return 1;
    }

    clock_gettime(CLOCK_MONOTONIC, &t2);

    double real_time = time_diff(t1, t2);
    double user_time = usage.ru_utime.tv_sec + usage.ru_utime.tv_usec / 1000000.0;
    double sys_time  = usage.ru_stime.tv_sec + usage.ru_stime.tv_usec / 1000000.0;

    printf ("Байт (stdout): %ld\n", bytes_out);
    printf ("Байт (stderr): %ld\n", bytes_err);
    printf ("Всего байт: %ld\n", bytes_out + bytes_err);
    
    printf ("Слов: %ld, Линий: %ld\n", words, lines);
    printf ("Реальное время (Real): %.3f s\n", real_time);
    printf ("User (пользователь): %.3f s\n", user_time);
    printf ("Sys (система): %.3f s\n", sys_time);
    
    if (WIFEXITED(status)) {
        printf ("Завершение : нормальное : %d\n", WEXITSTATUS(status));
    } else {
        printf ("Завершение : сигналом убит : %d\n", WTERMSIG(status));
    }
    
    return 0;
}