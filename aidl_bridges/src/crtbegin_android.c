#include <stddef.h>

extern int main(int argc, char **argv, char **envp);

typedef void (*init_fn)(void);
extern init_fn __preinit_array_start[] __attribute__((weak));
extern init_fn __preinit_array_end[] __attribute__((weak));
extern init_fn __init_array_start[] __attribute__((weak));
extern init_fn __init_array_end[] __attribute__((weak));
extern init_fn __fini_array_start[] __attribute__((weak));
extern init_fn __fini_array_end[] __attribute__((weak));

struct structors {
    init_fn *preinit_array;
    init_fn *init_array;
    init_fn *fini_array;
};

extern void __libc_init(void *raw_args, void (*onexit)(void),
                        int (*slingshot)(int, char **, char **),
                        struct structors const *const structors) __attribute__((noreturn));

void *__dso_handle __attribute__((visibility("hidden"))) = &__dso_handle;

__attribute__((used)) static void _start_main(void *raw_args) {
    struct structors s = {
        .preinit_array = __preinit_array_start,
        .init_array = __init_array_start,
        .fini_array = __fini_array_start,
    };
    __libc_init(raw_args, NULL, main, &s);
}

__attribute__((naked)) void _start(void) {
    __asm__ volatile(
        "mov x0, sp\n"
        "bl _start_main\n"
    );
}
