<a name="doba-documentation"></a>
<h1>
  <a href="../resources/readme/documentation/h1-doba-documentation.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h1-doba-documentation.svg" alt="doba documentation">
  </a>
  <a href="../resources/readme/documentation/h1-doba-documentation-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h1-doba-documentation-dark.svg" alt="doba documentation">
  </a>
</h1>

Orbit turns the Markdown in [content](content/overview/index.md) into doba's
website documentation. Protocol engines, transports and your own extensions
all have a place here.

<a name="build-and-preview"></a>
<h2>
  <a href="../resources/readme/documentation/h2-build-and-preview.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-build-and-preview.svg" alt="Build and preview">
  </a>
  <a href="../resources/readme/documentation/h2-build-and-preview-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-build-and-preview-dark.svg" alt="Build and preview">
  </a>
</h2>

Node.js 22 or newer is required only for authoring the website. C++ library
consumers do not need Node.js or npm. From the repository root:

```sh
npm --prefix docs ci
npm --prefix docs run build
npm --prefix docs run check
npm --prefix docs test
npm --prefix docs run dev
```

Open the printed local URL. The loopback preview server rebuilds when content,
theme or example sources change. Publication builds live in **out/docs**;
the preview uses its own **out/docs-preview** directory. Generated files are
not committed. Restart the preview after changing the generator or navigation
configuration.

For reproducible release builds, use the exact Node.js version recorded in
**.node-version**. Git, npm and CMake with a C++20 compiler are required for the
complete reproduction and included-example checks.

<a name="reproduce-from-github"></a>
<h2>
  <a href="../resources/readme/documentation/h2-reproduce-from-github.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-reproduce-from-github.svg" alt="Reproduce from GitHub">
  </a>
  <a href="../resources/readme/documentation/h2-reproduce-from-github-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-reproduce-from-github-dark.svg" alt="Reproduce from GitHub">
  </a>
</h2>

Want the docs for a particular revision? Once these tools are committed and
pushed, run:

```sh
npm --prefix docs run reproduce -- --ref <full-commit-SHA> --base /doba/docs/
```

A tag or branch can also be supplied. The command resolves it once to a full
commit SHA, obtains a separate detached checkout under **out/docs-reproductions**,
installs the locked dependencies with `npm ci --ignore-scripts`, and runs the
release build, site checks, included C++ example checks and documentation tests.
The final message identifies the verified output directory, commit and content
SHA-256. Use that full SHA when reproducing the result later.

The selected revision brings its generator, content, snippets, dependencies
and theme with it. An older revision without these tools needs its own build
setup; mixing revisions would give you a different result.

Publication builds require a clean checkout and the pinned Node version.
Normal `build` and `dev` commands allow local changes and identify their output
as a preview. They are useful for authoring, not as evidence of a published revision.

<a name="include-code-from-its-source"></a>
<h2>
  <a href="../resources/readme/documentation/h2-include-code-from-its-source.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-include-code-from-its-source.svg" alt="Include code from its source">
  </a>
  <a href="../resources/readme/documentation/h2-include-code-from-its-source-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-include-code-from-its-source-dark.svg" alt="Include code from its source">
  </a>
</h2>

The whole example:

```text
<!-- include-source: examples/protocol/custom_protocol/main.cpp -->
```

Or a named region:

```text
<!-- include-source: examples/protocol/custom_protocol/main.cpp#compose-server -->
```

Use `// docs:begin compose-server` and `// docs:end compose-server` in the C++
file. Region markers are omitted from the rendered fragment. Missing, empty,
duplicate, mismatched and unclosed regions fail generation. Inserting unrelated
lines does not change which region is included. Code indentation is preserved,
including whitespace inside C++ raw string literals.

Register each included C++ file and its compilation target in
**snippets.config.mjs**. `check:examples` compiles the corresponding complete
programs. Configured deterministic examples are also executed and checked;
network listeners are not launched by this check. This does not claim that
every manually authored C++ block in the documentation has been compiled.

<a name="trace-and-verify-an-update"></a>
<h2>
  <a href="../resources/readme/documentation/h2-trace-and-verify-an-update.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-trace-and-verify-an-update.svg" alt="Trace and verify an update">
  </a>
  <a href="../resources/readme/documentation/h2-trace-and-verify-an-update-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-trace-and-verify-an-update-dark.svg" alt="Trace and verify an update">
  </a>
