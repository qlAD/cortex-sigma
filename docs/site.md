# Website · 官网与在线橙皮书

The public site is generated from the same sources as the book: `book/src/` is
the only editable teaching text, and `tools/web/` renders it into `site/`. The
home page template, styles, scripts, and vendored Prism build live under `web/`.
Never hand-edit `site/`.

## Build and preview / 构建与预览

The builder needs the Ubuntu `python3-markdown` package (or the optional
`web` extra from `pyproject.toml`):

```bash
sudo apt install -y python3-markdown   # or: pip install '.[web]'
make check-web                         # builder tests
make web                               # generate site/
python3 -m http.server -d site 8000    # preview at http://localhost:8000/
```

`make web` rewrites book-relative Markdown links to their HTML twins and points
links into `course/`, `evidence/`, `scripts/`, and other repository paths at
GitHub. Generated pages keep the `book/src` directory structure, with the book
home page at `site/book/index.html`. The search index is generated at
`site/book/search-index.json`.

## Publishing / 发布

`.github/workflows/pages.yml` builds and deploys `site/` to GitHub Pages on every
push to `main`. The first deployment requires a repository administrator to open
**Settings → Pages** and select **GitHub Actions** as the source; the workflow
token cannot enable Pages by itself. The expected project URL is
`https://qlad.github.io/cortex-sigma/`.

`make book HTML=1` still produces the mdBook rendering, now under
`build/mdbook/`, so it never overwrites the site output.

## Files / 文件

| Path | Role |
| --- | --- |
| `web/index.html` | Home page template with the `{{CURRICULUM}}` placeholder |
| `web/templates/book-page.html` | Book page shell |
| `web/assets/site.css`, `book.css` | Shared and book-specific styles |
| `web/assets/site.js` | Theme, search, copy buttons, navigation |
| `web/assets/vendor/prism/` | Prism 1.29.0 (MIT), bundled so the site has no CDN dependency |
| `tools/web/` | SUMMARY parsing, Markdown rendering, site build |
| `site/` | Generated output (ignored by Git) |
