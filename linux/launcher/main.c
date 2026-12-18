#define _XOPEN_SOURCE 700

#include "payload.h"

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

enum backend { BACKEND_GTK, BACKEND_LAYER };
enum session { SESSION_UNKNOWN, SESSION_X11, SESSION_WAYLAND };
static volatile sig_atomic_t child_pid;

/*
 * The same ELF runs on every desktop; #ifdef cannot tell which session opened
 * it. Match complete freedesktop session tokens (e.g. ubuntu:GNOME), then
 * let the frontend verify the compositor protocol. Add new desktops here,
 * not to the Rust simulation.
 */
static bool has_token(const char *value, const char *token) {
    if (!value) return false;
    const size_t length = strlen(token);
    for (const char *p = value; *p;) {
        p += strspn(p, ":; ,\t");
        const size_t n = strcspn(p, ":; ,\t");
        if (n == length && strncasecmp(p, token, n) == 0) return true;
        p += n;
    }
    return false;
}

static const char *desktop_name(void) {
    const char *vars[] = {getenv("XDG_CURRENT_DESKTOP"), getenv("XDG_SESSION_DESKTOP"),
                          getenv("DESKTOP_SESSION")};
    const char *names[] = {"COSMIC", "KDE", "Plasma", "GNOME", "XFCE", "MATE", "Cinnamon", "X-Cinnamon", "LXQt", "Hyprland"};
    const char *labels[] = {"COSMIC", "KDE", "KDE", "GNOME", "XFCE", "MATE", "Cinnamon", "Cinnamon", "LXQt", "Hyprland"};
    for (size_t i = 0; i < sizeof(vars) / sizeof(vars[0]); ++i) {
        for (size_t j = 0; j < sizeof(names) / sizeof(names[0]); ++j) {
            if (has_token(vars[i], names[j])) return labels[j];
        }
    }
    return "generic";
}

static bool env_nonempty(const char *name) {
    const char *value = getenv(name);
    return value && *value;
}

static enum session session_type(void) {
    const char *s = getenv("XDG_SESSION_TYPE");
    if (s && strcasecmp(s, "x11") == 0) return SESSION_X11;
    if (s && strcasecmp(s, "wayland") == 0) return SESSION_WAYLAND;
    if (env_nonempty("WAYLAND_DISPLAY")) return SESSION_WAYLAND;
    if (env_nonempty("DISPLAY")) return SESSION_X11;
    return SESSION_UNKNOWN;
}

static const char *session_name(enum session s) {
    return s == SESSION_WAYLAND ? "wayland" : s == SESSION_X11 ? "x11" : "unknown";
}

static int join_path(char *out, size_t capacity, const char *parent, const char *name) {
    const int n = snprintf(out, capacity, "%s/%s", parent, name);
    if (n < 0 || (size_t)n >= capacity) {
        errno = ENAMETOOLONG;
        return -1;
    }
    return 0;
}

static int create_bundle_at(char *out, const char *directory) {
    if (!directory || directory[0] != '/') {
        errno = EINVAL;
        return -1;
    }
    if (join_path(out, PATH_MAX, directory, "digi-friends.XXXXXX") < 0) return -1;
    return mkdtemp(out) ? 0 : -1;
}

static int create_bundle(char *out) {
    const char *override = getenv("XDG_CACHE_HOME");
    const char *home = getenv("HOME");
    char home_cache[PATH_MAX];
    // Cache is preferable to /tmp: some systems mount /tmp noexec, which also
    // blocks loading the extracted .so. mkdtemp keeps the directory private.
    if (override && override[0] == '/') {
        if (mkdir(override, 0700) == 0 || errno == EEXIST) {
            if (create_bundle_at(out, override) == 0) return 0;
        }
    }
    if (home && home[0] == '/' && join_path(home_cache, sizeof(home_cache), home, ".cache") == 0) {
        if (mkdir(home_cache, 0700) == 0 || errno == EEXIST) {
            if (create_bundle_at(out, home_cache) == 0) return 0;
        }
    }
    if (create_bundle_at(out, getenv("TMPDIR")) == 0) return 0;
    return create_bundle_at(out, "/tmp");
}