</h2>

Each output contains:

- **build-info.json**: source commit, local-change status, build mode, Node
  version, base path, normalized input hashes and included-snippet origins.
- **artifact-integrity.json**: SHA-256 for every output file and the combined
  content hash. It detects changed, missing and additional files; it is an
  integrity record, not a signed attestation.
- Source links pointing to the same commit, rather than a moving branch.

For a local release checkout:

```sh
npm --prefix docs ci --ignore-scripts
npm --prefix docs run release -- --base /doba/docs/
npm --prefix docs run check
npm --prefix docs run check:examples
npm --prefix docs test
npm --prefix docs run verify:artifact
```

Retain the previous artifact's **build-info.json** before rebuilding. To identify
pages that directly depend on changed source or assets:

```sh
npm --prefix docs run review -- --against <previous-build-info.json>
```

This writes **out/docs-review.json**. Review the affected prose and contracts;
the command reports dependencies and does not rewrite explanations or infer
behavior from implementation code. Indirect semantic effects also need review.

Generation is independent of the current time. With the same clean source
revision, pinned runtime, locked dependencies and base path, output contents
can be compared using the combined artifact hash. This concerns generated
files; optional externally hosted fonts are not bundled in that hash.

<a name="github-actions"></a>
<h2>
  <a href="../resources/readme/documentation/h2-github-actions.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-github-actions.svg" alt="GitHub Actions">
  </a>
  <a href="../resources/readme/documentation/h2-github-actions-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-github-actions-dark.svg" alt="GitHub Actions">
  </a>
</h2>

The Documentation workflow verifies pull requests and builds on relevant changes
in **main**, including changes to headers. Manual runs accept a source revision
and a public base path, defaulting to `/doba/docs/`. Checks gate the uploaded
**doba-orbit-docs** artifact; this workflow does not deploy to a hosting service.

The website's publication process should consume the verified artifact and
copy its contents into **webpage/dist/doba/docs/** without editing or rebuilding
them. Keep the existing website's assets outside that subtree. After copying,
verify that subtree using:

```sh
npm --prefix docs run verify:artifact -- <absolute-path-to-webpage/dist/doba/docs>
```

<a name="write"></a>
<h2>
  <a href="../resources/readme/documentation/h2-write.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-write.svg" alt="Write">
  </a>
  <a href="../resources/readme/documentation/h2-write-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-write-dark.svg" alt="Write">
  </a>
</h2>

- Edit **content/**. Use one level-one text heading per page.
- Link to other Markdown pages and source files using relative paths.
- Use explicit anchors for stable API identifiers. Ordinary headings receive
  generated anchors and appear in the article index.
- Include current example code using an `include-source` comment as shown in
  the extension walkthroughs. Generation reads the actual example file.
- Keep claims and limits attached to the implementation and measured snapshot.
- Update **site.config.mjs** for navigation and reading order. Shared styling
  and browser behavior live in **theme/**.

Operational READMEs remain with their tools. Example tutorials and API
documentation are maintained here, with no second documentation tree.

<a name="publish-a-static-build"></a>
<h2>
  <a href="../resources/readme/documentation/h2-publish-a-static-build.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-publish-a-static-build.svg" alt="Publish a static build">
  </a>
  <a href="../resources/readme/documentation/h2-publish-a-static-build-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-publish-a-static-build-dark.svg" alt="Publish a static build">
  </a>
</h2>

For a path prefix:

```sh
npm --prefix docs run build -- --base /doba/
npm --prefix docs run check
```

Publish the contents of **out/docs** on any static host. The build checks source
targets; the checker verifies generated pages, anchors, assets and search.
No hosting account, credentials or runtime server are required by the site.

<a name="external-entry-points"></a>
<h2>
  <a href="../resources/readme/documentation/h2-external-entry-points.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-external-entry-points.svg" alt="External entry points">
  </a>
  <a href="../resources/readme/documentation/h2-external-entry-points-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-external-entry-points-dark.svg" alt="External entry points">
  </a>
</h2>

Repository links point to canonical content sources. After selecting a
production URL, update the separately maintained Martian Labs website's Docs,
Get started, benchmark and coverage links to their published destinations.
