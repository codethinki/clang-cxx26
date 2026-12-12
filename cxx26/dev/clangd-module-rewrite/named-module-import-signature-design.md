# Named-module imports record the imported module's signature (design)

Status: awaiting approval. Date: 2026-12-09. Follows #486.

## Intent and why

clangd (and cc1) abort with reader assertions when a named-module BMI is read
against a dependency that was rebuilt. A C++20 named-module import stores no
signature of what it imports, so declaration IDs in the importer silently name
entities of another kind. #486 hardened one read path (`ReadDeclAs`) and the
lookup-table casts were hardened separately, but every unchecked
`cast<>` on a module-file ID is a potential crash site (seen: `cast<NamedDecl>`
in `FindExternalVisibleDeclsByName`, `cast<NamespaceDecl>` in
`ASTDeclReader::VisitNamespaceDecl`). The goal is to reject a stale BMI before
any declaration is read, with a clear error.

## Goals

- An importer BMI refuses to load when a named module it imports has a different
  signature than the one recorded when the importer was built.
- The refusal is the existing "module file ... is out of date and needs to be
  rebuilt" error naming both files; nothing is read past the control block.
- Works for cc1 and clangd alike (shared ASTReader path).

## Non-goals

- Making stale BMIs usable (no automatic rebuild).
- An interface-only hash. Exact match is the decision: any rebuild of a
  dependency invalidates importers until they are rebuilt.
- Removing the per-site hardening from #486 (kept as defense in depth).

## Anti-goals

- Spurious refusals when nothing was rebuilt (signature must be deterministic
  for an unchanged file, which it is: it is read back from the file itself).
- Rejecting every existing BMI without explanation (see compatibility).

## Constraints

- Fork-only change; upstream deliberately writes `0,0,0` for named imports
  (ASTWriter.cpp, IMPORT record). Keep the diff small.
- `ModuleManager::checkSignature` and the `ExpectedSignature` plumbing already
  exist; `ASTWriter::createSignatureForNamedModule` already builds a signature
  covering the BMI bytes, its exports and touched modules.

## Approaches

1. **Exact signature in the IMPORT record (chosen).** Writer appends the
   imported module's `Signature` to the IMPORT blob for named imports; reader
   passes it as `ExpectedSignature`. Correct; strict by design.
2. Interface-only hash. Fewer rebuilds, but needs a new hash that is not
   available; risks missing exactly the changes that shift declaration IDs.
3. More per-site `dyn_cast` hardening. Whack-a-mole; does not stop the class.

Chosen by the owner: refuse with a clear error rather than rebuild silently.

## Design

- Writer (`WriteControlBlock`, `ASTWriter.cpp`): for `M.StandardCXXModule`,
  after the name blob append `M.Signature` bytes (when set). The three `0`
  fields stay, so the record layout is unchanged.
- Reader (`ReadControlBlock`, `ASTReader.cpp`): for a named import, if the
  remaining blob holds `ASTFileSignature::size` bytes, read it as
  `StoredSignature`; otherwise leave it empty (legacy BMI, no check).
  `ReadASTCore` then applies `checkSignature` and reports out-of-date.
- Compatibility: BMIs written before the change carry no signature and keep
  loading unchecked (so old PCMs are not rejected wholesale), but gain no
  protection until rebuilt. No `VERSION_MAJOR` bump.
- Error text: reuse the out-of-date diagnostic plus the imported-by note; add
  the module name in the test expectations.

## Tests

- New lit test next to `Modules/stale-import-dependency.cppm`: build A, B
  against A, rebuild A differently, expect the out-of-date error and no assert
  (including the `namespace ns {}` importer that currently aborts in
  `VisitNamespaceDecl`).
- Existing Modules suite, `stale-graph.sh`, ClangdTests, a legacy-BMI case
  (B built without the signature still loads).

## Left to the builder

- Exact blob layout detail and abbreviation changes if the IMPORT abbrev needs
  widening.
- Whether clangd surfaces the error as a diagnostic or a log line (check how
  its module-graph validation, #281, reports an out-of-date BMI).
- Whether `-fmodule-file=` explicit builds in the libc++ suite need rebuild
  ordering fixes.
