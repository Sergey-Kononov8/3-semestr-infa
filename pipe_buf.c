//A6 Экпприментальный размер буфера pipe
//Определить размер буфера, выполняемого ОС для pipe. Использовать факт, что запись в
//заполненный pipe, блокирует процесс; дополнительно подтвердить ёмкость через неблокирующий 
//write-end и EAGAIN. Вывести ёмкость буфера и PIPE_BUF.
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/wait.h>
#include <signal.h>
#include <string.h>

int is_atomic(size_t size) {
    if (size == 0) return 1;
    
    int fd[2];
    if (pipe(fd) == -1) { perror("pipe"); exit(EXIT_FAILURE); }

    pid_t p1 = fork();
    if (p1 == 0) {
        signal(SIGPIPE, SIG_IGN); close(fd[0]);
        char *buf = malloc(size); memset(buf, 'A', size);
        for (int i = 0; i < 100; i++) {
            if (write(fd[1], buf, size) != (ssize_t)size) break;
        }
        free(buf); exit(0);
    }

    pid_t p2 = fork();
    if (p2 == 0) {
        signal(SIGPIPE, SIG_IGN); close(fd[0]);
        char *buf = malloc(size); memset(buf, 'B', size);
        for (int i = 0; i < 100; i++) {
            if (write(fd[1], buf, size) != (ssize_t)size) break;
        }
        free(buf); exit(0);
    }

    close(fd[1]); 
    char *read_buf = malloc(size);
    int is_mixed = 0;
    ssize_t n;
    int total_read = 0;

    while ((n = read(fd[0], read_buf, size)) > 0) {
        total_read += n;
        int has_a = 0, has_b = 0;
        
        for (int i = 0; i < n; i++) {
            if (read_buf[i] == 'A') has_a = 1;
            if (read_buf[i] == 'B') has_b = 1;
        }

        if (has_a && has_b) {
            is_mixed = 1; break; 
        }
    }

    kill(p1, SIGKILL); kill(p2, SIGKILL);
    waitpid(p1, NULL, 0); waitpid(p2, NULL, 0);
    
    close(fd[0]); free(read_buf);
    return !is_mixed;
}

int main() {
    int data_pipe[2], res_cap_pipe[2], res_pb_pipe[2];
    
    if (pipe(data_pipe) == -1 || pipe(res_cap_pipe) == -1 || pipe(res_pb_pipe) == -1) {
        perror("pipe"); exit(EXIT_FAILURE);
    }

    long long cap_blocking = 0;
    long long cap_nonblocking = 0;
    long long pipe_buf_val = 0;

    pid_t pid1 = fork();
    if (pid1 == 0) {
        close(res_cap_pipe[0]);
        close(res_pb_pipe[0]);
        close(res_pb_pipe[1]);
        close(data_pipe[0]); 
        signal(SIGPIPE, SIG_IGN);
        
        char byte = 'A';
        long long count = 0;
        
        while (write(data_pipe[1], &byte, 1) == 1) {
            count++;
        }
        
        write(res_cap_pipe[1], &count, sizeof(count));
        close(res_cap_pipe[1]);
        exit(EXIT_SUCCESS);
    }

    pid_t pid2 = fork();
    if (pid2 == 0) {
        close(res_cap_pipe[0]);
        close(res_cap_pipe[1]); 
        close(res_pb_pipe[0]);
        close(data_pipe[0]);
        close(data_pipe[1]); 
        
        size_t low = 1, high = 65536, pb = 0;
        while (low <= high) {
            size_t mid = low + (high - low) / 2;
            if (is_atomic(mid)) {
                pb = mid; 
                low = mid + 1;
            } else {
                high = mid - 1; 
            }
        }
        long long val = pb;
        write(res_pb_pipe[1], &val, sizeof(val));
        close(res_pb_pipe[1]);
        exit(EXIT_SUCCESS);
    }

    close(data_pipe[1]); // Родитель не пишет
    close(res_cap_pipe[1]); 
    close(res_pb_pipe[1]); 
    int confirm_pipe[2];
    if (pipe(confirm_pipe) == -1) { perror("pipe"); exit(EXIT_FAILURE); }
    
    int flags = fcntl(confirm_pipe[1], F_GETFL, 0);
    fcntl(confirm_pipe[1], F_SETFL, flags | O_NONBLOCK);

    char byte = 'A';
    while (1) {
        ssize_t res = write(confirm_pipe[1], &byte, 1);
        if (res == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
        } else {
            cap_nonblocking++;
        }
    }
    close(confirm_pipe[0]); close(confirm_pipe[1]);

    sleep(1); 
    
    close(data_pipe[0]); 

    read(res_cap_pipe[0], &cap_blocking, sizeof(cap_blocking));
    read(res_pb_pipe[0], &pipe_buf_val, sizeof(pipe_buf_val));
    
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    printf("Ёмкость буфера: %lld байт\n", cap_nonblocking);
    printf("PIPE_BUF: %lld байт\n", pipe_buf_val);

    return 0;
}
