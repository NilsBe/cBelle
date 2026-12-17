// getchar, putchar, puts and FILE of <stdio.h> (lib/include/stdio.h) over the console of the target: get_char and
// put_char of console.c, the files by the handles of console.c (con_file_open ...) where it has them (CON_FILES). The
// names of the parameters begin with sd_: in cBelle a local may not have the name of a global of the program that
// includes this file.

// the next byte of the input, -1 (EOF) at its end
int getchar() {
    return con_get_char();
}

// the byte sd_c to the output; sd_c
int putchar(int sd_c) {
    con_put_char(sd_c);
    return sd_c;
}

// the text sd_s and a line end; not negative
int puts(const char *sd_s) {
    con_println(sd_s);
    return 0;
}

// ---------- FILE: files, stdin, stdout and stderr ----------
//
// A FILE of fopen is a file of the PC by a handle of console.c (con_file_open ... where it defines CON_FILES: Windows,
// Linux, macOS, WebAssembly); the boards have stdin, stdout and stderr (the console), fopen gives NULL there. Reading
// goes through a buffer of SD_BUF bytes; writing goes into the file at once, so nothing waits for fclose or the end of
// the program (fflush has nothing to do). No text mode: "\n" stays one byte, also on Windows ("b" makes no difference).

#ifdef CON_FILES
#define SD_FILES 16
#else
#define SD_FILES 3
#endif
#define SD_BUF 512

// the place in a file (fseek, ftell): a long, an int where long would have 64 bits (Linux and macOS of 64 bits:
// cbelle has long only where it has 32)
#if !defined(_WIN32) && (defined(__x86_64__) || defined(__aarch64__))
#define SD_LONG int
#else
#define SD_LONG long
#endif

struct sd_file {
    int sd_handle;  // the handle of con_file_open
    int sd_how;     // 0: free; 1 to read, 2 to write, 16 each write at the end ("a"); stdin, stdout, stderr: 0 too
    int sd_eof;     // 1: a read came to the end (feof)
    int sd_error;   // 1: a read or a write went wrong (ferror)
    int sd_back;    // the byte of ungetc plus 1; 0: none
    int sd_at;      // the next byte in sd_buf
    int sd_len;     // the bytes read into sd_buf
    char sd_buf[SD_BUF];
};
typedef struct sd_file FILE;

// stdin, stdout, stderr and the files of fopen (FOPEN_MAX together)
FILE sd_files[SD_FILES];
FILE *sd_to = 0;    // the FILE of fprintf

// 0, 1 or 2 for stdin, stdout and stderr; -1 for a file
int sd_std(FILE *sd_f) {
    int sd_i = sd_f - sd_files;
    if (sd_i >= 0 && sd_i < 3) return sd_i;
    return -1;
}

// the bytes read ahead are given back to the file (before a write and a seek): its place is where the reader is
void sd_drop(FILE *sd_f) {
#ifdef CON_FILES
    int sd_left = sd_f->sd_len - sd_f->sd_at;
    if (sd_f->sd_back) sd_left++;
    if (sd_left > 0) con_fd_seek(sd_f->sd_handle, -sd_left, 1);
#endif
    sd_f->sd_at = 0;
    sd_f->sd_len = 0;
    sd_f->sd_back = 0;
}

// the sd_n bytes at sd_s into sd_f: how many went
int sd_write(FILE *sd_f, const char *sd_s, int sd_n) {
    int sd_i = sd_std(sd_f), sd_done = 0;
    if (sd_i == 0 || (sd_i < 0 && !(sd_f->sd_how & 2))) {
        sd_f->sd_error = 1;
        return 0;
    }
#ifdef CON_FILES
    int sd_h = 0;
    if (sd_i > 0)
        sd_h = con_fd_std(sd_i);
    else {
        sd_drop(sd_f);
        sd_h = sd_f->sd_handle;
        if (sd_f->sd_how & 16) con_fd_seek(sd_h, 0, 2);
    }
    while (sd_done < sd_n) {
        int sd_w = con_fd_write(sd_h, sd_s + sd_done, sd_n - sd_done);
        if (sd_w <= 0) {
            sd_f->sd_error = 1;
            break;
        }
        sd_done = sd_done + sd_w;
    }
#else
    while (sd_done < sd_n) {
        con_put_char(sd_s[sd_done]);
        sd_done++;
    }
#endif
    return sd_done;
}

