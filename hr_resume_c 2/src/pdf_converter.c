#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/wait.h>
#include "pdf_converter.h"

int pdf_converter_is_pdf(const char *file_path) {
    if (!file_path) {
        return 0;
    }
    size_t len = strlen(file_path);
    if (len < 4) {
        return 0;
    }
    const char *ext = file_path + (len - 4);
    return (tolower((unsigned char)ext[0]) == '.' &&
            tolower((unsigned char)ext[1]) == 'p' &&
            tolower((unsigned char)ext[2]) == 'd' &&
            tolower((unsigned char)ext[3]) == 'f');
}

/* Very small safety check: reject paths containing a double-quote or a
 * backtick/dollar sign, since the path is interpolated into a shell
 * command below. This is not a general-purpose shell-escaping routine —
 * it is deliberately conservative for a controlled, file-based batch
 * pipeline where paths come from a known resume directory, not
 * untrusted user input. */
static int path_is_shell_safe(const char *path) {
    for (const char *p = path; *p; p++) {
        if (*p == '"' || *p == '`' || *p == '$' || *p == '\\') {
            return 0;
        }
    }
    return 1;
}

static int pdftotext_is_installed(void) {
    int status = system("command -v pdftotext > /dev/null 2>&1");
    return (status == 0);
}

error_t pdf_converter_to_text(const char *pdf_path, const char *out_txt_path) {
    if (!pdf_path || !out_txt_path || pdf_path[0] == '\0' || out_txt_path[0] == '\0') {
        return ERROR_INVALID_INPUT;
    }

    if (!path_is_shell_safe(pdf_path) || !path_is_shell_safe(out_txt_path)) {
        fprintf(stderr, "[PdfConverter] Rejected path with unsafe characters: %s\n", pdf_path);
        return ERROR_INVALID_INPUT;
    }

    if (!pdftotext_is_installed()) {
        fprintf(stderr, "[PdfConverter] 'pdftotext' not found on PATH. "
                        "Install poppler-utils (see pdf_converter.h) and try again.\n");
        return ERROR_FILE_NOT_FOUND;
    }

    FILE *check = fopen(pdf_path, "rb");
    if (!check) {
        return ERROR_FILE_NOT_FOUND;
    }
    fclose(check);

    char command[MAX_PATH_LEN * 2 + 64];
    int written = snprintf(command, sizeof(command),
                            "pdftotext -layout \"%s\" \"%s\" 2>/dev/null",
                            pdf_path, out_txt_path);
    if (written < 0 || (size_t)written >= sizeof(command)) {
        fprintf(stderr, "[PdfConverter] File path too long for conversion buffer.\n");
        return ERROR_INVALID_INPUT;
    }

    int status = system(command);
    if (status == -1) {
        return ERROR_PARSE_FAILURE;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        return SUCCESS;
    }

    fprintf(stderr, "[PdfConverter] pdftotext exited with a non-zero status for '%s'\n", pdf_path);
    return ERROR_PARSE_FAILURE;
}
