<a name="doba-documentation"></a>
<h1>
  <a href="../resources/readme/documentation/h1-doba-documentation.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h1-doba-documentation.svg" alt="doba documentation">
  </a>
  <a href="../resources/readme/documentation/h1-doba-documentation-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h1-doba-documentation-dark.svg" alt="doba documentation">
  </a>
</h1>

Orbit turns our Markdown and examples into doba's docs. Protocols, transports
and your own extensions all have a place here.

Read the [guide](content/learn/index.md), browse the
[reference](content/reference/index.md), or make yourself at home below.

<a name="build-and-preview"></a>
<h2>
  <a href="../resources/readme/documentation/h2-build-and-preview.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-build-and-preview.svg" alt="Build and preview">
  </a>
  <a href="../resources/readme/documentation/h2-build-and-preview-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-build-and-preview-dark.svg" alt="Build and preview">
  </a>
</h2>

Grab the Node.js version in **.node-version**, then run these from the repo root:

```sh
npm --prefix docs ci
npm --prefix docs run build
npm --prefix docs run check
npm --prefix docs test
npm --prefix docs run dev
```

Open the URL printed in your terminal. Edit a page and the preview rebuilds.
Restart it after changing the generator or navigation.

You'll also need Git, CMake and a C++20 compiler for the full checks.
Generated website files go in **out/docs**; keep them out of Git.

<a name="reproduce-from-github"></a>
<h2>
  <a href="../resources/readme/documentation/h2-reproduce-from-github.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-reproduce-from-github.svg" alt="Reproduce from GitHub">
  </a>
  <a href="../resources/readme/documentation/h2-reproduce-from-github-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-reproduce-from-github-dark.svg" alt="Reproduce from GitHub">
  </a>
</h2>

Need the docs for a particular version? Pick a commit, tag or branch that
includes these tools:

```sh
npm --prefix docs run reproduce -- --ref <full-commit-SHA> --base /doba/docs/
```

The command fetches that version, builds the docs and runs the checks. It
prints where the files landed and which commit it used. Keep that commit ID
if you want to rebuild the same version later.

Release builds need a clean checkout and the Node.js version in **.node-version**.
Use `build` and `dev` while you're still editing.

<a name="include-code-from-its-source"></a>
<h2>
  <a href="../resources/readme/documentation/h2-include-code-from-its-source.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-include-code-from-its-source.svg" alt="Include code from its source">
  </a>
  <a href="../resources/readme/documentation/h2-include-code-from-its-source-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-include-code-from-its-source-dark.svg" alt="Include code from its source">
  </a>
</h2>

Use code straight from [the custom protocol example](content/examples/protocol/custom_protocol/index.md):

```text
<!-- include-source: examples/protocol/custom_protocol/main.cpp -->
```

Only need one part? Give it a name:

```text
<!-- include-source: examples/protocol/custom_protocol/main.cpp#compose-server -->
```

Wrap that part with `// docs:begin compose-server` and
`// docs:end compose-server` in the C++ file. The markers stay out of the
page, and the name keeps working when you add lines elsewhere.

Add each included C++ file and its CMake target to **snippets.config.mjs**.
`check:examples` builds the complete examples and runs those with a configured
output check. Network servers aren't started automatically.
Handwritten snippets still need a review.

<a name="trace-and-verify-an-update"></a>
<h2>
  <a href="../resources/readme/documentation/h2-trace-and-verify-an-update.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-trace-and-verify-an-update.svg" alt="Trace and verify an update">
  </a>
  <a href="../resources/readme/documentation/h2-trace-and-verify-an-update-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-trace-and-verify-an-update-dark.svg" alt="Trace and verify an update">
  </a>
</h2>

Ready to check an update? From a clean checkout:

```sh
npm --prefix docs ci --ignore-scripts
npm --prefix docs run release -- --base /doba/docs/
npm --prefix docs run check
npm --prefix docs run check:examples
npm --prefix docs test
npm --prefix docs run verify:artifact
```

The build leaves two handy receipts: **build-info.json** records where the
docs came from; **artifact-integrity.json** lets us check the published files.

