#ifndef FLINT_UTIL_EXEC_H
#define FLINT_UTIL_EXEC_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

/* Run a shell command and capture its stdout. Free the result with free(). */
char *exec_capture(const char *cmd);

/* Like exec_capture(), but give up after timeout_seconds. Returns NULL on
 * timeout or if the command cannot be started. */
char *exec_capture_timeout(const char *cmd, int timeout_seconds);

/* Like exec_capture_timeout(), but keeps whatever output arrived before the
 * deadline and sets *timed_out. Useful for cleaning up after a stalled child. */
char *exec_capture_timeout_partial(const char *cmd, int timeout_seconds,
                                   bool *timed_out);

/* Check whether a command is available on PATH. */
bool exec_command_exists(const char *name);

/* Quote a string so it can be embedded in a shell command. */
void exec_shell_quote(const char *in, char *out, size_t out_size);

#endif
