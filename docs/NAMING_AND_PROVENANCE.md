<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Naming and provenance

[English](NAMING_AND_PROVENANCE.md) ·
[Français](NAMING_AND_PROVENANCE.fr.md) ·
[Українська](NAMING_AND_PROVENANCE.uk.md)

The public project and repository name is **C2LRS**.

The evidence was extracted from scientific source commit
`980fb0c50a32862d75b2fddb0946764da2ad01fc`. Several verified source files,
C++ symbols, namespaces, wire identifiers, and stored reference logs contain
the earlier `SecureLRS` identifier. Those elements are retained unchanged
because modifying them would break byte-level provenance and would turn the
export into an adaptation rather than the authentic verified evidence.

Therefore:

- `C2LRS` is the current public project name;
- legacy `SecureLRS*` identifiers inside exact source evidence are historical
  implementation identifiers;
- their presence does not rename the public project;
- `provenance/SOURCE_ORIGINS.json` and `provenance/EXPORT_MAP.json` bind each
  exported source to its original path and SHA-256.

Any future source-level rename must be treated as a new verified baseline and
must be replayed before its results replace this evidence package.

