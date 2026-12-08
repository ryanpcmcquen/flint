#ifndef FLINT_PROC_H
#define FLINT_PROC_H

#include "../flint.h"

/* Check if an AI CLI tool is already running. When session_id is provided,
 * only a process whose command line contains that id counts as running;
 * otherwise the check falls back to the workspace. */
bool proc_is_session_running(const char *tool_cmd, const char *workspace_path,
                             const char *session_id);

#endif
