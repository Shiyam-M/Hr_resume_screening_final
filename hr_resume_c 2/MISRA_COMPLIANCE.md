# MISRA C:2012 Compliance Notes

This document records what changed to bring the codebase closer to MISRA
C:2012, and — for the rules that were *not* fixed — the rationale, per
standard MISRA practice of documenting deviations rather than silently
ignoring them.

Cppcheck's MISRA addon was not available in the environment this pass was
done in (no package registry access), so this was a manual review against
the rule set. Run `cppcheck --addon=misra -Iinclude src/` once cppcheck is
installed to get the automated cross-check — see the note at the bottom.

## Fixed

### Rule 15.1 (Advisory) — Avoid `goto`
`main.c` had a single `goto cleanup_resumes` used to jump to shared cleanup
code when job-requirement loading failed partway through `main()`.

**Fix:** extracted the job-requirement / matching / shortlist stage (steps
5–7 of the pipeline) into its own function, `run_job_matching_stage()`,
which returns an `error_t`. `main()` now has one linear flow with a single
cleanup block at the end — no jumps.

### Rule 17.7 (Required) — Use the return value of non-void functions
Four call sites discarded the `error_t` returned by `hash_table_increment()`
/ `trie_insert()` without checking or explicitly acknowledging it:
- `job_requirement.c` — `count_words()`
- `tfidf.c` — `accumulate_visitor()`
- `tokenizer.c` — `tokenizer_build_stopword_trie()`
- `main.c` — building the required-skills trie

**Fix:**
- `tokenizer_build_stopword_trie()` now checks the result and fails loudly
  (returns `NULL`, frees the partial trie) if any insert fails — this list
  is small, fixed, and known-good, so a failure here means something is
  seriously wrong (e.g. out of memory) and continuing with a partial
  stopword list would silently degrade every resume's tokenization.
- The other three sites now explicitly discard the result with a `(void)`
  cast **and a comment explaining why**, since a single failed
  increment/insert there is non-fatal (worst case: one word's count is off
  by one, or one keyword isn't tagged as a required skill) and aborting the
  whole pipeline over it would be disproportionate.

### Defect found during this pass (not a MISRA rule, just a bug)
`required_skills_trie` in `main.c` was used immediately after
`trie_create()` with no null check — if trie creation failed (e.g. out of
memory), the next line would dereference a null pointer inside
`trie_insert()`. Added the missing check; on failure it now logs a warning
and skips skill-tagging instead of crashing.

## Verified already compliant (no change needed)

- **Rule 8.7** (internal linkage) — every helper function not exposed via a
  header (`hash_string`, `find_node`, `char_index`, `walk`,
  `compare_weight_desc`, `compare_resume_score_desc`, `count_words`,
  `accumulate_visitor`, `tfidf_visitor`, `to_vector_visitor`, `print_row`,
  `print_section`) was already declared `static`.
- **Essential type rules (10.x)** — signed/unsigned mixing between `int`
  and `size_t` was already handled with explicit casts throughout (e.g.
  `(size_t)n` in `tfidf_print_top_n`, `(unsigned long)` casts before `%lu`
  in `main.c`).
- **Rule 2.7** (unused parameters) — callback functions that don't use
  every parameter (e.g. `accumulate_visitor`'s unused `value`) already mark
  it `(void)value;`.

## Deferred — documented deviations

These would require a fundamentally different architecture to satisfy
literally, which isn't proportionate for this project. Each is a common,
accepted deviation in non safety-critical C codebases (this is a desktop
CLI tool, not automotive/aerospace firmware).

### Rule 21.3 (Required) — No dynamic memory allocation
`malloc`/`realloc`/`free` are used throughout (`hash_table.c`, `trie.c`,
`term_vector.c`, `resume.c`, etc.). Removing all heap allocation would mean
replacing every hash table, trie, and resizable vector with fixed-size
static arrays sized for a worst case — a full rewrite that would make the
system less flexible (fixed max resumes, fixed max vocabulary size) for no
real safety benefit in this context.
**Deviation rationale:** this is not a safety-critical or resource
constrained embedded target; it's a desktop/server batch-processing tool.
Every allocation is paired with a corresponding free (verified via
AddressSanitizer and Valgrind — zero leaks, zero errors).

### Rule 21.6 (Advisory) — Avoid standard library I/O (`stdio.h`)
The program's entire purpose is reading resume files and printing/writing
reports, so `fopen`/`fread`/`printf`/`fprintf` are core to what it does.
**Deviation rationale:** unavoidable for a CLI tool with this
responsibility; no safety-critical alternative exists at this project
scope.

### Rule 15.5 (Advisory) — Single point of exit per function
Several functions (e.g. `hash_table_increment`, `tokenizer_process_text`,
`resume_create`) use early `return` on invalid input or allocation failure
rather than falling through to one `return` at the end.
**Deviation rationale:** early-return guard clauses for error handling are
the dominant, well-understood idiom in modern C for keeping error paths
close to their checks; refactoring every function into single-exit form
with nested conditionals would reduce readability without a corresponding
safety benefit here.

## Running the automated check

Once `cppcheck` is installed (see earlier setup steps):
```bash
cppcheck --addon=misra -Iinclude src/ 2> misra_report.txt
```
The rules above (15.1, 17.7) should no longer appear. Rules 21.3, 21.6, and
15.5 will still be flagged — that's expected; this document is the
deviation record for those.