// the buffer of sd_f filled from the file: 1, 0 at its end or on an error
int sd_fill(FILE *sd_f) {
    sd_f->sd_at = 0;
    sd_f->sd_len = 0;
#ifdef CON_FILES
    int sd_n = con_fd_read(sd_f->sd_handle, sd_f->sd_buf, SD_BUF);
    if (sd_n > 0) {
        sd_f->sd_len = sd_n;
        return 1;
    }
    if (sd_n < 0)
        sd_f->sd_error = 1;
    else
        sd_f->sd_eof = 1;
#endif
    return 0;
}

// the free FILE sd_f for the handle sd_h: sd_f
FILE *sd_take(FILE *sd_f, int sd_h, int sd_how) {
    sd_f->sd_handle = sd_h;
    sd_f->sd_how = sd_how;
    sd_f->sd_eof = 0;
    sd_f->sd_error = 0;
    sd_f->sd_back = 0;
    sd_f->sd_at = 0;
    sd_f->sd_len = 0;
    return sd_f;
}

// the file sd_name opened: "r" to read, "w" to write (new, or emptied), "a" to write at its end; with "+" to read and
// write ("r+", "w+", "a+"); a "b" makes no difference. NULL if it cannot be opened (errno ENOENT) or FOPEN_MAX files
// are open
FILE *fopen(const char *sd_name, const char *sd_mode) {
#ifdef CON_FILES
    int sd_how = 0, sd_con = 0;
    if (sd_mode[0] == 'r') {
        sd_how = 1;
        sd_con = 1;
    } else if (sd_mode[0] == 'w') {
        sd_how = 2;
        sd_con = 6;
    } else if (sd_mode[0] == 'a') {
        sd_how = 18;
        sd_con = 10;
    } else
        return 0;
    for (int sd_k = 1; sd_mode[sd_k] != 0; sd_k++)
        if (sd_mode[sd_k] == '+') {
            sd_how = sd_how | 3;
            sd_con = sd_con | 3;
        }
    for (int sd_i = 3; sd_i < SD_FILES; sd_i++) {
        FILE *sd_f = &sd_files[sd_i];
        if (sd_f->sd_how == 0) {
            int sd_h = con_fd_open(sd_name, sd_con);
            if (sd_h == -1) break;
            return sd_take(sd_f, sd_h, sd_how);
        }
    }
#endif
    errno = 2;
    return 0;
}

// the descriptor sd_fd of open (unistd.h) as a FILE, sd_mode as for fopen ("w" does not empty the file): NULL if
// FOPEN_MAX files are open; 0, 1 and 2 give stdin, stdout and stderr
FILE *fdopen(int sd_fd, const char *sd_mode) {
    if (sd_fd >= 0 && sd_fd <= 2) return &sd_files[sd_fd];
#ifdef CON_FILES
    int sd_how = 1;
    if (sd_mode[0] == 'w') sd_how = 2;
    if (sd_mode[0] == 'a') sd_how = 18;
    for (int sd_k = 1; sd_mode[sd_k] != 0; sd_k++)
        if (sd_mode[sd_k] == '+') sd_how = sd_how | 3;
    for (int sd_i = 3; sd_i < SD_FILES; sd_i++) {
        if (sd_files[sd_i].sd_how == 0) return sd_take(&sd_files[sd_i], sd_fd, sd_how);
    }
#endif
    errno = 24;
    return 0;
}

// the descriptor of sd_f (as open gives it): 0, 1 and 2 for stdin, stdout and stderr
int fileno(FILE *sd_f) {
    int sd_i = sd_std(sd_f);
    if (sd_i >= 0) return sd_i;
    return sd_f->sd_handle;
}

// sd_f closed (stdin, stdout and stderr stay open): 0, EOF on an error
int fclose(FILE *sd_f) {
    if (sd_std(sd_f) >= 0) return 0;
    if (sd_f->sd_how == 0) return -1;
    sd_f->sd_how = 0;
#ifdef CON_FILES
    if (con_fd_close(sd_f->sd_handle) != 0) return -1;
#endif
    return 0;
}

// what waits for sd_f (NULL: every FILE) written: nothing waits, writing goes into the file at once; 0
int fflush(void *sd_f) {
    return 0;
}

