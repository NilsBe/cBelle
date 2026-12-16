// The functions of <unistd.h> and <fcntl.h> (lib/include/unistd.h, fcntl.h) in cBelle: open, read, write, lseek,
// close, dup, unlink and getcwd over the handles of console.c (con_file_open ...) where it has them (CON_FILES: the
// PC and WebAssembly); on the boards each gives -1. A file descriptor is the handle of console.c, 0, 1 and 2 are
// standard input, output and error output on every target. The header makes open ... names of these functions
// (un_open ...), so the declarations of the C library in console.c of Linux stay as they are. The names of the
// parameters and locals begin with un_: in cBelle a local may not have the name of a global of the program.

// the handle of console.c for the descriptor un_fd
int un_handle(int un_fd) {
#ifdef CON_FILES
    if (un_fd >= 0 && un_fd <= 2) return con_file_std(un_fd);
#endif
    return un_fd;
}

// the file un_name opened, un_flags: O_RDONLY, O_WRONLY or O_RDWR, with O_CREAT (made if it is not there), O_TRUNC
// (emptied), O_APPEND (the place at its end once, not before each write); the mode of a new file behind them is left
// out (rw-rw-rw- less the umask on Linux and macOS): its descriptor, -1 (errno ENOENT) if it cannot be opened
int un_open(const char *un_name, int un_flags, ...) {
#ifdef CON_FILES
    int un_how = 1;
    if ((un_flags & 3) == 1)
        un_how = 2;
    else if ((un_flags & 3) == 2)
        un_how = 3;
    if (un_flags & 0x200)
        un_how = un_how | 4;
    else if (un_flags & 0x40)
        un_how = un_how | 8;
    int un_h = con_file_open(un_name, un_how);
    if (un_h == -1) {
        errno = 2;
        return -1;
    }
    if (un_flags & 0x400) con_file_seek(un_h, 0, 2);
    return un_h;
#else
    errno = 2;
    return -1;
#endif
}

// up to un_n bytes of un_fd into un_buf: how many came (0 at its end), -1 on an error
int un_read(int un_fd, void *un_buf, int un_n) {
#ifdef CON_FILES
    int un_got = con_file_read(un_handle(un_fd), (char *)un_buf, un_n);
    if (un_got < 0) errno = 9;
    return un_got;
#else
    errno = 9;
    return -1;
#endif
}

// the un_n bytes at un_buf into un_fd: how many went, -1 on an error
int un_write(int un_fd, const void *un_buf, int un_n) {
#ifdef CON_FILES
    int un_went = con_file_write(un_handle(un_fd), (const char *)un_buf, un_n);
    if (un_went < 0) errno = 9;
    return un_went;
#else
    if (un_fd == 1 || un_fd == 2) {
        for (int un_i = 0; un_i < un_n; un_i++) put_char(((const char *)un_buf)[un_i]);
        return un_n;
    }
    errno = 9;
    return -1;
#endif
}

// the place in un_fd un_offset bytes from its start (SEEK_SET), the place now (SEEK_CUR) or its end (SEEK_END): the
// new place, -1 on an error
int un_lseek(int un_fd, int un_offset, int un_whence) {
#ifdef CON_FILES
    int un_place = con_file_seek(un_handle(un_fd), un_offset, un_whence);
    if (un_place < 0) errno = 29;
    return un_place;
#else
    errno = 29;
    return -1;
#endif
}

// un_fd closed: 0, -1 on an error (0, 1 and 2 stay open)
int un_close(int un_fd) {
    if (un_fd >= 0 && un_fd <= 2) return 0;
#ifdef CON_FILES
    if (con_file_close(un_fd) == 0) return 0;
#endif
    errno = 9;
    return -1;
}

// a second descriptor of the file un_fd: -1 if there is none (WebAssembly has none)
int un_dup(int un_fd) {
#ifdef CON_FILES
    int un_h = con_file_dup(un_handle(un_fd));
    if (un_h != -1) return un_h;
#endif
    errno = 9;
    return -1;
}

// the file un_name deleted: 0, -1 if it cannot be
int un_unlink(const char *un_name) {
#ifdef CON_FILES
    if (con_file_remove(un_name) == 0) return 0;
#endif
    errno = 2;
    return -1;
}

// the current folder into un_buf (un_n bytes with the 0): un_buf, NULL if it does not fit (errno ERANGE)
char *un_getcwd(char *un_buf, int un_n) {
#ifdef CON_FILES
    if (con_file_cwd(un_buf, un_n) == 0) return un_buf;
#endif
    errno = 34;
    return 0;
}

// creat of <fcntl.h>: open for writing, the file made new or emptied
int un_creat(const char *un_name, int un_mode) {
    return un_open(un_name, 0x241, un_mode);     // O_WRONLY | O_CREAT | O_TRUNC
}
