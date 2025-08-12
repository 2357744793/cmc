#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "uart.h"
#include "lpuart.h"

#include "fileno.h"

#undef errno
extern int errno;

/* _exit: Terminate the program */
void
_exit(int status)
{
    (void)status; // Ignore the status parameter
    while (1) {
        __asm__("nop"); // Infinite loop with a no-op
    }
}

/* _sbrk: Allocate memory for the heap */
void *
_sbrk(int incr)
{
    extern char __end__; // Defined by the linker script (end of BSS section)
    static char *heap_end = &__end__; // Current heap pointer
    char *prev_heap_end;

    prev_heap_end = heap_end;
    heap_end += incr;

    // Optional: Add a check for heap overflow (e.g., against stack or memory
    // limit)
    return (void *)prev_heap_end;
}

int
_open(const char *path, int flags)
{
    if (strcmp(path, "/printer") == 0) {
        return PRINTER_FILENO;
    } else if (strcmp(path, "/eeprom") == 0) {
        return EEPROM_FILENO;
    }
    return -1;
}

/* _write: Write to a file descriptor (e.g., for printf) */
int
_write(int file, char *ptr, int len)
{
    int i;
    int len_w = 0;
    switch (file) {
    case STDOUT_FILENO:
        for (i = 0; i < len; ++i) {
            LPUart_SendData(M0P_LPUART0, ptr[i]);
        }
        len_w = len;
        break;
    case PRINTER_FILENO:
        for (i = 0; i < len; ++i) {
            Uart_SendDataPoll(M0P_UART0, ptr[i]);
        }
        len_w = len;
        break;
    }
    return len_w;
}

/* _read: Read from a file descriptor */
int
_read(int file, char *ptr, int len)
{
    (void)file; // Ignore file descriptor (assume stdin)
    // Example: Read from UART (replace with your hardware-specific code)
    int i;
    for (i = 0; i < len; i++) {
        // ptr[i] = uart_getc();  // Replace with your UART receive function
        if (ptr[i] == '\n') { // Stop at newline (optional)
            break;
        }
    }
    return i; // Return number of bytes "read"
}

/* _lseek: Set file offset (not typically used in embedded) */
off_t
_lseek(int file, off_t offset, int whence)
{
    (void)file; // Ignore parameters
    (void)offset;
    (void)whence;
    errno = ENOSYS; // Function not implemented
    return (off_t)-1; // Indicate failure
}

/* _close: Close a file descriptor (not typically used in embedded) */
int
_close(int file)
{
    (void)file;
    errno = ENOSYS; // Function not implemented
    return -1; // Indicate failure
}

/* _fstat: Get file status (stub for newlib) */
int
_fstat(int file, struct stat *st)
{
    (void)file;
    st->st_mode = S_IFCHR; // Pretend it's a character device (e.g., console)
    return 0; // Success
}

/* _isatty: Check if file descriptor is a terminal */
int
_isatty(int file)
{
    (void)file;
    return 1; // Pretend all descriptors are terminals (for stdout/stderr)
}

/* _kill: Send signal (not applicable in bare-metal) */
int
_kill(int pid, int sig)
{
    (void)pid;
    (void)sig;
    errno = ENOSYS; // Function not implemented
    return -1; // Indicate failure
}

/* _getpid: Get process ID (not applicable in bare-metal) */
int
_getpid(void)
{
    return 1; // Single process, return a dummy PID
}