// the next byte of sd_f (0 to 255), EOF at its end or on an error
int fgetc(FILE *sd_f) {
    int sd_c = 0;
    if (sd_f->sd_back) {
        sd_c = sd_f->sd_back - 1;
        sd_f->sd_back = 0;
        return sd_c;
    }
    int sd_i = sd_std(sd_f);
    if (sd_i == 0) {
        sd_c = con_get_char();
        if (sd_c < 0) sd_f->sd_eof = 1;
        return sd_c;
    }
    if (sd_i > 0 || !(sd_f->sd_how & 1)) {
        sd_f->sd_error = 1;
        return -1;
    }
    if (sd_f->sd_at == sd_f->sd_len && !sd_fill(sd_f)) return -1;
    sd_c = sd_f->sd_buf[sd_f->sd_at];
    sd_f->sd_at++;
    return sd_c;
}

int getc(FILE *sd_f) {
    return fgetc(sd_f);
}

// the byte sd_c back into sd_f: the next fgetc gives it (one byte); sd_c, EOF for EOF
int ungetc(int sd_c, FILE *sd_f) {
    if (sd_c < 0) return -1;
    sd_f->sd_back = (sd_c & 255) + 1;
    sd_f->sd_eof = 0;
    return sd_c & 255;
}

// a line of sd_f into sd_s, its "\n" too, at most sd_n - 1 bytes and a 0 behind them: sd_s, NULL at the end of the
// file before a byte came
char *fgets(char *sd_s, int sd_n, FILE *sd_f) {
    int sd_k = 0;
    if (sd_n <= 0) return 0;
    while (sd_k < sd_n - 1) {
        int sd_c = fgetc(sd_f);
        if (sd_c < 0) break;
        sd_s[sd_k] = sd_c;
        sd_k++;
        if (sd_c == '\n') break;
    }
    if (sd_k == 0) return 0;
    sd_s[sd_k] = 0;
    return sd_s;
}

// sd_count things of sd_size bytes of sd_f into sd_p: how many came whole
size_t fread(void *sd_p, size_t sd_size, size_t sd_count, FILE *sd_f) {
    char *sd_d = (char *)sd_p;
    int sd_want = (int)(sd_size * sd_count), sd_got = 0;
    if (sd_want <= 0) return 0;
    if (sd_std(sd_f) < 0 && (sd_f->sd_how & 1) && !sd_f->sd_back) {
        while (sd_got < sd_want) {
            int sd_n = sd_f->sd_len - sd_f->sd_at;
            if (sd_n > 0) {
                if (sd_n > sd_want - sd_got) sd_n = sd_want - sd_got;
                for (int sd_k = 0; sd_k < sd_n; sd_k++) sd_d[sd_got + sd_k] = sd_f->sd_buf[sd_f->sd_at + sd_k];
                sd_f->sd_at = sd_f->sd_at + sd_n;
                sd_got = sd_got + sd_n;
            }
#ifdef CON_FILES
            else if (sd_want - sd_got >= SD_BUF) {
                // much at once: past the buffer
                sd_n = con_fd_read(sd_f->sd_handle, sd_d + sd_got, sd_want - sd_got);
                if (sd_n <= 0) {
                    if (sd_n < 0)
                        sd_f->sd_error = 1;
                    else
                        sd_f->sd_eof = 1;
                    break;
                }
                sd_got = sd_got + sd_n;
            }
#endif
            else if (!sd_fill(sd_f))
                break;
        }
    } else {
        while (sd_got < sd_want) {
            int sd_c = fgetc(sd_f);
            if (sd_c < 0) break;
            sd_d[sd_got] = sd_c;
            sd_got++;
        }
    }
    return (unsigned)sd_got / sd_size;
}

// sd_count things of sd_size bytes at sd_p into sd_f: how many went whole
size_t fwrite(const void *sd_p, size_t sd_size, size_t sd_count, FILE *sd_f) {
    int sd_n = (int)(sd_size * sd_count);
    if (sd_n <= 0) return 0;
    return (unsigned)sd_write(sd_f, (const char *)sd_p, sd_n) / sd_size;
}

// the byte sd_c into sd_f: sd_c (0 to 255), EOF on an error
int fputc(int sd_c, FILE *sd_f) {
    char sd_b = sd_c;
    if (sd_write(sd_f, &sd_b, 1) != 1) return -1;
    return sd_c & 255;
}

int putc(int sd_c, FILE *sd_f) {
    return fputc(sd_c, sd_f);
}

