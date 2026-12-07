(() => {
  const script = document.querySelector('script[data-base]');
  const base = script?.dataset.base || '/';
  const dialog = document.getElementById('search-dialog');
  const input = document.getElementById('search-input');
  const results = document.getElementById('search-results');
  const status = document.getElementById('search-status');
  let index = null;
  let loading = null;
  let lastQuery = '';
  let returnFocus = null;
  const normalize = (value) => value.normalize('NFKD').toLowerCase();
  async function loadIndex() {
    if (index) return index;
    if (!loading)
      loading = fetch(base + 'search-index.json')
        .then((response) => {
          if (!response.ok) throw new Error('Search index unavailable');
          return response.json();
        })
        .then(
          (pages) =>
            (index = pages.map((page) => ({
              ...page,
              haystack: normalize(
                page.title + ' ' + page.section + ' ' + page.text,
              ),
            }))),
        )
        .catch((error) => {
          loading = null;
          throw error;
        });
    return loading;
  }
  async function search() {
    const query = input.value.trim();
    lastQuery = query;
    results.replaceChildren();
    if (query.length < 2) {
      status.textContent =
        'Search guides, contracts, examples and reference. ' +
        'Type at least two characters.';
      return;
    }
    status.textContent = 'Searching…';
    let pages;
    try {
      pages = await loadIndex();
    } catch {
      status.textContent =
        'Search could not load. Check your connection and try again.';
      return;
    }
    if (query !== lastQuery) return;
    const terms = normalize(query).split(/\s+/).filter(Boolean);
    const matches = pages
      .filter((page) => terms.every((term) => page.haystack.includes(term)))
      .map((page) => ({
        ...page,
        score: terms.reduce(
          (score, term) =>
            score +
            (normalize(page.title).includes(term) ? 10 : 0) +
            (normalize(page.section).includes(term) ? 3 : 0),
          0,
        ),
      }))
      .sort((a, b) => b.score - a.score || a.title.localeCompare(b.title));
    status.textContent = matches.length
      ? `${matches.length}` +
        ' matching pages' +
        `${matches.length > 20 ? ' · showing the first 20' : ''}` +
        '.'
      : 'No matching pages. Try a symbol, protocol, transport or task.';
    for (const page of matches.slice(0, 20)) {
      const link = document.createElement('a');
      link.href = page.url;
      link.className = 'search-result';
      const section = document.createElement('small');
      section.textContent = page.section;
      const title = document.createElement('strong');
      title.textContent = page.title;
      const excerpt = document.createElement('p');
      const location = normalize(page.text).indexOf(terms[0]);
      const start = Math.max(0, location - 55);
      excerpt.textContent =
        (start ? '…' : '') +
        page.text.slice(start, start + 190) +
        (page.text.length > start + 190 ? '…' : '');
      link.append(section, title, excerpt);
      results.append(link);
    }
  }
  function openSearch() {
    returnFocus = document.activeElement;
    dialog.showModal();
    input.focus();
  }
  document
    .querySelector('.search-trigger')
    ?.addEventListener('click', openSearch);
  document
    .querySelector('.close-search')
    ?.addEventListener('click', () => dialog.close());
  dialog?.addEventListener('close', () => returnFocus?.focus());
  dialog?.addEventListener('click', (event) => {
    if (event.target === dialog) {
      const rect = dialog.getBoundingClientRect();
      if (
        event.clientX < rect.left ||
        event.clientX > rect.right ||
        event.clientY < rect.top ||
        event.clientY > rect.bottom
      )
        dialog.close();
    }
  });
  input?.addEventListener('input', search);
  document.addEventListener('keydown', (event) => {
    if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'k') {
      event.preventDefault();
      if (dialog.open) dialog.close();
      else openSearch();
    }
    if (
      event.key === '/' &&
      !dialog.open &&
      !/INPUT|TEXTAREA|SELECT/.test(document.activeElement?.tagName) &&
      !document.activeElement?.isContentEditable
    ) {
      event.preventDefault();
      openSearch();
    }
  });
  const menu = document.querySelector('.menu-toggle');
  const sidebar = document.querySelector('.sidebar');
  const currentPage = sidebar?.querySelector(
    '.documentation-tree a[aria-current="page"]',
  );
  if (currentPage && !sidebar.querySelector('[aria-label="Learning path"]')) {
    const visible = sidebar.getBoundingClientRect();
    const selected = currentPage.getBoundingClientRect();
    if (selected.bottom > visible.bottom || selected.top < visible.top)
      sidebar.scrollTop +=
        selected.top - visible.top - sidebar.clientHeight / 3;
  }
  if (menu && !sidebar) menu.hidden = true;
  menu?.addEventListener('click', () => {
    const expanded = menu.getAttribute('aria-expanded') === 'true';
    menu.setAttribute('aria-expanded', String(!expanded));
    sidebar?.classList.toggle('is-open', !expanded);
  });
  for (const button of document.querySelectorAll('.copy-code'))
    button.addEventListener('click', async () => {
      const code = button
        .closest('.code-block')
        .querySelector('code').textContent;
      try {
        await navigator.clipboard.writeText(code);
        button.textContent = 'Copied';
        document.getElementById('copy-status').textContent =
          'Code copied to clipboard.';
        setTimeout(() => (button.textContent = 'Copy'), 1800);
      } catch {
        button.textContent = 'Select code';
        const range = document.createRange();
        range.selectNodeContents(
          button.closest('.code-block').querySelector('code'),
        );
        const selection = window.getSelection();
        selection.removeAllRanges();
        selection.addRange(range);
        document.getElementById('copy-status').textContent =
          'Code selected. Use your keyboard to copy it.';
      }
    });
  const tocLinks = [...document.querySelectorAll('.on-this-page a')];
  if (tocLinks.length && 'IntersectionObserver' in window) {
    const observer = new IntersectionObserver(
      (entries) => {
        for (const entry of entries)
          if (entry.isIntersecting) {
            for (const link of tocLinks)
              link.classList.toggle(
                'active',
                link.hash === '#' + entry.target.id,
              );
          }
      },
      {rootMargin: '-100px 0px -65% 0px'},
    );
    for (const link of tocLinks) {
      const heading = document.getElementById(
        decodeURIComponent(link.hash.slice(1)),
      );
      if (heading) observer.observe(heading);
    }
  }
})();
