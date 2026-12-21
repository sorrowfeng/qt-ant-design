/* qt-ant-design shared site interactions: global search, docs TOC, homepage preview tabs, component rail */
(function () {
  'use strict';
  var root = document.documentElement;
  var base = (root.getAttribute('data-root') || '.').replace(/\/+$/, '');
  function siteUrl(path) {
    if (!path) return base === '.' ? 'index.html' : base + '/index.html';
    if (/^(https?:|mailto:|#|\/)/.test(path)) return path;
    return base === '.' ? path : base + '/' + path;
  }
  function el(tag, attrs, text) {
    var node = document.createElement(tag);
    if (attrs) Object.keys(attrs).forEach(function (k) { node.setAttribute(k, attrs[k]); });
    if (text) node.textContent = text;
    return node;
  }
  function copyText(text) {
    if (navigator.clipboard && window.isSecureContext) return navigator.clipboard.writeText(text);
    return new Promise(function (resolve, reject) {
      var area = document.createElement('textarea');
      area.value = text; area.setAttribute('readonly', '');
      area.style.position = 'fixed'; area.style.top = '-1000px';
      document.body.appendChild(area); area.select();
      try { document.execCommand('copy') ? resolve() : reject(new Error('copy failed')); }
      catch (e) { reject(e); }
      document.body.removeChild(area);
    });
  }
  window.QAD = Object.assign(window.QAD || {}, { base: base, siteUrl: siteUrl, el: el, copyText: copyText });

  /* ------------- Docs: right-hand page TOC + scroll spy ------------- */
  var contentGrid = document.querySelector('.content-grid');
  if (contentGrid && !contentGrid.querySelector('.doc-toc')) {
    var article = contentGrid.querySelector('.article');
    if (article) {
      var headings = article.querySelectorAll('section[id] > h2');
      if (headings.length > 1) {
        var toc = el('aside', { 'class': 'doc-toc', 'aria-label': '本页目录' });
        toc.appendChild(el('strong', null, '本页目录'));
        var tocLinks = [];
        Array.prototype.forEach.call(headings, function (h) {
          var section = h.parentElement;
          var link = el('a', { href: '#' + section.id });
          link.textContent = h.textContent;
          toc.appendChild(link); tocLinks.push({ link: link, section: section });
        });
        contentGrid.appendChild(toc);
        var updateToc = function () {
          var y = window.scrollY + 140;
          var current = tocLinks[0];
          tocLinks.forEach(function (item) { if (item.section.offsetTop <= y) current = item; });
          tocLinks.forEach(function (item) { item.link.classList.toggle('active', item === current); });
        };
        window.addEventListener('scroll', updateToc, { passive: true });
        updateToc();
      }
    }
  }

  /* ------------- Homepage preview tabs ------------- */
  var tabList = document.querySelector('[data-showcase-tabs]');
  if (tabList) {
    var tabs = Array.prototype.slice.call(tabList.querySelectorAll('[data-showcase-tab]'));
    var selectTab = function (button, focus) {
      tabs.forEach(function (tab) {
        var selected = tab === button;
        tab.setAttribute('aria-selected', selected ? 'true' : 'false');
        tab.tabIndex = selected ? 0 : -1;
        var panel = document.getElementById(tab.getAttribute('aria-controls'));
        if (panel) panel.hidden = !selected;
      });
      var mode = document.querySelector('[data-showcase-mode]');
      if (mode) mode.textContent = button.getAttribute('data-showcase-tab');
      if (focus) button.focus();
    };
    tabs.forEach(function (button, i) {
      button.addEventListener('click', function () { selectTab(button); });
      button.addEventListener('keydown', function (event) {
        if (event.key !== 'ArrowLeft' && event.key !== 'ArrowRight') return;
        event.preventDefault();
        var next = (i + (event.key === 'ArrowRight' ? 1 : tabs.length - 1)) % tabs.length;
        selectTab(tabs[next], true);
      });
    });
  }

  /* ------------- Component rail arrows ------------- */
  Array.prototype.forEach.call(document.querySelectorAll('[data-rail-direction]'), function (button) {
    button.addEventListener('click', function () {
      var section = button.closest('.ant-components-section');
      var rail = section && section.querySelector('.ant-component-rail');
      if (!rail) return;
      var direction = parseInt(button.getAttribute('data-rail-direction'), 10) || 1;
      rail.scrollBy({ left: direction * Math.max(280, rail.clientWidth * 0.72), behavior: 'smooth' });
    });
  });

  /* ------------- Global search dialog ------------- */
  var index = window.QAD_SEARCH_INDEX || { components: [], icons: [], pages: [] };
  var modal = null, input = null, results = null, resultItems = [], selected = -1, lastFocus = null;
  function iconSvg(kind) {
    var svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
    svg.setAttribute('viewBox', '0 0 24 24'); svg.setAttribute('fill', 'none');
    svg.setAttribute('stroke', 'currentColor'); svg.setAttribute('stroke-width', '1.8');
    svg.setAttribute('stroke-linecap', 'round'); svg.setAttribute('stroke-linejoin', 'round');
    svg.setAttribute('aria-hidden', 'true');
    var paths = kind === 'search'
      ? ['<circle cx="11" cy="11" r="7"></circle><path d="M20 20l-4.2-4.2"></path>']
      : kind === 'icon' ? ['<rect x="4" y="4" width="16" height="16" rx="4"></circle>'.replace('</circle>', '') + '</rect><circle cx="12" cy="12" r="3"></circle>']
      : kind === 'component' ? ['<rect x="3" y="3" width="7" height="7" rx="1.5"></rect><rect x="14" y="3" width="7" height="7" rx="1.5"></rect><rect x="3" y="14" width="7" height="7" rx="1.5"></rect><rect x="14" y="14" width="7" height="7" rx="1.5"></rect>']
      : ['<path d="M6 3h9l4 4v14H6z"></path><path d="M15 3v4h4"></path><path d="M9 12h7M9 16h5"></path>'];
    paths.forEach(function (p) {
      var temp = document.createElement('div'); temp.innerHTML = p;
      while (temp.firstChild) svg.appendChild(temp.firstChild);
    });
    return svg;
  }
  function ensureModal() {
    if (modal) return;
    modal = el('div', { 'class': 'qad-search-modal', id: 'qad-search-modal', hidden: '', role: 'presentation' });
    modal.innerHTML =
      '<div class="qad-search-backdrop" data-search-close></div>' +
      '<div class="qad-search-dialog" role="dialog" aria-modal="true" aria-labelledby="qad-search-title">' +
        '<div class="qad-search-input-row">' +
          '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" aria-hidden="true"><circle cx="11" cy="11" r="7"></circle><path d="M20 20l-4.2-4.2"></path></svg>' +
          '<input id="qad-search-input" type="search" autocomplete="off" spellcheck="false" placeholder="搜索组件、图标或文档…" aria-label="全站搜索">' +
          '<kbd>ESC</kbd>' +
        '</div>' +
        '<div class="qad-search-results" id="qad-search-results"></div>' +
        '<div class="qad-search-footer"><span>↑↓ 选择 · Enter 打开 · Esc 关闭</span><a href="' + siteUrl('icons/index.html') + '">浏览全部 848 个图标 →</a></div>' +
      '</div>';
    modal.querySelector('.qad-search-dialog').setAttribute('aria-label', '全站搜索');
    document.body.appendChild(modal);
    input = modal.querySelector('#qad-search-input');
    results = modal.querySelector('#qad-search-results');
    input.addEventListener('input', function () { renderResults(input.value.trim()); });
    input.addEventListener('keydown', function (event) {
      if (event.key === 'Escape') { event.preventDefault(); closeSearch(); return; }
      if (event.key === 'ArrowDown' || event.key === 'ArrowUp') {
        event.preventDefault();
        if (!resultItems.length) return;
        selected = (selected + (event.key === 'ArrowDown' ? 1 : resultItems.length - 1)) % resultItems.length;
        highlight();
        return;
      }
      if (event.key === 'Enter') {
        event.preventDefault();
        if (selected >= 0 && resultItems[selected]) { window.location.href = resultItems[selected].getAttribute('href'); }
        else if (resultItems.length) { window.location.href = resultItems[0].getAttribute('href'); }
      }
    });
    modal.addEventListener('mousedown', function (event) {
      if (event.target.closest('[data-search-close]')) closeSearch();
    });
  }
  function highlight() {
    resultItems.forEach(function (item, i) { item.classList.toggle('selected', i === selected); });
    if (selected >= 0 && resultItems[selected]) resultItems[selected].scrollIntoView({ block: 'nearest' });
  }
  function addGroup(title, entries) {
    if (!entries.length) return;
    var group = el('div', { 'class': 'qad-search-group' });
    group.appendChild(el('h3', null, title));
    entries.forEach(function (entry) {
      var a = el('a', { 'class': 'qad-search-item', href: siteUrl(entry.href) });
      if (entry.glyph) { var glyph = el('span', { 'class': 'qad-search-glyph' }); glyph.appendChild(entry.glyph); a.appendChild(glyph); }
      a.appendChild(el('span', null, entry.label));
      if (entry.meta) a.appendChild(el('small', null, entry.meta));
      group.appendChild(a);
      resultItems.push(a);
    });
    results.appendChild(group);
  }
  function renderResults(query) {
    results.innerHTML = ''; resultItems = []; selected = -1;
    var q = query.toLowerCase();
    var allPages = (index.pages || []).map(function (p) { return { label: p.title, href: p.href, meta: p.meta || '文档', glyph: iconSvg('page'), raw: p }; });
    var allComponents = (index.components || []).map(function (c) { return { label: c.name + (c.label ? ' · ' + c.label : ''), href: c.href, meta: c.category || '组件', glyph: iconSvg('component'), raw: c }; });
    var allIcons = (index.icons || []).map(function (n) { return { label: n, href: 'icons/index.html?icon=' + encodeURIComponent(n), meta: '图标', glyph: iconSvg('icon'), raw: n }; });
    if (!q) {
      addGroup('页面', allPages.slice(0, 5));
      addGroup('常用组件', allComponents.slice(0, 8));
      addGroup('热门图标', allIcons.slice(0, 4));
    } else {
      var pages = allPages.filter(function (p) { return (p.label + ' ' + p.meta + ' ' + (p.raw && p.raw.desc || '')).toLowerCase().indexOf(q) >= 0; });
      var comps = allComponents.filter(function (c) { var r = c.raw; return (c.label + ' ' + (r.category || '') + ' ' + (r.desc || '') + ' ' + (r.keywords || '')).toLowerCase().indexOf(q) >= 0; });
      var icons = allIcons.filter(function (ic) { return ic.raw.toLowerCase().indexOf(q) >= 0; });
      addGroup('页面', pages.slice(0, 4));
      addGroup('组件', comps.slice(0, 8));
      addGroup('图标', icons.slice(0, 8));
      if (icons.length > 8) {
        var more = el('a', { 'class': 'qad-search-item', href: siteUrl('icons/index.html?q=' + encodeURIComponent(query)) });
        more.appendChild(el('span', null, '查看全部 ' + icons.length + ' 个匹配图标 →'));
        results.appendChild(more); resultItems.push(more);
      }
      if (!resultItems.length) {
        results.appendChild(el('p', { 'class': 'qad-search-empty' }, '没有找到与 “' + query + '” 匹配的结果，试试组件名、图标名或中文分类。'));
      }
    }
    if (resultItems.length) { selected = 0; highlight(); }
  }
  function openSearch() {
    ensureModal();
    lastFocus = document.activeElement;
    modal.hidden = false;
    document.body.style.overflow = 'hidden';
    input.value = ''; renderResults('');
    window.requestAnimationFrame(function () { input.focus(); });
  }
  function closeSearch() {
    if (!modal) return;
    modal.hidden = true;
    document.body.style.overflow = '';
    if (lastFocus && lastFocus.focus) lastFocus.focus();
  }
  Array.prototype.forEach.call(document.querySelectorAll('[data-search-open]'), function (button) {
    button.addEventListener('click', openSearch);
  });
  document.addEventListener('keydown', function (event) {
    var target = event.target;
    var typing = target && (target.tagName === 'INPUT' || target.tagName === 'TEXTAREA' || target.isContentEditable);
    if ((event.metaKey || event.ctrlKey) && event.key.toLowerCase() === 'k') {
      if (document.getElementById('search')) return; // page-local component search owns the shortcut there
      event.preventDefault(); openSearch(); return;
    }
    if (event.key === 'Escape' && modal && !modal.hidden) closeSearch();
  });
})();
