# Flint

![Flint](flint_logo.jpeg)

> **Fire up your workday.**

**Flint** is a fast, dependency-free command-line tool written in C99 designed to be run at the start of your workday. It integrates with modern AI CLI tools (Google **Antigravity CLI**, Anthropic **Claude Code**, OpenAI **ChatGPT Codex**, OpenClaw, and more) across **macOS**, **Linux**, and **Windows**.

When invoked in the morning, Flint:
1. **Presents a morning brief**: Groups recent work by workspace and summarizes what was accomplished across your AI tools.
2. **Suggests a focus for today**: Ranks where work was left unfinished, starting with uncommitted changes and recent commits.
3. **Checks connected tools**: When an MCP-capable host is available, Flint runs a read-only query across connected MCP servers such as Slack to help prioritize the day. Interactive runs defer this check until after the resume picker, so the session list appears immediately.
4. **Resumes active sessions**: Automatically re-opens each workspace in your preferred terminal client, spinning up tabs or windows with your active AI sessions right where you left off.

---

## Supported AI CLI Adapters

Flint is adapter-based: each tool is discovered, resumed, and used for MCP focus independently. No single CLI is required or preferred.

| AI Tool | CLI Binary | Discovery & State Location |
| :--- | :--- | :--- |
| **Antigravity CLI** | `agy` | `~/.gemini/antigravity-cli/brain/` transcripts & logs |
| **Claude Code** | `claude` | `~/.claude/projects/<project>/<session-id>.jsonl` transcripts |
| **ChatGPT Codex** | `codex` | `$CODEX_HOME/sessions/` and `archived_sessions/` rollout files (`.jsonl` / `.jsonl.zst`) |
| **Cline** | `cline` | `~/.cline/data/sessions/` session metadata & messages |
| **OpenCode** | `opencode` | Local OpenCode session API (`opencode api session.list`) |
| **OpenClaw** | `openclaw` | `openclaw sessions --json` session store & `openclaw resume <key>` |

Compressed Codex rollouts (`.jsonl.zst`) are read via `zstd` when it is available on `PATH`.

Claude Code session titles are read from `custom-title` / `ai-title` records, including titles appended near the end of long transcripts, and shown ahead of the prompt preview as `Title — preview`.

### Messaging Clients & MCP Tools

AI chat inside messaging clients (Slack, Microsoft Teams, Discord, WhatsApp, and more) is supported through **connected MCP servers**. MCP focus is optional and works with any supported adapter that exposes a scriptable MCP surface:

| Host | Server discovery | Read-only prompt |
| :--- | :--- | :--- |
| `agy` | `agy mcp list` | `agy -p --output-format json --mode plan` |
| `claude` | `claude mcp list` | `claude -p --output-format json --permission-mode plan` |
| `cline` | `cline config mcp --json` | `cline -p --json` |
| `codex` | `codex mcp list --json` | `codex exec --json --sandbox read-only` |
| `opencode` | `opencode api mcp.list` | `opencode run --agent plan --format json --archived` |
| `openclaw` | `openclaw mcp status --json` | `openclaw agent exec --json` |

By default, Flint uses the host from your most recent session. If that host has no configured MCP servers, it falls back through the other installed adapters. Pin one explicitly with `mcp_host = <name>`; if no host has a connected server, MCP focus is skipped cleanly. Flint checks local MCP configuration first, so unconfigured hosts are skipped without launching their CLIs, and global server lists are queried at most once per run. The core brief, focus ranking, session discovery, and resume features work without any MCP host installed.

On macOS and Linux, MCP host commands are time-limited: server discovery gets 5 seconds per call and the focus prompt gets 15 seconds. If a host stalls, Flint drops the MCP focus and continues with the local brief and resume list instead of waiting indefinitely. Windows runs MCP host commands without a timeout.

OpenCode focus prompts run with `--archived`, so the throwaway session stays out of OpenCode's session lists even if cleanup is interrupted. Flint also skips archived OpenCode sessions during discovery.

In interactive runs, the MCP check starts only after you make a resume selection. The sessions open first and the extra focus items print when the query finishes, so a slow host never delays the picker.

Set `mcp_focus = false` in `~/.config/flint/config` to disable this feature.