Keep the previous **build-info.json** to find pages affected by your changes:

```sh
npm --prefix docs run review -- --against <previous-build-info.json>
```

Open **out/docs-review.json** and use it as your review checklist.
Update the explanations yourself, including anything affected indirectly.

<a name="github-actions"></a>
<h2>
  <a href="../resources/readme/documentation/h2-github-actions.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-github-actions.svg" alt="GitHub Actions">
  </a>
  <a href="../resources/readme/documentation/h2-github-actions-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-github-actions-dark.svg" alt="GitHub Actions">
  </a>
</h2>

Open a pull request and GitHub runs the docs checks. Relevant changes on
**main** produce **doba-orbit-docs**, ready to download. You can also run the
workflow yourself and choose a version and URL path; the default is **/doba/docs/**.

To publish with Martian Labs, copy the checked files into
**webpage/dist/doba/docs/**, then verify the copy:

```sh
npm --prefix docs run verify:artifact -- <absolute-path-to-webpage/dist/doba/docs>
```

The workflow prepares the files. Deploying the website is a separate step.

<a name="write"></a>
<h2>
  <a href="../resources/readme/documentation/h2-write.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-write.svg" alt="Write">
  </a>
  <a href="../resources/readme/documentation/h2-write-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-write-dark.svg" alt="Write">
  </a>
</h2>

- Edit **content/**. Give each web page one main text heading.
- Keep it short, friendly and useful. Explain what the reader needs to do.
- Lead with an action and a result the reader can check. Keep one idea per
  paragraph and let headings do some of the talking.
- Let personality come from natural wording and small asides. Keep the next
  action easy to spot.
- Introduce technical detail when it helps the current task. Link to the exact
  API contract for the deeper rules.
- Start a tutorial with what we'll build and what the reader needs. Give them
  a first result to check, explain the code they just ran, and suggest a small
  change to try. End with a useful next step.
- Pull real examples in with `include-source` and check claims against the code
  and tests. Say which protocol, transport or measured version they apply to.
- Use relative links and keep API anchors stable.
- Set navigation in **site.config.mjs**. The look and browser behavior live
  in **theme/**.

Put guided steps in **learningPaths** in **site.config.mjs**. Orbit uses that
order for the sidebar, progress and previous/next links, even across sections.
Keep the path links in **content/learn/index.md** in the same order.

**scripts/navigation.mjs** groups every page into the shared sidebar. New pages
inside an existing topic join automatically; a new top-level area needs a group.
The build checks that every page has a home in the tree.

For a runnable example tutorial, add `<!-- tutorial-run -->` where its build
and launch steps belong. **scripts/tutorials.mjs** reads the target from the
example's CMake file and supplies Linux and Windows commands. Register any
arguments or special setup there. Keep expected results and exercises in the
page itself, and check them against the real program.

Keep tool instructions beside their tools. Maintain tutorials and API docs here.

<a name="publish-a-static-build"></a>
<h2>
  <a href="../resources/readme/documentation/h2-publish-a-static-build.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-publish-a-static-build.svg" alt="Publish a static build">
  </a>
  <a href="../resources/readme/documentation/h2-publish-a-static-build-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-publish-a-static-build-dark.svg" alt="Publish a static build">
  </a>
</h2>

Using another static host? Build for its URL path:

```sh
npm --prefix docs run build -- --base /doba/
npm --prefix docs run check
```

Upload **out/docs** to your host. It's plain HTML, CSS and JavaScript.
Use the release checks above before publishing.

<a name="external-entry-points"></a>
<h2>
  <a href="../resources/readme/documentation/h2-external-entry-points.svg#gh-light-mode-only">
    <img src="../resources/readme/documentation/h2-external-entry-points.svg" alt="External entry points">
  </a>
  <a href="../resources/readme/documentation/h2-external-entry-points-dark.svg#gh-dark-mode-only">
    <img src="../resources/readme/documentation/h2-external-entry-points-dark.svg" alt="External entry points">
  </a>
</h2>

Once the docs are live, update the Martian Labs website's Docs, Get started,
benchmark and coverage links to point to the published pages.
