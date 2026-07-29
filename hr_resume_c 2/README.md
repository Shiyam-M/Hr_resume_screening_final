# HR Resume Screening System — C Implementation

A C-based resume screening pipeline that ranks candidates against a job's
required keywords using **TF-IDF** and **cosine similarity**.

## What's implemented (this milestone)

| Technique | Where | Purpose |
|---|---|---|
| **Hash Table** | `hash_table.c` | Word-frequency counting per resume, and corpus-wide document-frequency counts for TF-IDF. Separate chaining, djb2 hash. |
| **Trie** | `trie.c` | (1) Fast stopword filtering during tokenization. (2) A "required skills" dictionary used to flag which of a resume's top keywords are skills the job actually asks for. |
| **TF-IDF** | `tfidf.c` | Scores each word in a resume by how frequent *and* how distinctive it is across the whole resume corpus. |
| **Cosine Similarity** | `cosine_similarity.c` | Compares a resume's TF-IDF vector against the job's keyword vector to produce a single match score in `[0, 1]`. |
| **Threshold classification** | `matching_service.c` | `shortlisted = (match_score >= threshold)` — no ML classifier yet (see below). |

## Not yet implemented (next milestone)

- **KNN / SVM classification** — intentionally deferred; cosine similarity +
  threshold is the classifier for now, per project scope decision.
- **Multithreaded resume processing** — resumes are processed sequentially.
  The pipeline is structured so this can be added later by parallelizing the
  loop in `main.c` that calls `resume_create()` / `tfidf_compute_vector()`
  per resume (e.g. one `pthread` per resume, or a thread pool), since each
  resume's tokenization is independent until the document-frequency step.

## Project layout

```
include/     header files (one per module)
src/         implementation files
data/        sample resumes + job_requirements.txt
Makefile     build via `make`, run via `make run`
```

## Modules

- `hash_table` — generic string→int hash table (separate chaining)
- `trie` — prefix tree over a-z, used for stopwords + skill lookup
- `tokenizer` — cleans text, filters stopwords, fills a hash table with counts
- `term_vector` — sparse `word → weight` vector (shared by TF-IDF & job reqs)
- `tfidf` — computes document frequency and TF-IDF vectors
- `cosine_similarity` — vector comparison
- `resume` — one candidate's resume (word counts + TF-IDF vector + score)
- `job_requirement` — parses `job_requirements.txt` into a keyword vector
- `matching_service` — scores + classifies resumes against a job
- `shortlist_service` — ranks and reports the final shortlist

## Build & run

```
make        # builds ./hr_resume_screener
make run    # builds and runs it
make clean  # removes build artifacts
```

Requires `gcc` with C11 support and libm. No external dependencies.

## Sample data

`data/resumes/` has three sample resumes deliberately spanning a strong
match (C/systems background), a weak match (web dev), and a non-match
(business analyst), to sanity-check that scoring behaves as expected. Swap
in real resumes and edit the `RESUME_ENTRIES` array in `main.c` (or extend
it to scan a directory) to use your own data.

## PDF resume support

Resumes can now be `.pdf` files, not just `.txt`. `pdf_converter.c` detects
a `.pdf` extension and shells out to `pdftotext` (from **poppler-utils**)
to convert it to a sibling `.txt` file before tokenizing — no PDF parser
was written from scratch, since a well-tested external tool is more
reliable than a hand-rolled one for this.

**Install prerequisite (once per machine):**
```
sudo apt install poppler-utils      # Debian/Ubuntu
sudo yum install poppler-utils      # RHEL/CentOS
```

`data/resumes/candidate_4_divya.pdf` is included as a working example —
`main.c`'s `RESUME_ENTRIES` list already points to it, so a normal
`make run` exercises the PDF path automatically alongside the plain-text
resumes.

## CUnit testing

`test/test.c` has unit tests for every module except `main.c` itself
(hash_table, trie, tokenizer, term_vector, tfidf, cosine_similarity,
pdf_converter's path logic, matching_service).

**1. Install CUnit (once per machine):**
```
sudo apt install libcunit1-dev      # Debian/Ubuntu
sudo yum install CUnit-devel        # RHEL/CentOS (enable EPEL first if needed)
```

**2. Build and run:**
```
make test
```
This builds every module *except* `main.c` (since `main.c` and `test.c`
both define `main()`), links them with `test/test.c` against `-lcunit`,
and runs the suite.

**3. Read the output.** CUnit's verbose mode prints one line per test,
ending in a summary like:
```
Run Summary:    Type  Total    Ran Passed Failed Inactive
                suites      8      8    n/a      0        0
                 tests     26     26     26      0        0
               asserts    ...
```
`Failed: 0` across the board is what you want. The program also exits
with status `0` on success / `1` on any failure, so it plugs into a CI
pipeline or a simple `make test && echo OK` check.

**4. Clean up test artifacts:**
```
make clean
```
(removes both `hr_resume_screener` and `run_tests` binaries)

## Tuning

- `DEFAULT_MATCH_THRESHOLD` in `matching_service.h` — raise/lower the
  shortlist cutoff.
- `TOP_N_KEYWORDS` in `common.h` — how many top TF-IDF keywords to report
  per resume.
- `data/job_requirements.txt` — one keyword per line; repeat a keyword to
  weight it more heavily.