---

## Supported Operating Systems & Terminal Clients

Flint automatically detects your running terminal emulator, or allows you to target one via `--terminal`.

| Platform | Primary Terminals |
| :--- | :--- |
| **macOS** | **Apple Terminal**, **iTerm2**, **Ghostty**, **Alacritty**, **Kitty** |
| **Linux** | **GNOME Terminal**, **Alacritty**, **Kitty**, **Konsole** |
| **Windows** | **Windows Terminal** (`wt.exe`), **PowerShell / ConHost**, **Alacritty** |

---

## Prebuilt binaries

GitHub Releases include prebuilt binaries for macOS arm64, Linux x86_64 (dynamic and static), and Windows x86_64, plus a SHA-256 checksums file:

https://github.com/ryanpcmcquen/flint/releases

### Homebrew

```sh
brew install ryanpcmcquen/tap/flint-ai
```

The formula is named `flint-ai` because Homebrew core already has a `flint` formula (the number-theory library). It installs the `flint` binary.

### macOS Gatekeeper warning

The macOS release binary is **unsigned and not notarized**. If macOS blocks it, right-click the binary and choose **Open**, or remove the quarantine attribute:

```sh
xattr -d com.apple.quarantine flint-<version>-macos-arm64
```

Installing through Homebrew avoids this because the formula builds from source.

---

## Building

Flint uses a single, portable polyglot `Makefile` that compiles with **GNU `make`** on macOS and Linux, as well as Microsoft **`nmake`** on Windows (using Clang or MSVC).

### Linux / macOS
```sh
# Release build (O3)
make

# Run unit tests
make test

# Repeatable wall-clock benchmark (5 runs per scenario)
make benchmark

# More runs or JSON output
make benchmark BENCH_ARGS="--runs 10 --json"

# Debug build with symbols
make debug

# AddressSanitizer build
make memdebug

# Clean build artifacts
make clean
```

### Windows (NMAKE)
Open a Developer Command Prompt or PowerShell with `clang` or MSVC in PATH:
```cmd
nmake
```
To run tests on Windows:
```cmd
nmake test
```

---

## Usage

```text
Usage: flint [options]

Options:
  -s, --summary           Display daily summary only (do not launch sessions)
      --json              Output machine-readable JSON (no launch, journal, or MCP query)
  -r, --resume            Automatically resume all active sessions without prompting
      --limit <N>         Resume only the N most recent sessions
  -t, --terminal <name>   Target terminal client (e.g. iterm2, ghostty, apple-terminal,
                          gnome-terminal, alacritty, kitty, windows-terminal)
      --wrapper <name>    Prepend this launcher to every resume command
  -d, --days <N>          Look back N days (default: 1 day / 24 hours)
      --hours <H>         Look back H hours
  -w, --workspace <path>  Filter sessions to specific workspace directory
  -j, --journal           Record daily standup log to markdown Git repository
      --no-journal        Skip the daily journal for this run
      --weekly            Generate and display weekly standup summary
      --monthly           Generate and display monthly standup summary
      --mcp               Query connected MCP tools for today's focus
      --no-mcp            Skip MCP queries for this run
  -c, --config <path>     Path to custom flint configuration file
      --init-config       Generate default ~/.config/flint/config template
  -n, --dry-run           Show commands that would be executed without launching
  -l, --list-terminals    List all supported and detected terminal clients
      completion <shell>  Print shell completions (bash, zsh, fish, powershell)
  -v, --version           Print Flint version
  -h, --help              Print this help menu
```

### Daily Morning Workflow

Simply type `flint` with your morning coffee:

