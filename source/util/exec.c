#include "exec.h"
#include <string.h>

#ifdef _WIN32
  #define popen _popen
  #define pclose _pclose
#else
  #include <errno.h>
  #include <poll.h>
  #include <signal.h>
  #include <sys/types.h>
  #include <sys/wait.h>
  #include <time.h>
  #include <unistd.h>
#endif

char *exec_capture(const char *cmd) {
    if (!cmd || cmd[0] == '\0') return NULL;

    size_t wrapped_size = strlen(cmd) + 16;
    char *wrapped = (char *)malloc(wrapped_size);
    if (!wrapped) return NULL;

#ifdef _WIN32
    snprintf(wrapped, wrapped_size, "%s 2>nul", cmd);
#else
    snprintf(wrapped, wrapped_size, "%s 2>/dev/null", cmd);
#endif

    FILE *pipe = popen(wrapped, "r");
    free(wrapped);
    if (!pipe) return NULL;

    size_t capacity = 16384;
    size_t length = 0;
    char *buffer = (char *)malloc(capacity);
    if (!buffer) {
        pclose(pipe);
        return NULL;
    }

    size_t read;
    while ((read = fread(buffer + length, 1, capacity - length - 1, pipe)) > 0) {
        length += read;
        if (length + 1 >= capacity) {
            size_t new_capacity = capacity * 2;
            char *grown = (char *)realloc(buffer, new_capacity);
            if (!grown) {
                free(buffer);
                pclose(pipe);
                return NULL;
            }
            buffer = grown;
            capacity = new_capacity;
        }
    }

    buffer[length] = '\0';
    pclose(pipe);
    return buffer;
}

#ifndef _WIN32
static long long exec_monotonic_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return (long long)ts.tv_sec * 1000 + (long long)(ts.tv_nsec / 1000000);
}
#endif

char *exec_capture_timeout_partial(const char *cmd, int timeout_seconds,
                                   bool *timed_out_flag) {
    if (timed_out_flag) *timed_out_flag = false;
#ifdef _WIN32
    (void)timeout_seconds;
    return exec_capture(cmd);
#else
    if (!cmd || cmd[0] == '\0') return NULL;
    if (timeout_seconds <= 0) return exec_capture(cmd);

    size_t wrapped_size = strlen(cmd) + 16;
    char *wrapped = (char *)malloc(wrapped_size);
    if (!wrapped) return NULL;
    snprintf(wrapped, wrapped_size, "%s 2>/dev/null", cmd);

    int fds[2];
    if (pipe(fds) != 0) {
        free(wrapped);
        return NULL;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(fds[0]);
        close(fds[1]);
        free(wrapped);
        return NULL;
    }

    if (pid == 0) {
        /* Own process group so a timeout stops the whole command tree. */
        setpgid(0, 0);
        close(fds[0]);
        dup2(fds[1], STDOUT_FILENO);
        dup2(fds[1], STDERR_FILENO);
        close(fds[1]);
        execl("/bin/sh", "sh", "-c", wrapped, (char *)NULL);
        _exit(127);
    }

    /* Also set the group in the parent to close the fork/setpgid race. */
    setpgid(pid, pid);

    free(wrapped);
    close(fds[1]);

    size_t capacity = 16384;
    size_t length = 0;
    char *buffer = (char *)malloc(capacity);
    if (!buffer) {
        kill(-pid, SIGKILL);
        waitpid(pid, NULL, 0);
        close(fds[0]);
        return NULL;
    }

    long long deadline = exec_monotonic_ms() + (long long)timeout_seconds * 1000;
    bool timed_out = false;

    for (;;) {
        long long now = exec_monotonic_ms();
        if (now >= deadline) {
            timed_out = true;
            break;
        }

        struct pollfd pfd;
        pfd.fd = fds[0];
        pfd.events = POLLIN;
        pfd.revents = 0;

        int ready = poll(&pfd, 1, (int)(deadline - now));
        if (ready < 0) {
            if (errno == EINTR) continue;
            timed_out = true;
            break;
        }
        if (ready == 0) {
            timed_out = true;
            break;
        }

        if (length + 1 >= capacity) {
            size_t new_capacity = capacity * 2;
            char *grown = (char *)realloc(buffer, new_capacity);
            if (!grown) {
                timed_out = true;
                break;
            }
            buffer = grown;
            capacity = new_capacity;
        }

        ssize_t got = read(fds[0], buffer + length, capacity - length - 1);
        if (got < 0) {
            if (errno == EINTR) continue;
            timed_out = true;
            break;
        }
        if (got == 0) break;
        length += (size_t)got;
    }

    close(fds[0]);
    if (timed_out) kill(-pid, SIGKILL);
    waitpid(pid, NULL, 0);

    if (timed_out && timed_out_flag) *timed_out_flag = true;

    buffer[length] = '\0';
    return buffer;
#endif
}

char *exec_capture_timeout(const char *cmd, int timeout_seconds) {
    bool timed_out = false;
    char *out = exec_capture_timeout_partial(cmd, timeout_seconds, &timed_out);
    if (timed_out) {
        free(out);
        return NULL;
    }
    return out;
}

bool exec_command_exists(const char *name) {
    if (!name || name[0] == '\0') return false;

    char cmd[256];
#ifdef _WIN32
    snprintf(cmd, sizeof(cmd), "where %s >nul 2>&1", name);
#else
    snprintf(cmd, sizeof(cmd), "command -v %s >/dev/null 2>&1", name);
#endif
    return system(cmd) == 0;
}

void exec_shell_quote(const char *in, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!in) return;

    size_t w = 0;
#ifdef _WIN32
    if (w + 1 < out_size) out[w++] = '"';
    for (const char *p = in; *p && w + 2 < out_size; p++) {
        if (*p == '"') {
            if (w + 2 >= out_size) break;
            out[w++] = '\\';
        }
        out[w++] = *p;
    }
    if (w + 1 < out_size) out[w++] = '"';
#else
    if (w + 1 < out_size) out[w++] = '\'';
    for (const char *p = in; *p && w + 5 < out_size; p++) {
        if (*p == '\'') {
            memcpy(out + w, "'\\''", 4);
            w += 4;
        } else {
            out[w++] = *p;
        }
    }
    if (w + 2 < out_size) out[w++] = '\'';
#endif
    out[w] = '\0';
}
