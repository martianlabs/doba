# doba documentation

Orbit is generated from the single set of Markdown sources in
[content](content/overview/index.md). Protocol engines, transports and developer
extensions are first-class documentation topics.

## Build and preview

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
theme or example sources change. Publication builds live in `out/docs`;
the preview uses its own `out/docs-preview` directory. Generated files are
not committed. Restart the preview after changing the generator or navigation
configuration.

For reproducible release builds, use the exact Node.js version recorded in
`.node-version`. Git, npm and CMake with a C++20 compiler are required for the
complete reproduction and included-example checks.

## Reproduce from GitHub

After these tools have been committed and pushed, build a specific revision:

```sh
npm --prefix docs run reproduce -- --ref <full-commit-SHA> --base /doba/docs/
```

A tag or branch can also be supplied. The command resolves it once to a full
commit SHA, obtains a separate detached checkout under `out/docs-reproductions`,
installs the locked dependencies with `npm ci --ignore-scripts`, and runs the
release build, site checks, included C++ example checks and documentation tests.
The final message identifies the verified output directory, commit and content
SHA-256. Use that full SHA when reproducing the result later.

The selected revision supplies the generator, content, snippets, dependencies
and theme together. A historical revision without this tooling cannot be built
with the current generator by silently mixing revisions.

Publication builds require a clean checkout and the pinned Node version.
Normal `build` and `dev` commands allow local changes and identify their output
as a preview. They are useful for authoring, not as evidence of a published revision.

## Include code from its source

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
`snippets.config.mjs`. `check:examples` compiles the corresponding complete
programs. Configured deterministic examples are also executed and checked;
network listeners are not launched by this check. This does not claim that
every manually authored C++ block in the documentation has been compiled.

## Trace and verify an update

Each output contains:

- `build-info.json`: source commit, local-change status, build mode, Node
  version, base path, normalized input hashes and included-snippet origins.
- `artifact-integrity.json`: SHA-256 for every output file and the combined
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

Retain the previous artifact's `build-info.json` before rebuilding. To identify
pages that directly depend on changed source or assets:

```sh
npm --prefix docs run review -- --against <previous-build-info.json>
```

This writes `out/docs-review.json`. Review the affected prose and contracts;
the command reports dependencies and does not rewrite explanations or infer
behavior from implementation code. Indirect semantic effects also need review.

Generation is independent of the current time. With the same clean source
revision, pinned runtime, locked dependencies and base path, output contents
can be compared using the combined artifact hash. This concerns generated
files; optional externally hosted fonts are not bundled in that hash.

## GitHub Actions

The Documentation workflow verifies pull requests and builds on relevant changes
in `main`, including changes to headers. Manual runs accept a source revision
and a public base path, defaulting to `/doba/docs/`. Checks gate the uploaded
`doba-orbit-docs` artifact; this workflow does not deploy to a hosting service.

The website's publication process should consume the verified artifact and
copy its contents into `webpage/dist/doba/docs/` without editing or rebuilding
them. Keep the existing website's assets outside that subtree. After copying,
verify that subtree using:

```sh
npm --prefix docs run verify:artifact -- <absolute-path-to-webpage/dist/doba/docs>
```

## Write

- Edit `content/`. Use one level-one text heading per page.
- Link to other Markdown pages and source files using relative paths.
- Use explicit anchors for stable API identifiers. Ordinary headings receive
  generated anchors and appear in the article index.
- Include current example code using an `include-source` comment as shown in
  the extension walkthroughs. Generation reads the actual example file.
- Keep claims and limits attached to the implementation and measured snapshot.
- Update `site.config.mjs` for navigation and reading order. Shared styling
  and browser behavior live in `theme/`.

Operational READMEs remain with their tools. Example tutorials and API
documentation are maintained here, with no second documentation tree.

## Publish a static build

For a path prefix:

```sh
npm --prefix docs run build -- --base /doba/
npm --prefix docs run check
```

Publish the contents of `out/docs` on any static host. The build checks source
targets; the checker verifies generated pages, anchors, assets and search.
No hosting account, credentials or runtime server are required by the site.

## External entry points

Repository links point to canonical content sources. After selecting a
production URL, update the separately maintained Martian Labs website's Docs,
Get started, benchmark and coverage links to their published destinations.
