/* Icon gallery interactions: search, style filters, paging, selection and copy */
(function () {
  'use strict';
  var cards = Array.prototype.slice.call(document.querySelectorAll('.icon-card'));
  var input = document.getElementById('icon-search');
  var status = document.getElementById('icons-status');
  var empty = document.getElementById('icons-empty');
  var more = document.getElementById('icons-more');
  var tabs = Array.prototype.slice.call(document.querySelectorAll('[data-icon-style]'));
  var detail = document.getElementById('icon-detail');
  var pageSize = 240;
  var state = { style: 'all', query: '', limit: pageSize, selected: 'SearchOutlined' };
  var styleNames = { outlined: '线框风格 Outlined', filled: '实底风格 Filled', twotone: '双色风格 TwoTone' };

  function matches(card) {
    if (state.style !== 'all' && card.getAttribute('data-style') !== state.style) return false;
    if (!state.query) return true;
    return card.getAttribute('data-name').toLowerCase().indexOf(state.query) >= 0;
  }
  function applyFilters(resetLimit) {
    if (resetLimit) state.limit = pageSize;
    var matched = 0, shown = 0;
    cards.forEach(function (card) {
      var ok = matches(card);
      if (!ok) { card.hidden = true; return; }
      matched += 1;
      if (matched <= state.limit) { card.hidden = false; shown += 1; }
      else { card.hidden = true; }
    });
    var total = cards.length;
    if (state.style === 'all' && !state.query) {
      status.innerHTML = '显示全部 <b>' + total + '</b> 个图标，当前展示 <span class="muted">' + shown + '</span> 个，输入名称可快速筛选。';
    } else {
      status.innerHTML = '找到 <b>' + matched + '</b> 个匹配图标' + (matched > shown ? '，当前展示 <span class="muted">' + shown + '</span> 个' : '') + '。';
    }
    empty.hidden = matched !== 0;
    more.hidden = matched <= state.limit || matched === 0;
    if (!more.hidden) more.textContent = '显示更多（剩余 ' + (matched - shown) + ' 个）';
    if (matched === 0) {
      empty.textContent = '没有找到与 “' + (input.value.trim() || state.style) + '” 匹配的图标，换一个关键词试试。';
    }
  }
  function setStyle(style) {
    state.style = style;
    tabs.forEach(function (tab) {
      var selected = tab.getAttribute('data-icon-style') === style;
      tab.setAttribute('aria-selected', selected ? 'true' : 'false');
    });
    applyFilters(true);
  }
  function selectIcon(name, focusDetail) {
    var card = cards.find(function (c) { return c.getAttribute('data-name') === name; });
    if (!card) return;
    state.selected = name;
    cards.forEach(function (c) { c.setAttribute('aria-pressed', c === card ? 'true' : 'false'); });
    var style = card.getAttribute('data-style');
    var use = detail.querySelector('.icon-detail-preview use');
    use.setAttribute('href', '#i-' + name);
    var previewSvg = detail.querySelector('.icon-detail-preview svg');
    previewSvg.setAttribute('viewBox', card.getAttribute('data-viewbox'));
    detail.querySelector('.icon-detail-name').textContent = name;
    detail.querySelector('.icon-detail-style-name').textContent = styleNames[style] || style;
    detail.querySelector('.icon-detail-code').textContent = 'auto* icon = new AntIcon(QStringLiteral("' + name + '"));\nicon->setIconSize(24);';
    detail.setAttribute('data-selected-name', name);
    detail.setAttribute('data-selected-style', style);
    if (focusDetail) detail.scrollIntoView({ block: 'nearest', behavior: 'smooth' });
  }
  function rawSvg(name) {
    var symbol = document.getElementById('i-' + name);
    if (!symbol) return '';
    return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="' + symbol.getAttribute('viewBox') + '">' +
      symbol.innerHTML.replace(/<title[^>]*>.*?<\/title>/g, '') + '</svg>';
  }
  function feedback(button, label) {
    var old = button.getAttribute('data-label') || button.textContent;
    button.setAttribute('data-label', old);
    button.textContent = label;
    button.classList.add('copied');
    window.setTimeout(function () {
      button.textContent = button.getAttribute('data-label');
      button.classList.remove('copied');
    }, 1600);
  }
  cards.forEach(function (card) {
    card.addEventListener('click', function () { selectIcon(card.getAttribute('data-name'), window.matchMedia('(max-width: 980px)').matches); });
  });
  tabs.forEach(function (tab) {
    tab.addEventListener('click', function () { setStyle(tab.getAttribute('data-icon-style')); });
  });
  if (input) input.addEventListener('input', function () {
    state.query = input.value.trim().toLowerCase();
    applyFilters(true);
  });
  if (more) more.addEventListener('click', function () { state.limit += pageSize; applyFilters(false); });
  var copyName = document.getElementById('icon-copy-name');
  var copySvg = document.getElementById('icon-copy-svg');
  var copyUsage = document.getElementById('icon-copy-usage');
  if (copyName) copyName.addEventListener('click', function () {
    window.QAD.copyText(state.selected).then(function () { feedback(copyName, '已复制名称'); }).catch(function () {});
  });
  if (copySvg) copySvg.addEventListener('click', function () {
    window.QAD.copyText(rawSvg(state.selected)).then(function () { feedback(copySvg, '已复制 SVG'); }).catch(function () {});
  });
  if (copyUsage) copyUsage.addEventListener('click', function () {
    var code = detail.querySelector('.icon-detail-code').textContent;
    window.QAD.copyText(code).then(function () { feedback(copyUsage, '已复制用法'); }).catch(function () {});
  });
  document.addEventListener('keydown', function (event) {
    var t = event.target;
    if (event.key === '/' && !(t && (t.tagName === 'INPUT' || t.tagName === 'TEXTAREA' || t.isContentEditable))) {
      event.preventDefault();
      if (input) input.focus();
    }
  });
  var params = new URLSearchParams(window.location.search);
  var query = params.get('q');
  var icon = params.get('icon');
  if (query) { input.value = query; state.query = query.trim().toLowerCase(); }
  var styleParam = params.get('style');
  if (styleParam && ['outlined', 'filled', 'twotone'].indexOf(styleParam) >= 0) state.style = styleParam;
  tabs.forEach(function (tab) { tab.setAttribute('aria-selected', tab.getAttribute('data-icon-style') === state.style ? 'true' : 'false'); });
  if (icon) { state.query = ''; input.value = ''; state.style = 'all'; tabs.forEach(function (tab) { tab.setAttribute('aria-selected', tab.getAttribute('data-icon-style') === 'all' ? 'true' : 'false'); }); selectIcon(icon, false); }
  applyFilters(true);
})();
