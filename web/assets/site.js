/* Cortex-Σ site interactions: theme, code blocks, search, navigation. */

(function () {
  "use strict";

  var root = document.documentElement;
  var THEME_KEY = "cortex-theme";

  function storedTheme() {
    try {
      return localStorage.getItem(THEME_KEY);
    } catch (error) {
      return null;
    }
  }

  function saveTheme(value) {
    try {
      localStorage.setItem(THEME_KEY, value);
    } catch (error) {
      /* Private modes may reject writes; the visual switch still applies. */
    }
  }

  if (!storedTheme() && window.matchMedia("(prefers-color-scheme: light)").matches) {
    root.dataset.theme = "light";
  }
  var themeButton = document.querySelector(".theme-toggle");
  if (themeButton) {
    var updateThemeButton = function () {
      var dark = root.dataset.theme !== "light";
      themeButton.setAttribute("aria-pressed", dark ? "false" : "true");
      themeButton.setAttribute("title", dark ? "切换到浅色主题" : "切换到深色主题");
      var icon = themeButton.querySelector(".theme-icon");
      if (icon) {
        icon.textContent = dark ? "☀" : "☾";
      }
    };
    updateThemeButton();
    themeButton.addEventListener("click", function () {
      var next = root.dataset.theme === "light" ? "dark" : "light";
      root.dataset.theme = next;
      saveTheme(next);
      updateThemeButton();
    });
  }

  function copyText(text) {
    if (navigator.clipboard && window.isSecureContext) {
      return navigator.clipboard.writeText(text);
    }
    var area = document.createElement("textarea");
    area.value = text;
    area.setAttribute("readonly", "");
    area.style.position = "fixed";
    area.style.opacity = "0";
    document.body.appendChild(area);
    area.select();
    try {
      document.execCommand("copy");
    } finally {
      area.remove();
    }
    return Promise.resolve();
  }

  function flashButton(button, label) {
    var original = button.textContent;
    button.textContent = label;
    button.classList.add("is-copied");
    window.setTimeout(function () {
      button.textContent = original;
      button.classList.remove("is-copied");
    }, 1600);
  }

  function copyFrom(button, source) {
    if (!source) {
      return;
    }
    copyText(source.textContent).then(function () {
      flashButton(button, "已复制");
    });
  }

  document.querySelectorAll("[data-copy]").forEach(function (button) {
    button.addEventListener("click", function () {
      var windowEl = button.closest(".code-window");
      copyFrom(button, windowEl && windowEl.querySelector("pre code"));
    });
  });

  if (window.Prism && typeof window.Prism.highlightAll === "function") {
    window.Prism.highlightAll();
  }

  document.querySelectorAll(".book-content pre").forEach(function (pre) {
    var code = pre.querySelector("code");
    if (!code) {
      return;
    }
    var match = code.className.match(/language-([\w-]+)/);
    if (match) {
      pre.dataset.lang = match[1];
    }
    var button = document.createElement("button");
    button.type = "button";
    button.className = "code-copy";
    button.textContent = "复制";
    button.setAttribute("aria-label", "复制这段代码");
    button.addEventListener("click", function () {
      copyFrom(button, code);
    });
    pre.appendChild(button);
  });

  document.querySelectorAll(".book-content h2[id], .book-content h3[id]").forEach(function (heading) {
    var link = document.createElement("a");
    link.className = "heading-anchor";
    link.href = "#" + heading.id;
    link.textContent = "#";
    link.setAttribute("aria-label", "链接到本节");
    heading.appendChild(link);
  });

  var progress = document.querySelector("[data-progress]");
  if (progress) {
    var onScroll = function () {
      var height = root.scrollHeight - root.clientHeight;
      progress.style.width = height > 0 ? (root.scrollTop / height) * 100 + "%" : "0%";
    };
    window.addEventListener("scroll", onScroll, { passive: true });
    window.addEventListener("resize", onScroll);
    onScroll();
  }

  var tocLinks = Array.prototype.slice.call(
    document.querySelectorAll(".page-toc a[href^='#']")
  );
  if (tocLinks.length) {
    var targets = tocLinks
      .map(function (link) {
        var id = link.getAttribute("href").slice(1);
        var target = document.getElementById(id);
        return target ? { link: link, target: target } : null;
      })
      .filter(Boolean);

    var markToc = function () {
      var marker = window.scrollY + 140;
      var active = null;
      targets.forEach(function (item) {
        if (item.target.offsetTop <= marker) {
          active = item;
        }
      });
      targets.forEach(function (item) {
        item.link.classList.toggle("is-active", active === item);
      });
    };
    window.addEventListener("scroll", markToc, { passive: true });
    window.addEventListener("resize", markToc);
    markToc();
  }

  var menuButton = document.querySelector(".menu-toggle");
  var backdrop = document.querySelector("[data-sidebar-close]");
  var closeNav = function () {
    document.body.classList.remove("nav-open");
    if (menuButton) {
      menuButton.setAttribute("aria-expanded", "false");
    }
    if (backdrop) {
      backdrop.hidden = true;
    }
  };
  if (menuButton) {
    menuButton.addEventListener("click", function () {
      var open = !document.body.classList.contains("nav-open");
      document.body.classList.toggle("nav-open", open);
      menuButton.setAttribute("aria-expanded", open ? "true" : "false");
      if (backdrop) {
        backdrop.hidden = !open;
      }
    });
  }
  if (backdrop) {
    backdrop.addEventListener("click", closeNav);
  }

  var searchDialog = document.querySelector("[data-search-dialog]");
  var searchInput = document.querySelector("[data-search-input]");
  var searchResults = document.querySelector("[data-search-results]");
  var searchOpen = document.querySelector("[data-search-open]");
  var searchClose = document.querySelector("[data-search-close]");
  var searchIndexUrl = document.body.getAttribute("data-search-index") || "";
  var searchBase = document.body.getAttribute("data-base") || "";
  var searchData = null;
  var searchLoading = null;
  var activeResult = -1;
  var returnFocus = null;

  function escapeHtml(value) {
    return value
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;")
      .replace(/"/g, "&quot;");
  }

  function highlight(text, terms) {
    var lower = text.toLowerCase();
    var spans = [];
    terms.forEach(function (term) {
      var start = 0;
      while (term && start < lower.length) {
        var at = lower.indexOf(term, start);
        if (at === -1) {
          break;
        }
        spans.push([at, at + term.length]);
        start = at + term.length;
      }
    });
    spans.sort(function (a, b) {
      return a[0] - b[0];
    });
    var merged = [];
    spans.forEach(function (span) {
      var last = merged[merged.length - 1];
      if (last && span[0] <= last[1]) {
        last[1] = Math.max(last[1], span[1]);
      } else {
        merged.push([span[0], span[1]]);
      }
    });
    var out = "";
    var cursor = 0;
    merged.forEach(function (span) {
      out += escapeHtml(text.slice(cursor, span[0]));
      out += "<mark>" + escapeHtml(text.slice(span[0], span[1])) + "</mark>";
      cursor = span[1];
    });
    return out + escapeHtml(text.slice(cursor));
  }

  function snippet(text, terms) {
    var lower = text.toLowerCase();
    var at = -1;
    for (var i = 0; i < terms.length && at === -1; i += 1) {
      at = lower.indexOf(terms[i]);
    }
    if (at === -1) {
      return text.slice(0, 110);
    }
    var start = Math.max(0, at - 42);
    var end = Math.min(text.length, at + 96);
    return (start > 0 ? "…" : "") + text.slice(start, end) + (end < text.length ? "…" : "");
  }

  function loadIndex() {
    if (searchData || !searchIndexUrl) {
      return Promise.resolve(searchData || []);
    }
    if (!searchLoading) {
      searchLoading = fetch(searchIndexUrl)
        .then(function (response) {
          if (!response.ok) {
            throw new Error("search index unavailable");
          }
          return response.json();
        })
        .then(function (data) {
          searchData = Array.isArray(data) ? data : [];
          return searchData;
        })
        .catch(function () {
          searchData = [];
          return searchData;
        });
    }
    return searchLoading;
  }

  function findMatches(query) {
    var terms = query.toLowerCase().split(/\s+/).filter(Boolean);
    if (!terms.length || !searchData) {
      return [];
    }
    var found = [];
    searchData.forEach(function (entry) {
      var title = entry.title.toLowerCase();
      var text = entry.text.toLowerCase();
      var score = 0;
      for (var i = 0; i < terms.length; i += 1) {
        var term = terms[i];
        var inTitle = title.indexOf(term) !== -1;
        var inText = text.indexOf(term) !== -1;
        if (!inTitle && !inText) {
          return;
        }
        score += (inTitle ? 8 : 0) + (inText ? 1 : 0);
      }
      found.push({ entry: entry, score: score });
    });
    found.sort(function (a, b) {
      return b.score - a.score;
    });
    return found.slice(0, 12);
  }

  function renderResults(query) {
    if (!searchResults) {
      return;
    }
    var matches = findMatches(query);
    activeResult = matches.length ? 0 : -1;
    if (!query.trim()) {
      searchResults.innerHTML = "";
      return;
    }
    if (!matches.length) {
      searchResults.innerHTML = '<p class="no-results">没有匹配的章节。</p>';
      return;
    }
    var terms = query.toLowerCase().split(/\s+/).filter(Boolean);
    searchResults.innerHTML = matches
      .map(function (match, index) {
        var entry = match.entry;
        return (
          '<a class="search-result' +
          (index === 0 ? " is-active" : "") +
          '" href="' +
          escapeHtml(searchBase + entry.url) +
          '">' +
          '<span class="search-result-title">' +
          highlight(entry.title, terms) +
          "</span>" +
          '<span class="search-result-context">' +
          highlight(snippet(entry.text, terms), terms) +
          "</span></a>"
        );
      })
      .join("");
    searchResults.querySelectorAll(".search-result").forEach(function (link, index) {
      link.addEventListener("mouseenter", function () {
        setActive(index);
      });
    });
  }

  function setActive(index) {
    if (!searchResults) {
      return;
    }
    var links = searchResults.querySelectorAll(".search-result");
    if (!links.length) {
      activeResult = -1;
      return;
    }
    activeResult = (index + links.length) % links.length;
    links.forEach(function (link, i) {
      link.classList.toggle("is-active", i === activeResult);
    });
    links[activeResult].scrollIntoView({ block: "nearest" });
  }

  function openSearch() {
    if (!searchDialog) {
      return;
    }
    returnFocus = document.activeElement;
    searchDialog.hidden = false;
    document.body.style.overflow = "hidden";
    loadIndex().then(function () {
      if (searchInput && searchInput.value.trim()) {
        renderResults(searchInput.value);
      }
    });
    if (searchInput) {
      searchInput.value = "";
      searchInput.focus();
    }
    if (searchResults) {
      searchResults.innerHTML = "";
    }
    activeResult = -1;
  }

  function closeSearch() {
    if (!searchDialog || searchDialog.hidden) {
      return;
    }
    searchDialog.hidden = true;
    document.body.style.overflow = "";
    if (returnFocus && typeof returnFocus.focus === "function") {
      returnFocus.focus();
    }
  }

  if (searchOpen) {
    searchOpen.addEventListener("click", openSearch);
  }
  if (searchClose) {
    searchClose.addEventListener("click", closeSearch);
  }
  if (searchDialog) {
    searchDialog.addEventListener("click", function (event) {
      if (event.target === searchDialog) {
        closeSearch();
      }
    });
  }
  var searchTimer = 0;
  if (searchInput) {
    searchInput.addEventListener("input", function () {
      window.clearTimeout(searchTimer);
      var value = searchInput.value;
      searchTimer = window.setTimeout(function () {
        renderResults(value);
      }, 60);
    });
    searchInput.addEventListener("keydown", function (event) {
      if (event.key === "ArrowDown") {
        event.preventDefault();
        setActive(activeResult + 1);
      } else if (event.key === "ArrowUp") {
        event.preventDefault();
        setActive(activeResult - 1);
      } else if (event.key === "Enter") {
        var active = searchResults && searchResults.querySelectorAll(".search-result")[activeResult];
        if (active) {
          event.preventDefault();
          window.location.href = active.getAttribute("href");
        }
      }
    });
  }

  document.addEventListener("keydown", function (event) {
    var target = event.target;
    var editing =
      target instanceof HTMLElement &&
      (target.tagName === "INPUT" || target.tagName === "TEXTAREA" || target.isContentEditable);
    if (event.key === "Escape") {
      closeNav();
      closeSearch();
      return;
    }
    if (editing) {
      return;
    }
    if (event.key === "/" || ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === "k")) {
      if (searchDialog) {
        event.preventDefault();
        openSearch();
      }
    }
  });

  document.querySelectorAll(".book-sidebar a").forEach(function (link) {
    link.addEventListener("click", function () {
      if (window.matchMedia("(max-width: 900px)").matches) {
        closeNav();
      }
    });
  });

  window.addEventListener("resize", function () {
    if (window.matchMedia("(min-width: 901px)").matches) {
      closeNav();
    }
  });
})();
