// LD_PRELOAD shim for Claude's sandbox: /dev/shm is 62.5 MB there, Dolphin's memory arena needs 64.25 MB
// (SIGBUS when touching past the tmpfs limit). Redirects shm_open/shm_unlink to $SHM_SHIM_DIR (default
// /tmp/shm_shim). Preload it into both Dolphin and the dolphin_memory_engine process so they meet.
// Build: gcc -shared -fPIC -O2 -o shm_shim.so shm_shim.c
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static void shim_path(const char* name, char* out, size_t n) {
    const char* dir = getenv("SHM_SHIM_DIR");
    if (!dir) dir = "/tmp/shm_shim";
    mkdir(dir, 0700);
    while (*name == '/') name++;
    snprintf(out, n, "%s/%s", dir, name);
}

int shm_open(const char* name, int flags, mode_t mode) {
    char p[512];
    shim_path(name, p, sizeof(p));
    return open(p, flags | O_CLOEXEC, mode);
}

int shm_unlink(const char* name) {
    char p[512];
    shim_path(name, p, sizeof(p));
    return unlink(p);
}