// the text sd_s into sd_f (without a line end): not negative, EOF on an error
int fputs(const char *sd_s, FILE *sd_f) {
    int sd_n = 0;
    while (sd_s[sd_n] != 0) sd_n++;
    if (sd_write(sd_f, sd_s, sd_n) != sd_n) return -1;
    return 0;
}

// a piece of the text of fprintf into sd_to
void sd_out(const char *sd_s, int sd_n) {
    sd_write(sd_to, sd_s, sd_n);
}

// printf into sd_f
int vfprintf(FILE *sd_f, const char *sd_format, va_list sd_ap) {
    sd_to = sd_f;
    pf_out = sd_out;
    pf_into = 0;
    int sd_n = pf_format(sd_format, sd_ap);
    if (pf_used > 0) pf_flush();
    pf_out = 0;
    return sd_n;
}

int fprintf(FILE *sd_f, const char *sd_format, ...) {
    va_list sd_ap;
    va_start(sd_ap, sd_format);
    int sd_n = vfprintf(sd_f, sd_format, sd_ap);
    va_end(sd_ap);
    return sd_n;
}

// the place in sd_f sd_offset bytes from its start (SEEK_SET), from the place now (SEEK_CUR) or from its end
// (SEEK_END); what ungetc gave back is gone: 0, -1 on an error (stdin, stdout and stderr have no place)
int fseek(FILE *sd_f, SD_LONG sd_offset, int sd_whence) {
    if (sd_std(sd_f) >= 0 || sd_f->sd_how == 0) return -1;
#ifdef CON_FILES
    if (sd_whence == 1) {
        sd_offset = sd_offset - (sd_f->sd_len - sd_f->sd_at);
        if (sd_f->sd_back) sd_offset--;
    }
    sd_f->sd_at = 0;
    sd_f->sd_len = 0;
    sd_f->sd_back = 0;
    if (con_fd_seek(sd_f->sd_handle, sd_offset, sd_whence) < 0) return -1;
    sd_f->sd_eof = 0;
    return 0;
#else
    return -1;
#endif
}

// the place in sd_f (the bytes from its start), -1 on an error
SD_LONG ftell(FILE *sd_f) {
    if (sd_std(sd_f) >= 0 || sd_f->sd_how == 0) return -1;
#ifdef CON_FILES
    int sd_p = con_fd_seek(sd_f->sd_handle, 0, 1);
    if (sd_p < 0) return -1;
    sd_p = sd_p - (sd_f->sd_len - sd_f->sd_at);
    if (sd_f->sd_back) sd_p--;
    return sd_p;
#else
    return -1;
#endif
}

// back to the start of sd_f, its error forgotten
void rewind(FILE *sd_f) {
    fseek(sd_f, 0, 0);
    sd_f->sd_error = 0;
}

// 1 when a read of sd_f came to its end
int feof(FILE *sd_f) {
    return sd_f->sd_eof;
}

// 1 when a read or a write of sd_f went wrong
int ferror(FILE *sd_f) {
    return sd_f->sd_error;
}

// the end and the error of sd_f forgotten
void clearerr(FILE *sd_f) {
    sd_f->sd_eof = 0;
    sd_f->sd_error = 0;
}

// the buffer of sd_f: cBelle keeps its own (writing goes out at once); 0
int setvbuf(FILE *sd_f, char *sd_buffer, int sd_mode, size_t sd_size) {
    return 0;
}

void setbuf(FILE *sd_f, char *sd_buffer) {
}

// the file sd_name deleted: 0, -1 if it cannot be (on the boards always -1)
int remove(const char *sd_name) {
#ifdef CON_FILES
    return con_file_remove(sd_name);
#else
    return -1;
#endif
}

// the file sd_old under the name sd_new (one there before is replaced): 0, -1 if it cannot be (on the boards always -1)
int rename(const char *sd_old, const char *sd_new) {
#ifdef CON_FILES
    return con_file_rename(sd_old, sd_new);
#else
    return -1;
#endif
}

// fgetpos and fsetpos: the place of ftell, as fseek takes it
typedef SD_LONG fpos_t;

int fgetpos(FILE *sd_f, fpos_t *sd_pos) {
    *sd_pos = ftell(sd_f);
    if (*sd_pos < 0) return -1;
    return 0;
}

int fsetpos(FILE *sd_f, const fpos_t *sd_pos) {
    return fseek(sd_f, *sd_pos, 0);
}