static int unpack(const char *root) {
    char path[PATH_MAX];
    for (size_t i = 0; i < digi_payload_count; ++i) {
        const struct digi_file *file = &digi_payload[i];
        if (join_path(path, sizeof(path), root, file->path) < 0) return -1;
        // Only compile-time manifest paths are used; every directory and file
        // is created inside this newly owned mode-0700 bundle.
        for (char *p = path + strlen(root) + 1; (p = strchr(p, '/')); ++p) {
            *p = '\0';
            if (mkdir(path, 0700) < 0 && errno != EEXIST) return -1;
            *p = '/';
        }
        const int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
        if (fd < 0) return -1;
        size_t offset = 0;
        while (offset < file->size) {
            const ssize_t written = write(fd, file->bytes + offset, file->size - offset);
            if (written < 0 && errno == EINTR) continue;
            if (written <= 0) {
                const int error = written == 0 ? EIO : errno;
                close(fd);
                errno = error;
                return -1;
            }
            offset += (size_t)written;
        }
        if (close(fd) < 0) return -1;
    }
    return 0;
}

static int remove_bundle_entry(const char *path, const struct stat *st, int kind,
                               struct FTW *walk) {
    (void)st;
    (void)kind;
    (void)walk;
    return remove(path);
}

static void forward_signal(int signum) {
    const int saved = errno;
    if (child_pid > 0) kill((pid_t)child_pid, signum);
    errno = saved;
}

static int run_backend(const char *root, enum backend backend, enum session session, bool smoke) {
    char script[PATH_MAX];
    if (join_path(script, sizeof(script), root, "bootstrap.py") < 0) return 74;
    fflush(NULL);
    const pid_t child = fork();
    if (child < 0) {
        perror("DigiFriends: fork");
        return 74;
    }
    if (child == 0) {
        const char *gdk = backend == BACKEND_LAYER ? "wayland" :
                          session == SESSION_WAYLAND ? "wayland,x11" :
                          session == SESSION_X11 ? "x11" : NULL;
        if (gdk && setenv("GDK_BACKEND", gdk, 1) < 0) _exit(74);
        unsetenv("PYTHONPATH");
        unsetenv("PYTHONHOME");
        // Ignore Python environment/user-site overrides, but preserve the
        // private script directory so the two embedded modules can import.
        char *args[] = {"python3", "-E", "-s", "-B", script,
                        backend == BACKEND_LAYER ? "layer" : "gtk",
                        smoke ? "--smoke" : NULL, NULL};
        if (access("/usr/bin/python3", X_OK) == 0) execv("/usr/bin/python3", args);
        else execvp("python3", args);
        perror("DigiFriends: Python 3");
        _exit(127);
    }

    child_pid = child;
    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno == EINTR) continue;
        perror("DigiFriends: waitpid");
        child_pid = 0;
        return 74;
    }
    child_pid = 0;
    return WIFEXITED(status) ? WEXITSTATUS(status) :
           WIFSIGNALED(status) ? 128 + WTERMSIG(status) : 74;
}

/*
 * GTK can still show a setup message when its Python bindings are absent.
 * Load GTK on demand; the ELF remains usable for --diagnose without it.
 */
static bool show_native_error(const char *message) {
    void *gtk = dlopen("libgtk-3.so.0", RTLD_NOW | RTLD_LOCAL);
    if (!gtk) return false;
    int (*init)(int *, char ***) = (int (*)(int *, char ***))dlsym(gtk, "gtk_init_check");
    void *(*create)(void *, int, int, int, const char *, ...) =
        (void *(*)(void *, int, int, int, const char *, ...))dlsym(gtk, "gtk_message_dialog_new");
    void (*title)(void *, const char *) = (void (*)(void *, const char *))dlsym(gtk, "gtk_window_set_title");
    int (*run)(void *) = (int (*)(void *))dlsym(gtk, "gtk_dialog_run");
    void (*destroy)(void *) = (void (*)(void *))dlsym(gtk, "gtk_widget_destroy");
    if (!init || !create || !title || !run || !destroy || !init(NULL, NULL)) {
        dlclose(gtk);
        return false;
    }
    enum { GTK_MESSAGE_ERROR_VALUE = 3, GTK_BUTTONS_CLOSE_VALUE = 2 };
    void *dialog = create(NULL, 0, GTK_MESSAGE_ERROR_VALUE, GTK_BUTTONS_CLOSE_VALUE, "%s", message);
    title(dialog, "DigiFriends");
    run(dialog);
    destroy(dialog);
    // GTK can register global callbacks. The launcher exits immediately;
    // leave the library loaded until then.
    return true;
}

