# Retained fragile CTest sets

These exact name-based manifests preserve standard-build tests that failed at
least once while hardening the frontend and unparser contracts. Passing later
runs alone never remove a test from the retained campaign.

Pull request CI should take about an hour or less, so the fast manifest is a
selection, not a collection. Add a test to it only when the test bounced or took
several attempts to fix, and never a whole suite. To make room, move out a test
whose input another pull request test already runs. It stays in the full
manifest, which the nightlies run.

- `unparser_hardening_fast.txt` contains 581 portable exact tests: the
  measured-fast portion of the retained campaign, its prerequisites, the
  classic fragile C++ cases `Cxx_tests_test2013_69_C` and
  `Cxx_tests_test2013_198_C`, and the token-unparse, C++17, C++20,
  `test2004_25`, `ua_`/`ut_`, token-stream and outliner tests that bounced
  while nightly and weekly failures were fixed. It runs on every push to `main`
  and every pull request targeting `main`; that x86 policy also selects the two
  x86-only registrations `C_tests_test2015_141_c` and `C_tests_test2015_142_c`.
- `unparser_hardening_full.txt` contains 631 portable retained and support
  tests. The native x86 policy also selects four x86-only registrations.
  The nightly images it runs on are built without Valgrind, so it omits the
  three `uninit_fields_cxx_Cxx20_*` tests: Valgrind-backed tests that only
  the fast manifest lists, for the CI build that has Valgrind.

Neither manifest lists a test that the main CI regex already selects (`rex`,
`astInterface`, `testQuery`, the OpenMP sets and the lowering sets). Main CI
runs those whole feature sets in its core job, and the fragile job runs only
the manifest, so no test runs twice and no feature set is split between the
jobs. A bouncing test that belongs to one of those sets stays in core.

The native amd64 and arm64 nightlies use the same large policy: a superset of
main CI adding the full retained manifest, broad C/C++ and AST infrastructure
suites, the `ua_`/`ut_` unparse-to-string tests, and OpenACC. The emulated
LoongArch64 and RISC-V jobs instead run eight architecture-sensitive tests plus
`rex_`, astInterface, and `OMPTEST_` tests. Emulation runs tests 20 to 40 times
slower, so those images are configured with `REX_TEST_TIMEOUT_SCALE=10`, which
multiplies every CTest time limit.

The selection runner validates that every manifest entry is registered, adds
CTest dependencies and fixtures, and then runs the exact resulting set:

```bash
python3 scripts/run_ctest_name_set.py \
  --test-dir build \
  --manifest tests/fragile/unparser_hardening_fast.txt \
  --jobs 1
```