```text
$ flint

  ╔══════════════════════════════════════════════════════════════╗
  ║                          F L I N T                           ║
  ║          Morning Standup Brief & AI Session Manager          ║
  ║                  Monday, November 02, 2026                   ║
  ╚══════════════════════════════════════════════════════════════╝

  Morning Brief
  ────────────────────────────────────────────────────────────
  In the last 24 hours you worked in 2 workspaces across 3 AI sessions using Antigravity CLI, Claude Code.

  flint ~/code/flint
    Claude Code · Refactored the session adapter registry  09:41
    Antigravity CLI · Added cross-platform terminal adapters  09:12
    Git: main · 4 change(s) [2 modified, 0 staged, 2 untracked]

  basque ~/code/basque
    Claude Code · Updated the audio mixer and sprite collisions  08:52

  Focus for today
  ────────────────────────────────────────────────────────────
    1. flint — Finish uncommitted changes in source.json
    2. basque — Pick up: Updated the audio mixer and sprite collisions

  Session details
  ────────────────────────────────────────────────────────────

  [Antigravity CLI] ~/code/flint  (User)
    Last active: 2026-11-02 09:12
    ✓ Added cross-platform terminal adapters
    Resume command: cd "~/code/flint" && agy

  [Claude Code] ~/code/basque  (User)
    Last active: 2026-11-02 08:52
    ✓ Updated the audio mixer and sprite collisions
    Resume command: cd "~/code/basque" && claude

  ────────────────────────────────────────────────────────────

  Select sessions to resume:

    1. [Antigravity CLI] ~/code/flint — Added cross-platform terminal adapters
    2. [Claude Code] ~/code/basque — Updated the audio mixer and sprite collisions

  Enter numbers/ranges (e.g. 1,3-4), 'a' for all, 'n' for none [a]:
```

Type numbers or ranges to choose exactly which sessions to resume, `a` for all, or `n` to skip. Pressing **Enter** selects all. Use `-r` to resume all without prompting, or `--limit N` to cap the list to the N most recent sessions.

Sessions that are already open are still listed and marked `(running)`; selecting one explicitly reopens it. On macOS and Linux, a running session only counts as open when its own session id appears in the tool's process, so one open session no longer hides every other session in the same workspace.

### JSON output

Use `--json` for scripting and integrations:

```sh
flint --json --days 7
```

This emits a single JSON document containing:

- Flint version and generation timestamp
- Lookback window and resume mode
- Workspace groups with git state
- Sessions, resume commands, and running state
- Ranked focus items

`--json` skips the banner, journal writing, session launching, and MCP focus queries, so it stays fast and read-only. Pass `--mcp` alongside `--json` if you want connected-tool priorities included.

### Shell completions

Generate completions for your shell:

```sh
# bash
flint completion bash > ~/.local/share/bash-completion/completions/flint

# zsh
flint completion zsh > "${fpath[1]}/_flint"

# fish
flint completion fish > ~/.config/fish/completions/flint.fish

# PowerShell
flint completion powershell | Out-String | Invoke-Expression
```

The completion scripts cover all options, terminal names, workspace paths, and the `completion` subcommand.

### Man page

A roff man page is included at `man/flint.1`:

```sh
man ./man/flint.1
```

The Homebrew formula installs it as `flint(1)` automatically.

### Daily Standup Log & Journal

Flint records the daily standup summary automatically whenever sessions were active:

```text
$ flint
  ✓ Daily standup logged to ~/notes/flint-journal/daily/2026-11-02.md
```

Pass `--no-journal` to skip it for one run, or set `auto_journal = false` in the config file to turn it off globally. Dry runs (`-n`) and days with no sessions are skipped automatically; `-j` / `--journal` forces a write even then.

Use `--weekly` to compile the last 7 daily logs into a weekly summary, or `--monthly` for the last 30.

The journal repository is configured with `journal_repo` in the config file (default: `~/notes/flint-journal`). Flint also writes and updates a `README.md` index linking the daily, weekly, and monthly logs. If the journal directory is a Git repository, each run commits the updated log and pushes when a remote is configured.

### Configuration

Flint reads `~/.config/flint/config` (or `~/.flintrc`). Run `flint --init-config` to create a template.

Global configuration keys:

| Key | Default | Description |
| :--- | :--- | :--- |
| `terminal` | (auto) | Preferred terminal client |
| `resume_mode` | `user` | `user`, `all`, or `agent` |
| `journal_repo` | `~/notes/flint-journal` | Markdown journal / work-log repository |
| `lookback_hours` | `24` | Hours to look back for sessions |
| `open_in_tabs` | `true` | Open resumes in tabs; `false` opens new windows |
| `auto_journal` | `true` | Auto-record daily log |
| `mcp_focus` | `true` | Query connected MCP tools for focus |
| `mcp_host` | `auto` | MCP host: `auto`, `agy`, `claude`, `cline`, `codex`, `opencode`, or `openclaw` |

