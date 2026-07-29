#ifndef COMMON_H
#define COMMON_H

/* ---------------------------------------------------------
 * Central error enum, shared by every module.
 * --------------------------------------------------------- */
typedef enum {
    SUCCESS = 0,
    ERROR_INVALID_INPUT,
    ERROR_MEMORY,
    ERROR_FILE_NOT_FOUND,
    ERROR_PARSE_FAILURE,
    ERROR_NOT_FOUND
} error_t;

#define MAX_WORD_LEN     64
#define MAX_LINE_LEN     1024
#define MAX_PATH_LEN     260
#define TOP_N_KEYWORDS   15

#endif /* COMMON_H */
