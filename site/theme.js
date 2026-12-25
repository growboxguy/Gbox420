(function () {
    'use strict';

    var storageKey = 'gbox420-theme';
    var root = document.documentElement;
    var media = window.matchMedia ? window.matchMedia('(prefers-color-scheme: dark)') : null;
    var button = null;
    var navToggle = null;
    var scriptElement = document.currentScript || document.querySelector('script[src$="theme.js"]');
    var scriptSource = scriptElement ? scriptElement.src : '';
    var scriptIndex = scriptSource.lastIndexOf('theme.js');
    var siteRoot = scriptIndex >= 0 ? scriptSource.slice(0, scriptIndex) : '';

    if (!siteRoot) {
        var stylesheet = document.querySelector('link[rel="stylesheet"][href$="theme.css"]');
        var stylesheetSource = stylesheet ? stylesheet.href : '';
        var stylesheetIndex = stylesheetSource.lastIndexOf('theme.css');
        siteRoot = stylesheetIndex >= 0 ? stylesheetSource.slice(0, stylesheetIndex) : '';
    }

    function siteUrl(path) {
        return siteRoot ? siteRoot + path : path;
    }

    var navigation = [
        { label: 'Home', path: 'index.html' },
        { label: 'Announcements', path: 'announcements.html' },
        { label: 'Grow tent', path: 'box.html' },
        {
            label: 'Arduino automation', path: 'arduino.html', children: [
                { label: 'Main module', path: 'arduino/main-module.html' },
                { label: 'Reservoir module', path: 'arduino/reservoir-module.html' },
                { label: 'Hempy module', path: 'hempy-bucket/hempy-module.html' },
                { label: 'Aeroponics module', path: 'aeroponics/aero-module.html' },
                { label: 'Data exchange', path: 'arduino/data-exchange.html' },
                { label: 'Arduino IDE', path: 'arduino/arduinoIDE.html' },
                { label: 'Visual Studio Code', path: 'arduino/visual-studio-code.html' }
            ]
        },
        {
            label: 'Home Assistant', path: 'home-assistant.html', children: [
                { label: 'Installation', path: 'home-assistant/installation.html' },
                { label: 'Add-ons', path: 'home-assistant/add-ons.html' },
                { label: 'Dashboards', path: 'home-assistant/dashboards.html' },
                { label: 'Router', path: 'home-assistant/router.html' }
            ]
        },
        {
            label: 'LED lights', path: 'lights.html', children: [
                { label: 'LED strips', path: 'lights/led-strips.html' },
                { label: 'Simple LED COB', path: 'lights/simple-led-cob.html' }
            ]
        },
        {
            label: 'Hempy buckets', path: 'hempy-bucket.html', children: [
                { label: 'Bucket', path: 'hempy-bucket/bucket.html' },
                { label: 'Grow medium', path: 'hempy-bucket/grow-medium.html' },
                { label: 'Hempy module', path: 'hempy-bucket/hempy-module.html' },
                { label: 'Hempy table', path: 'hempy-bucket/hempy-table.html' },
                { label: 'Irrigation', path: 'hempy-bucket/irrigation.html' },
                { label: 'Weight platform', path: 'hempy-bucket/weight-platform.html' },
                { label: 'Weight scale', path: 'hempy-bucket/weight-scale.html' }
            ]
        },
        {
            label: 'Aeroponics', path: 'aeroponics.html', children: [
                { label: 'Aero module', path: 'aeroponics/aero-module.html' },
                { label: 'Maintenance', path: 'aeroponics/maintenance.html' },
                { label: 'Misting loop', path: 'aeroponics/misting-loop.html' },
                { label: 'Pressure pump', path: 'aeroponics/pressure-pump.html' },
                { label: 'Spray bypass', path: 'aeroponics/spray-bypass.html' },
                { label: 'Tank', path: 'aeroponics/tank.html' },
                { label: 'Tote', path: 'aeroponics/tote.html' }
            ]
        },
        { label: 'Nutrients', path: 'nutrients.html' },
        { label: 'Power and UPS', path: 'power-and-ups.html' },
        { label: 'Ventilation', path: 'ventilation.html' },
        {
            label: 'ESPHome other', path: 'esphome.html', children: [
                { label: 'Gate opener', path: 'esphome/esphome_gate.html' },
                { label: 'Hempy Standalone', path: 'esphome/esphome_hempy.html' },
                { label: 'Serial Relay', path: 'esphome/esphome_serialrelay.html' }
            ]
        }
    ];

    // Build the search manifest from the navigation so new guides are included
    // automatically. The documentation page is not part of the sidebar menu.
    var searchPages = [];
    var searchIndex = [];
    var searchIndexPromise = null;
    var searchIndexErrors = 0;
    var searchInput = null;
    var searchForm = null;
    var searchResults = null;
    var searchResultList = null;
    var searchStatus = null;
    var searchTimer = null;
    var searchRequest = 0;
    var activeSearchResult = -1;

    function addSearchPage(item) {
        if (searchPages.indexOf(item.path) === -1) {
            searchPages.push(item.path);
        }
        if (item.children) {
            item.children.forEach(addSearchPage);
        }
    }

    navigation.forEach(addSearchPage);
    if (searchPages.indexOf('docs/index.html') === -1) {
        searchPages.push('docs/index.html');
    }

    function isCurrentPage(path) {
        if (!siteRoot) return false;
        return new URL(path, siteRoot).pathname === window.location.pathname;
    }

    function createNavigationItem(item) {
        var listItem = document.createElement('li');
        var link = document.createElement('a');
        var current = isCurrentPage(item.path);
        link.href = siteUrl(item.path);
        link.className = 'nav-link' + (current ? ' active' : '');
        link.textContent = item.label;
        if (current) link.setAttribute('aria-current', 'page');
        listItem.appendChild(link);
        if (item.children) {
            var submenu = document.createElement('ul');
            submenu.className = 'submenu';
            item.children.forEach(function (child) {
                submenu.appendChild(createNavigationItem(child));
            });
            listItem.appendChild(submenu);
        }
        return listItem;
    }

    function createNavigation() {
        var sidebar = document.querySelector('.sidebar');
        if (!sidebar) return;
        var oldNavigation = sidebar.querySelector('.sidebar-nav');
        if (oldNavigation) oldNavigation.remove();
        var navigationElement = document.createElement('nav');
        navigationElement.className = 'sidebar-nav';
        navigationElement.id = 'sidebar-nav';
        navigationElement.setAttribute('aria-label', 'Main navigation');
        var list = document.createElement('ul');
        navigation.forEach(function (item) {
            list.appendChild(createNavigationItem(item));
        });
        navigationElement.appendChild(list);
        sidebar.appendChild(navigationElement);
    }

    function cleanSearchText(value) {
        return (value || '').replace(/\s+/g, ' ').trim();
    }

    function searchPageTitle(doc) {
        return cleanSearchText(doc.title).replace(/^Gbox420\s*-\s*/i, '') || 'Gbox420';
    }

    function searchHeadingId(heading) {
        if (heading.id) return heading.id;
        var anchor = heading.querySelector('a[href^="#"]');
        if (anchor) return anchor.getAttribute('href').slice(1);
        var sibling = heading.previousElementSibling;
        while (sibling) {
            if (sibling.id) return sibling.id;
            if (/^H[1-6]$/.test(sibling.tagName)) break;
            sibling = sibling.previousElementSibling;
        }
        return '';
    }

    function parseSearchPage(doc, path) {
        var isRedirect = Array.prototype.some.call(doc.querySelectorAll('meta[http-equiv]'), function (meta) {
            return (meta.getAttribute('http-equiv') || '').toLowerCase() === 'refresh';
        });
        if (isRedirect) return null;

        var main = doc.querySelector('main.main-content') || doc.body;
        if (!main) return null;
        var copy = main.cloneNode(true);
        Array.prototype.forEach.call(copy.querySelectorAll('script, style, noscript, iframe, .sidebar, .site-footer, .footer, .toc'), function (element) {
            element.remove();
        });

        var headings = [];
        Array.prototype.forEach.call(copy.querySelectorAll('h1, h2, h3, h4, h5, h6'), function (heading) {
            var text = cleanSearchText(heading.textContent);
            if (text) headings.push({ text: text, id: searchHeadingId(heading) });
        });
        var title = searchPageTitle(doc);
        var text = cleanSearchText(copy.textContent);
        var headingText = headings.map(function (heading) { return heading.text; }).join(' ');
        return {
            path: path,
            url: siteUrl(path),
            title: title,
            text: text,
            headings: headings,
            searchText: cleanSearchText(title + ' ' + headingText + ' ' + text).toLowerCase()
        };
    }

    function indexSearchPage(path) {
        if (isCurrentPage(path)) {
            return Promise.resolve(parseSearchPage(document, path));
        }
        if (!window.fetch || !window.DOMParser) {
            return Promise.reject(new Error('Search indexing is unavailable.'));
        }
        return window.fetch(siteUrl(path), { credentials: 'same-origin' })
            .then(function (response) {
                if (!response.ok) throw new Error('Unable to load ' + path);
                return response.text();
            })
            .then(function (html) {
                return parseSearchPage(new DOMParser().parseFromString(html, 'text/html'), path);
            });
    }

    function loadSearchIndex() {
        if (searchIndexPromise) return searchIndexPromise;
        var queue = searchPages.slice();
        var workers = [];
        var workerCount = Math.min(6, queue.length);
        for (var i = 0; i < workerCount; i += 1) {
            workers.push((function worker() {
                if (!queue.length) return Promise.resolve();
                var path = queue.shift();
                return Promise.resolve()
                    .then(function () { return indexSearchPage(path); })
                    .catch(function () {
                        searchIndexErrors += 1;
                        return null;
                    })
                    .then(function (page) {
                        if (page) searchIndex.push(page);
                        return worker();
                    });
            }()));
        }
        searchIndexPromise = Promise.all(workers).then(function () {
            searchIndex.sort(function (a, b) { return a.title.localeCompare(b.title); });
            return searchIndex;
        });
        return searchIndexPromise;
    }

    function searchSnippet(text, terms) {
        var lower = text.toLowerCase();
        var position = -1;
        terms.forEach(function (term) {
            var index = lower.indexOf(term);
            if (index !== -1 && (position === -1 || index < position)) position = index;
        });
        if (position === -1) {
            return text.length > 150 ? text.slice(0, 150) + '…' : text;
        }
        var start = Math.max(0, position - 55);
        var end = Math.min(text.length, position + 145);
        return (start > 0 ? '…' : '') + text.slice(start, end) + (end < text.length ? '…' : '');
    }

    function findSearchMatches(query) {
        var terms = query.toLowerCase().split(/\s+/).filter(function (term) { return term; });
        var matches = [];
        searchIndex.forEach(function (page) {
            var matchesAll = terms.every(function (term) { return page.searchText.indexOf(term) !== -1; });
            if (!matchesAll) return;

            var score = 0;
            var title = page.title.toLowerCase();
            var headings = page.headings.map(function (heading) { return heading.text; }).join(' ').toLowerCase();
            var text = page.text.toLowerCase();
            var matchedHeading = null;
            terms.forEach(function (term) {
                if (title.indexOf(term) !== -1) score += 12;
                if (headings.indexOf(term) !== -1) score += 6;
                if (text.indexOf(term) !== -1) score += 1;
            });
            page.headings.forEach(function (heading) {
                var headingText = heading.text.toLowerCase();
                if (!matchedHeading && terms.every(function (term) { return headingText.indexOf(term) !== -1; })) {
                    matchedHeading = heading;
                }
            });
            matches.push({ page: page, score: score, heading: matchedHeading, terms: terms });
        });
        matches.sort(function (a, b) {
            return b.score - a.score || a.page.title.localeCompare(b.page.title);
        });
        return matches.slice(0, 8);
    }

    function getSearchLinks() {
        if (!searchResultList || !searchResults || searchResults.hidden) return [];
        return Array.prototype.slice.call(searchResultList.querySelectorAll('a.search-result'));
    }

    function setActiveSearchResult(index) {
        var links = getSearchLinks();
        links.forEach(function (link) { link.classList.remove('active'); });
        activeSearchResult = index;
        if (links[index]) links[index].classList.add('active');
    }

    function hideSearchResults() {
        if (!searchResults || !searchInput) return;
        searchResults.hidden = true;
        searchInput.setAttribute('aria-expanded', 'false');
        activeSearchResult = -1;
    }

    function renderSearchResults(query, navigateFirst) {
        var matches = findSearchMatches(query);
        searchResultList.innerHTML = '';
        activeSearchResult = -1;
        searchResults.hidden = false;
        searchInput.setAttribute('aria-expanded', 'true');

        if (!matches.length) {
            searchStatus.textContent = 'No results for “' + query + '”.' + (searchIndexErrors ? ' Some pages could not be loaded.' : '');
            return;
        }
        searchStatus.textContent = matches.length + (matches.length === 1 ? ' result' : ' results') + (searchIndexErrors ? ' · some pages unavailable' : '');

        matches.forEach(function (match, index) {
            var link = document.createElement('a');
            link.className = 'search-result';
            var anchor = match.heading && match.heading.id ? '#' + match.heading.id : '';
            link.href = match.page.url + anchor;
            link.title = match.page.title;

            var title = document.createElement('span');
            title.className = 'search-result-title';
            title.textContent = match.heading ? match.heading.text : match.page.title;
            var snippet = document.createElement('span');
            snippet.className = 'search-result-snippet';
            var text = searchSnippet(match.page.text, match.terms);
            snippet.textContent = match.heading ? match.page.title + ' · ' + text : text;
            link.appendChild(title);
            link.appendChild(snippet);
            link.addEventListener('focus', function () { setActiveSearchResult(index); });
            link.addEventListener('click', hideSearchResults);
            searchResultList.appendChild(link);
        });

        if (navigateFirst) {
            var firstLink = getSearchLinks()[0];
            if (firstLink) {
                hideSearchResults();
                window.location.href = firstLink.href;
            }
        }
    }

    function performSearch(navigateFirst) {
        if (!searchInput) return;
        var query = cleanSearchText(searchInput.value);
        var request = ++searchRequest;
        if (searchTimer) {
            clearTimeout(searchTimer);
            searchTimer = null;
        }
        if (!query) {
            hideSearchResults();
            searchResultList.innerHTML = '';
            return;
        }

        searchResults.hidden = false;
        searchInput.setAttribute('aria-expanded', 'true');
        searchStatus.textContent = 'Searching all pages…';
        searchResultList.innerHTML = '';
        Promise.resolve()
            .then(loadSearchIndex)
            .then(function () {
                if (request !== searchRequest) return;
                renderSearchResults(query, navigateFirst);
            })
            .catch(function () {
                if (request !== searchRequest) return;
                searchStatus.textContent = 'Search is unavailable in this browser.';
            });
    }

    function createSearch(sidebar) {
        if (sidebar.querySelector('.site-search')) return;
        searchForm = document.createElement('form');
        searchForm.className = 'site-search';
        searchForm.setAttribute('role', 'search');

        var label = document.createElement('label');
        label.className = 'visually-hidden';
        label.textContent = 'Search all Gbox420 pages';
        searchInput = document.createElement('input');
        searchInput.type = 'search';
        searchInput.className = 'site-search-input';
        searchInput.placeholder = 'Search all pages…';
        searchInput.setAttribute('aria-label', 'Search all Gbox420 pages');
        searchInput.setAttribute('autocomplete', 'off');
        searchInput.setAttribute('spellcheck', 'false');
        searchInput.setAttribute('aria-controls', 'site-search-results');
        searchInput.setAttribute('aria-expanded', 'false');

        searchResults = document.createElement('div');
        searchResults.id = 'site-search-results';
        searchResults.className = 'search-results';
        searchResults.setAttribute('role', 'region');
        searchResults.setAttribute('aria-label', 'Search results');
        searchResults.hidden = true;
        searchStatus = document.createElement('p');
        searchStatus.className = 'search-status';
        searchStatus.setAttribute('aria-live', 'polite');
        searchResultList = document.createElement('div');
        searchResultList.className = 'search-result-list';
        searchResults.appendChild(searchStatus);
        searchResults.appendChild(searchResultList);

        searchForm.appendChild(label);
        searchForm.appendChild(searchInput);
        var navigationElement = sidebar.querySelector('.sidebar-nav');
        sidebar.insertBefore(searchForm, navigationElement || null);
        document.body.appendChild(searchResults);

        searchInput.addEventListener('input', function () {
            if (searchTimer) clearTimeout(searchTimer);
            searchTimer = setTimeout(function () { performSearch(false); }, 150);
        });
        searchInput.addEventListener('focus', function () {
            if (cleanSearchText(searchInput.value)) performSearch(false);
        });
        searchInput.addEventListener('keydown', function (event) {
            if (event.key === 'ArrowDown' || event.key === 'ArrowUp') {
                var links = getSearchLinks();
                if (!links.length) return;
                event.preventDefault();
                var direction = event.key === 'ArrowDown' ? 1 : -1;
                var next = activeSearchResult === -1 ? (direction === 1 ? 0 : links.length - 1) : activeSearchResult + direction;
                next = (next + links.length) % links.length;
                setActiveSearchResult(next);
                links[next].focus();
            } else if (event.key === 'Escape') {
                searchInput.value = '';
                hideSearchResults();
            } else if (event.key === 'Enter') {
                event.preventDefault();
                performSearch(true);
            }
        });
        searchResults.addEventListener('keydown', function (event) {
            if (event.key === 'ArrowDown' || event.key === 'ArrowUp') {
                var links = getSearchLinks();
                if (!links.length) return;
                event.preventDefault();
                var direction = event.key === 'ArrowDown' ? 1 : -1;
                var current = links.indexOf(document.activeElement);
                var next = current === -1 ? 0 : current + direction;
                next = (next + links.length) % links.length;
                setActiveSearchResult(next);
                links[next].focus();
            } else if (event.key === 'Escape') {
                searchInput.value = '';
                hideSearchResults();
                searchInput.focus();
            }
        });
        searchForm.addEventListener('submit', function (event) {
            event.preventDefault();
            performSearch(true);
        });
        document.addEventListener('click', function (event) {
            if (searchResults.hidden || searchResults.contains(event.target) || event.target === searchInput) return;
            hideSearchResults();
        });
        window.addEventListener('pageshow', function (event) {
            if (event.persisted) hideSearchResults();
        });
    }

    function savedTheme() {
        try {
            var value = window.localStorage.getItem(storageKey);
            return value === 'light' || value === 'dark' ? value : null;
        } catch (error) {
            return null;
        }
    }

    function systemTheme() {
        return media && media.matches ? 'dark' : 'light';
    }

    function currentTheme() {
        return root.getAttribute('data-theme') || systemTheme();
    }

    var sunIcon = '<svg viewBox="0 0 24 24" width="20" height="20" aria-hidden="true" focusable="false"><circle cx="12" cy="12" r="4" fill="none" stroke="currentColor" stroke-width="2"/><path d="M12 2v2M12 20v2M4.93 4.93l1.42 1.42M17.66 17.66l1.42 1.42M2 12h2M20 12h2M4.93 19.07l1.42-1.42M17.66 6.34l1.42-1.42" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"/></svg>';
    var moonIcon = '<svg viewBox="0 0 24 24" width="20" height="20" aria-hidden="true" focusable="false"><path d="M20.5 14.2A8.5 8.5 0 0 1 9.8 3.5 8.5 8.5 0 1 0 20.5 14.2Z" fill="none" stroke="currentColor" stroke-width="2" stroke-linejoin="round"/></svg>';
    var menuIcon = '<svg viewBox="0 0 24 24" width="20" height="20" aria-hidden="true" focusable="false"><path d="M4 6h16M4 12h16M4 18h16" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"/></svg>';

    function updateButton() {
        if (!button) {
            return;
        }
        var isDark = currentTheme() === 'dark';
        button.innerHTML = isDark ? sunIcon : moonIcon;
        button.setAttribute('aria-label', isDark ? 'Switch to light mode' : 'Switch to dark mode');
        button.setAttribute('aria-pressed', String(isDark));
        button.setAttribute('title', isDark ? 'Use light theme' : 'Use dark theme');
    }

    function setTheme(theme) {
        root.setAttribute('data-theme', theme);
        try {
            window.localStorage.setItem(storageKey, theme);
        } catch (error) {
            // The toggle still works when storage is unavailable.
        }
        updateButton();
    }

    var initialTheme = savedTheme();
    if (initialTheme) {
        root.setAttribute('data-theme', initialTheme);
    }

    function createSidebarControls() {
        var sidebar = document.querySelector('.sidebar');
        if (!sidebar) {
            return;
        }
        var heading = sidebar.querySelector('h2');
        if (!heading) {
            return;
        }

        var header = document.createElement('div');
        header.className = 'sidebar-header';
        heading.parentNode.insertBefore(header, heading);
        header.appendChild(heading);

        var controls = document.createElement('div');
        controls.className = 'sidebar-controls';

        navToggle = document.createElement('button');
        navToggle.type = 'button';
        navToggle.className = 'nav-toggle';
        navToggle.innerHTML = menuIcon;
        navToggle.setAttribute('aria-expanded', 'false');
        navToggle.setAttribute('aria-controls', 'sidebar-nav');
        navToggle.setAttribute('aria-label', 'Toggle navigation menu');
        navToggle.addEventListener('click', function () {
            var open = sidebar.classList.toggle('nav-open');
            navToggle.setAttribute('aria-expanded', String(open));
        });
        controls.appendChild(navToggle);

        button = document.createElement('button');
        button.type = 'button';
        button.className = 'theme-toggle';
        button.addEventListener('click', function () {
            setTheme(currentTheme() === 'dark' ? 'light' : 'dark');
        });
        controls.appendChild(button);
        header.appendChild(controls);

        createSearch(sidebar);
        updateButton();
    }

    function isHeadingExcludedFromToc(heading, main) {
        if (heading.classList && heading.classList.contains('toc-exclude')) return true;
        var element = heading.parentNode;
        while (element && element !== main) {
            if (element.classList && (element.classList.contains('header') || element.classList.contains('toc') || element.classList.contains('toc-exclude'))) {
                return true;
            }
            element = element.parentNode;
        }
        return false;
    }

    function tocHeadingId(heading, main) {
        var id = heading.id;
        var anchor = heading.querySelector('a[href^="#"]');
        if (!id && anchor) {
            id = anchor.getAttribute('href').slice(1);
        }
        if (!id) {
            var sibling = heading.previousElementSibling;
            while (sibling) {
                if (/^H[1-6]$/.test(sibling.tagName)) break;
                if (sibling.id) {
                    id = sibling.id;
                    break;
                }
                sibling = sibling.previousElementSibling;
            }
        }
        if (!id) {
            var parent = heading.parentElement;
            while (parent && parent !== main) {
                if (parent.id && parent.querySelector('h1, h2, h3, h4, h5, h6') === heading) {
                    id = parent.id;
                    break;
                }
                parent = parent.parentElement;
            }
        }
        if (id) {
            if (!document.getElementById(id)) heading.id = id;
            return id;
        }

        var base = cleanSearchText(heading.textContent).toLowerCase()
            .replace(/[^a-z0-9]+/g, '-')
            .replace(/^-+|-+$/g, '') || 'section';
        id = base;
        var suffix = 2;
        while (document.getElementById(id)) {
            id = base + '-' + suffix;
            suffix += 1;
        }
        heading.id = id;
        return id;
    }

    function buildTocTree(items) {
        var root = { level: 0, children: [] };
        var stack = [root];
        items.forEach(function (item) {
            while (stack.length > 1 && item.level <= stack[stack.length - 1].level) {
                stack.pop();
            }
            var node = { level: item.level, item: item, children: [] };
            stack[stack.length - 1].children.push(node);
            stack.push(node);
        });
        return root.children;
    }

    function renderTocList(nodes) {
        var list = document.createElement('ul');
        nodes.forEach(function (node) {
            var listItem = document.createElement('li');
            var link = document.createElement('a');
            link.href = '#' + node.item.id;
            link.textContent = node.item.text;
            listItem.appendChild(link);
            if (node.children.length) {
                var sublist = renderTocList(node.children);
                sublist.className = 'toc-sublist';
                listItem.appendChild(sublist);
            }
            list.appendChild(listItem);
        });
        return list;
    }

    function createTableOfContents() {
        var main = document.querySelector('main.main-content');
        if (!main) return;
        var headings = Array.prototype.filter.call(
            main.querySelectorAll('h1, h2, h3, h4, h5, h6'),
            function (heading) {
                return !isHeadingExcludedFromToc(heading, main) && cleanSearchText(heading.textContent);
            }
        );
        if (!headings.length) return;

        var items = headings.map(function (heading) {
            return {
                level: parseInt(heading.tagName.charAt(1), 10),
                id: tocHeadingId(heading, main),
                text: cleanSearchText(heading.textContent)
            };
        });
        var toc = main.querySelector('.toc');
        if (!toc) {
            toc = document.createElement('nav');
            toc.className = 'toc';
            var header = main.querySelector('.header');
            if (header) {
                header.parentNode.insertBefore(toc, header.nextSibling);
            } else {
                main.insertBefore(toc, main.firstChild);
            }
        }

        var previous = toc.previousElementSibling;
        if (previous && previous.tagName === 'P' &&
            cleanSearchText(previous.textContent).toLowerCase() === 'table of contents') {
            previous.parentNode.removeChild(previous);
        }
        toc.innerHTML = '';
        toc.setAttribute('aria-label', 'Table of contents');
        if (toc.tagName !== 'NAV') toc.setAttribute('role', 'navigation');
        var title = document.createElement('p');
        title.className = 'toc-title';
        title.textContent = 'Table of contents';
        toc.appendChild(title);
        toc.appendChild(renderTocList(buildTocTree(items)));
        toc.setAttribute('data-toc-generated', 'true');
    }

    function createFooter() {
        var main = document.querySelector('main.main-content');
        if (!main || main.querySelector('.site-footer')) {
            return;
        }

        var homeHref = siteUrl('index.html');
        var imagePrefix = siteUrl('images/home/');
        var footer = document.createElement('footer');
        footer.className = 'site-footer';

        var icons = document.createElement('nav');
        icons.className = 'footer-icons';
        icons.setAttribute('aria-label', 'Project links');
        var links = [
            ['https://www.facebook.com/Gbox420-1495966037151416/', 'Facebook', '28-why-did-i-write-this-guide-56692cf4.png'],
            ['https://github.com/growboxguy/Gbox420', 'GitHub', '29-why-did-i-write-this-guide-5c596ed0.png'],
            ['https://www.patreon.com/growboxguy', 'Patreon', '30-why-did-i-write-this-guide-18e43503.png'],
            ['https://twitter.com/growboxguy', 'Twitter', '31-why-did-i-write-this-guide-eda197d5.png'],
            ['https://www.tumblr.com/blog/growboxguy', 'Tumblr', '32-why-did-i-write-this-guide-529a06d2.png'],
            ['mailto:GrowBoxGuy@gmail.com', 'Email', '33-why-did-i-write-this-guide-523ccbd4.png'],
            [homeHref, 'Home', '34-why-did-i-write-this-guide-ab0962d3.png']
        ];
        links.forEach(function (link) {
            var anchor = document.createElement('a');
            anchor.href = link[0];
            anchor.setAttribute('aria-label', link[1]);
            var image = document.createElement('img');
            image.src = imagePrefix + link[2];
            image.alt = link[1];
            image.width = 40;
            image.height = 40;
            anchor.appendChild(image);
            icons.appendChild(anchor);
        });

        var credit = document.createElement('p');
        credit.className = 'footer-credit';
        credit.appendChild(document.createTextNode('Project by GrowBoxGuy | '));
        var homeTextLink = document.createElement('a');
        homeTextLink.href = 'https://growboxguy.github.io/Gbox420';
        homeTextLink.textContent = 'Home';
        credit.appendChild(homeTextLink);
        credit.appendChild(document.createTextNode(' | '));
        var githubTextLink = document.createElement('a');
        githubTextLink.href = 'https://github.com/growboxguy/Gbox420';
        githubTextLink.textContent = 'GitHub';
        credit.appendChild(githubTextLink);
        credit.appendChild(document.createTextNode(' | '));
        var documentationLink = document.createElement('a');
        documentationLink.href = 'https://growboxguy.github.io/Gbox420/docs/';
        documentationLink.textContent = 'Doxygen Code documentation';
        credit.appendChild(documentationLink);

        footer.appendChild(icons);
        footer.appendChild(credit);
        main.appendChild(footer);
    }

    function initializePage() {
        createNavigation();
        createSidebarControls();
        createTableOfContents();
        createFooter();
    }

    if (document.readyState === 'loading') {
        document.addEventListener('DOMContentLoaded', initializePage);
    } else {
        initializePage();
    }

    function handleSystemChange() {
        if (!savedTheme()) {
            updateButton();
        }
    }

    if (media) {
        if (media.addEventListener) {
            media.addEventListener('change', handleSystemChange);
        } else if (media.addListener) {
            media.addListener(handleSystemChange);
        }
    }
}());
