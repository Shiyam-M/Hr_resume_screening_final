#ifndef SHORTLIST_SERVICE_H
#define SHORTLIST_SERVICE_H

#include "common.h"
#include "resume.h"

/* ---------------------------------------------------------
 * Shortlist Service — ranks scored resumes and writes the
 * final report.
 * --------------------------------------------------------- */

/* Sort `resumes` in place by match_score, descending. */
void shortlist_service_rank(Resume **resumes, size_t count);

/* Print a shortlist report to stdout: rank, candidate, score,
 * shortlisted/not. `resumes` should already be ranked. */
void shortlist_service_print_report(Resume **resumes, size_t count);

/* Write the same report to a file. Returns SUCCESS or
 * ERROR_FILE_NOT_FOUND if the file can't be created. */
error_t shortlist_service_save_report(Resume **resumes, size_t count, const char *out_path);

#endif /* SHORTLIST_SERVICE_H */
