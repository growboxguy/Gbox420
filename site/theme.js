(function () {
    'use strict';

    var storageKey = 'gbox420-theme';
    var root = document.documentElement;
    var media = window.matchMedia ? window.matchMedia('(prefers-color-scheme: dark)') : null;
    var button = null;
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
        { label: 'Arduino automation', path: 'arduino.html', children: [
            { label: 'Main module', path: 'arduino/main-module.html' },
            { label: 'Main module extension', path: 'arduino/dc-side.html' },
            { label: 'Reservoir module', path: 'arduino/reservoir-module.html' },
            { label: 'Hempy module', path: 'hempy-bucket/hempy-module.html' },
            { label: 'Aeroponics module', path: 'aeroponics/aero-module.html' },
            { label: 'Arduino IDE', path: 'arduino/arduinoIDE.html' },
            { label: 'Visual Studio Code', path: 'arduino/visual-studio-code.html' }
        ] },
        { label: 'ESPHome', path: 'esphome.html', children: [
            { label: 'Main module', path: 'esphome/esphome_main.html' },
            { label: 'ESPHome gate', path: 'esphome/esphome_gate.html' },
            { label: 'ESPHome hempy', path: 'esphome/esphome_hempy.html' }
        ] },
        { label: 'Home Assistant', path: 'home-assistant.html', children: [
            { label: 'Installation', path: 'home-assistant/installation.html' },
            { label: 'Add-ons', path: 'home-assistant/add-ons.html' },
            { label: 'Dashboards', path: 'home-assistant/dashboards.html' },
            { label: 'Router', path: 'home-assistant/router.html' }
        ] },
        { label: 'Hempy buckets', path: 'hempy-bucket.html', children: [
            { label: 'Bucket', path: 'hempy-bucket/bucket.html' },
            { label: 'Grow medium', path: 'hempy-bucket/grow-medium.html' },
            { label: 'Hempy module', path: 'hempy-bucket/hempy-module.html' },
            { label: 'Hempy table', path: 'hempy-bucket/hempy-table.html' },
            { label: 'Irrigation', path: 'hempy-bucket/irrigation.html' },
            { label: 'Weight platform', path: 'hempy-bucket/weight-platform.html' },
            { label: 'Weight scale', path: 'hempy-bucket/weight-scale.html' }
        ] },
        { label: 'Aeroponics', path: 'aeroponics.html', children: [
            { label: 'Aero module', path: 'aeroponics/aero-module.html' },
            { label: 'Maintenance', path: 'aeroponics/maintenance.html' },
            { label: 'Misting loop', path: 'aeroponics/misting-loop.html' },
            { label: 'Pressure pump', path: 'aeroponics/pressure-pump.html' },
            { label: 'Spray bypass', path: 'aeroponics/spray-bypass.html' },
            { label: 'Tank', path: 'aeroponics/tank.html' },
            { label: 'Tote', path: 'aeroponics/tote.html' }
        ] },
        { label: 'LED lights', path: 'lights.html', children: [
            { label: 'LED strips', path: 'lights/led-strips.html' },
            { label: 'Simple LED COB', path: 'lights/simple-led-cob.html' }
        ] },
        { label: 'Nutrients', path: 'nutrients.html' },
        { label: 'Power and UPS', path: 'power-and-ups.html' },
        { label: 'Ventilation', path: 'ventilation.html' }
    ];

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
        navigationElement.setAttribute('aria-label', 'Main navigation');
        var list = document.createElement('ul');
        navigation.forEach(function (item) {
            list.appendChild(createNavigationItem(item));
        });
        navigationElement.appendChild(list);
        sidebar.appendChild(navigationElement);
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

    function updateButton() {
        if (!button) {
            return;
        }
        var isDark = currentTheme() === 'dark';
        button.textContent = isDark ? 'Switch to light mode' : 'Switch to dark mode';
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

    function createToggle() {
        var sidebar = document.querySelector('.sidebar');
        if (!sidebar) {
            return;
        }

        button = document.createElement('button');
        button.type = 'button';
        button.className = 'theme-toggle';
        button.addEventListener('click', function () {
            setTheme(currentTheme() === 'dark' ? 'light' : 'dark');
        });

        var heading = sidebar.querySelector('h2');
        if (heading) {
            heading.insertAdjacentElement('afterend', button);
        } else {
            sidebar.insertBefore(button, sidebar.firstChild);
        }
        updateButton();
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
        createToggle();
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