static void report_dependencies(bool interactive) {
    const char *message = "O DigiFriends não pôde abrir porque faltam dependências.\n"
                          "Confira Python 3, GTK 3, PyGObject e Pycairo na sua distribuição.\n"
                          "Depois de instalar as dependências, abra o executável de novo.";
    fprintf(stderr, "DigiFriends: %s\n", message);
    if (!interactive || show_native_error(message)) return;

    // If GTK itself is unavailable, use an already-installed native notifier
    // where possible. Never invoke a shell, install anything or need network.
    const pid_t notifier = fork();
    if (notifier == 0) {
        execlp("kdialog", "kdialog", "--title", "DigiFriends", "--error", message, (char *)NULL);
        if (env_nonempty("DISPLAY"))
            execlp("xmessage", "xmessage", "-title", "DigiFriends", "-center", message, (char *)NULL);
        _exit(127);
    }
    if (notifier > 0) {
        int status;
        child_pid = notifier;
        while (waitpid(notifier, &status, 0) < 0 && errno == EINTR) {}
        child_pid = 0;
    }
}

int main(int argc, char **argv) {
    enum session session = session_type();
    const char *desktop = desktop_name();
    enum backend backend = session == SESSION_WAYLAND &&
        (strcmp(desktop, "COSMIC") == 0 || strcmp(desktop, "KDE") == 0) ? BACKEND_LAYER : BACKEND_GTK;
    bool diagnostic = false, smoke = false, forced_layer = false;
    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0) {
            puts("DigiFriends | Linux\n"
                 "Uso: digi-friends [--diagnose] [--smoke] [--backend=gtk|layer]\n"
                 "Sem opções, seleciona automaticamente a interface da sessão gráfica.");
            return 0;
        }
        if (strcmp(arg, "--diagnose") == 0) diagnostic = true;
        else if (strcmp(arg, "--smoke") == 0) smoke = true;
        else if (strcmp(arg, "--backend=gtk") == 0) { backend = BACKEND_GTK; forced_layer = false; }
        else if (strcmp(arg, "--backend=layer") == 0) { backend = BACKEND_LAYER; forced_layer = true; }
        else {
            fprintf(stderr, "DigiFriends: opção desconhecida: %s\n", arg);
            return 64;
        }
    }
    if (diagnostic) {
        printf("desktop=%s\nsession=%s\nbackend=%s\n",
               desktop, session_name(session), backend == BACKEND_LAYER ? (forced_layer ? "layer" : "layer (fallback: gtk)") : "gtk");
        return 0;
    }
    if (session == SESSION_UNKNOWN && !env_nonempty("DISPLAY") && !env_nonempty("WAYLAND_DISPLAY")) {
        fputs("DigiFriends: abra o executável em uma sessão gráfica X11 ou Wayland.\n", stderr);
        return 78;
    }
    char directory[PATH_MAX];
    if (create_bundle(directory) < 0) {
        perror("DigiFriends: diretório de execução");
        return 74;
    }
    int result = 74;
    if (unpack(directory) < 0) {
        perror("DigiFriends: preparar arquivos internos");
    } else {
        struct sigaction action = {.sa_handler = forward_signal};
        sigemptyset(&action.sa_mask);
        sigaction(SIGTERM, &action, NULL);
        sigaction(SIGINT, &action, NULL);
        sigaction(SIGHUP, &action, NULL);
        result = run_backend(directory, backend, session, smoke);
        // 78 means the compositor or the optional layer-shell/indicator libs
        // are missing. Don't hide unrelated application failures by retrying.
        if (backend == BACKEND_LAYER && result == 78 && !forced_layer)
            result = run_backend(directory, BACKEND_GTK, session, smoke);
    }
    if (nftw(directory, remove_bundle_entry, 8, FTW_DEPTH | FTW_PHYS) < 0)
        perror("DigiFriends: limpar arquivos temporários");
    if (result == 69 || result == 127) report_dependencies(!smoke);
    return result;
}
