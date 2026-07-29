#ifndef MATCHING_SERVICE_H
#define MATCHING_SERVICE_H

#include "common.h"
#include "resume.h"
#include "job_requirement.h"

/* ---------------------------------------------------------
 * Matching Service — the classification stage.
 *
 * Per the project's current scope, classification is done with
 * cosine similarity + a fixed threshold (no KNN/SVM yet — that is
 * intentionally deferred to a later milestone).
 * --------------------------------------------------------- */

#define DEFAULT_MATCH_THRESHOLD 0.05

/* Compute resume->match_score via cosine similarity against the
 * job's keyword vector, and set resume->shortlisted using
 * `threshold`. Returns SUCCESS or ERROR_INVALID_INPUT. */
error_t matching_service_score_resume(Resume *resume, const JobRequirement *job,
                                       double threshold);

/* Convenience: run matching_service_score_resume() over every
 * resume in the array. */
error_t matching_service_score_all(Resume **resumes, size_t count,
                                    const JobRequirement *job, double threshold);

#endif /* MATCHING_SERVICE_H */
