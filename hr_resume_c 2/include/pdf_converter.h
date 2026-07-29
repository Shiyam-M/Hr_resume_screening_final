#ifndef PDF_CONVERTER_H
#define PDF_CONVERTER_H

#include "common.h"

/* ---------------------------------------------------------
 * PDF -> plain text conversion.
 *
 * Rather than writing a PDF parser from scratch (a large,
 * error-prone undertaking with no direct benefit over a proven
 * tool), this module shells out to the widely available
 * `pdftotext` command-line utility (part of the poppler-utils
 * package) and reads its output back in. This mirrors how many
 * real-world "file handling" pipelines are built: use a trusted
 * external tool for format conversion, keep your own code
 * focused on the domain logic (word frequency, TF-IDF, matching).
 *
 * Prerequisite (install once per machine):
 *   sudo apt install poppler-utils      (Debian/Ubuntu)
 *   sudo yum install poppler-utils      (RHEL/CentOS)
 * --------------------------------------------------------- */

/* Returns 1 if `file_path` ends in ".pdf" (case-insensitive), 0 otherwise. */
int pdf_converter_is_pdf(const char *file_path);

/* Convert `pdf_path` to a plain-text file at `out_txt_path` using
 * `pdftotext -layout`. Returns:
 *   SUCCESS              - conversion succeeded, out_txt_path now exists
 *   ERROR_INVALID_INPUT  - a NULL/empty argument was passed
 *   ERROR_FILE_NOT_FOUND - pdftotext itself is not installed, or the
 *                          source PDF could not be opened
 *   ERROR_PARSE_FAILURE  - pdftotext ran but exited with an error status
 */
error_t pdf_converter_to_text(const char *pdf_path, const char *out_txt_path);

#endif /* PDF_CONVERTER_H */