MCP focus queries are enabled by default. Disable them globally with `mcp_focus = false`, or per run with `--no-mcp`. In `auto` mode Flint follows your most recent session, then falls back through the other installed adapters. Set `mcp_host` to pin one host. Flint only queries when the selected host reports at least one connected MCP server, and the query is read-only. Any priorities returned by the connected tools are merged into the ranked "Focus for today" list, and connected messaging clients such as Slack or Microsoft Teams are covered automatically through their MCP servers.

### Full Configuration File Format

The `[tool]` sections of `~/.config/flint/config` (friendly aliases such as `[antigravity]`, `[openai]`, `[open-code]` are accepted):

```ini
# Global MCP selection: auto follows the most recent session
mcp_focus = true
mcp_host = auto

[agy]
wrapper =
model =
effort =

[claude]
wrapper =
model =
effort =

[codex]
wrapper =
model =
effort =

[cline]
wrapper =
model =
effort =

[opencode]
wrapper =
model =
effort =

[openclaw]
wrapper =
model =
effort =
```

- `wrapper` — launcher binary prepended to the resume command (e.g. `graperoot`); blank means run the raw CLI. The CLI flag `--wrapper <name>` overrides this for every tool at runtime.
- `model` / `effort` — optional model and effort flags passed to the AI CLI. Both are blank by default so resume keeps the model and effort saved in the session.

---

## Architecture & Project Structure

```text
flint/
├── Makefile                 # Polyglot cross-platform Makefile (GNU make + Windows nmake)
├── README.md                # Documentation & quick start guide
├── tests/
│   └── test_flint.c         # Unit test suite for parser, filesystem & terminals
└── source/
    ├── flint.h              # Core data types (session_t, options_t)
    ├── flint.c              # CLI parsing, banner display & standup orchestration
    ├── ai/                  # AI tool adapters
    │   ├── ai_adapter.h     # Adapter interface
    │   ├── antigravity.c    # Antigravity CLI integration
    │   ├── claude.c         # Claude Code integration
    │   ├── cline.c          # Cline session store integration
    │   ├── codex.c          # OpenAI Codex CLI integration
    │   ├── mcp.c / mcp.h    # Per-CLI MCP host bridge & read-only focus query
    │   ├── opencode.c       # OpenCode local API integration
    │   └── openclaw.c       # OpenClaw CLI session store & resume integration
    ├── brief/               # Grouped morning brief & ranked focus
    │   └── brief.c / brief.h
    ├── terminal/            # Terminal launchers & window/tab orchestration
    │   ├── terminal.h       # Terminal adapter interface
    │   ├── terminal.c       # Master registry & detection logic
    │   ├── macos.c          # Apple Terminal, iTerm2, Ghostty, Alacritty, Kitty
    │   ├── linux.c          # GNOME Terminal, Alacritty, Kitty, Konsole
    │   └── windows.c        # Windows Terminal (wt), PowerShell, Alacritty
    └── util/                # Dependency-free C99 utility libraries
        ├── exec.h / exec.c  # Shell capture, command detection & quoting
        ├── fs.h / fs.c      # Cross-platform filesystem & path utilities
        └── json.h / json.c  # Fast, safe JSON & JSONL tokenizer
```

### Adding a New AI CLI Adapter
Implement the `ai_adapter_t` interface in `source/ai/`:
```c
typedef struct ai_adapter {
    const char *name;
    const char *cli_binary;
    bool (*is_available)(void);
    int (*discover_sessions)(const flint_config_t *cfg, int lookback_hours,
                             session_list_t *list);
} ai_adapter_t;
```

### Adding a New Terminal Client
Implement the `terminal_adapter_t` interface in `source/terminal/`:
```c
typedef struct terminal_adapter {
    const char *id;
    const char *display_name;
    const char *os;
    bool (*is_available)(void);
    int (*launch_session)(const session_t *session, bool dry_run, bool open_in_tabs);
} terminal_adapter_t;
```

---
