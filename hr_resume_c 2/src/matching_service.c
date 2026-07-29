#include "matching_service.h"
#include "cosine_similarity.h"

error_t matching_service_score_resume(Resume *resume, const JobRequirement *job,
                                       double threshold) {
    if (!resume || !job || !resume->tfidf_vector || !job->keyword_vector) {
        return ERROR_INVALID_INPUT;
    }

    resume->match_score = cosine_similarity(resume->tfidf_vector, job->keyword_vector);
    resume->shortlisted = (resume->match_score >= threshold) ? 1 : 0;
    return SUCCESS;
}

error_t matching_service_score_all(Resume **resumes, size_t count,
                                    const JobRequirement *job, double threshold) {
    if (!resumes || !job) {
        return ERROR_INVALID_INPUT;
    }
    for (size_t i = 0; i < count; i++) {
        matching_service_score_resume(resumes[i], job, threshold);
    }
    return SUCCESS;
}
