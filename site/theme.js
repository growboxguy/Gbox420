(function () {
    'use strict';

    var storageKey = 'gbox420-theme';
    var root = document.documentElement;
    var media = window.matchMedia ? window.matchMedia('(prefers-color-scheme: dark)') : null;
    var button = null;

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

        var homeLink = document.querySelector('.sidebar a[href$="index.html"]');
        var homeHref = homeLink ? homeLink.getAttribute('href') : 'index.html';
        var imagePrefix = homeHref.slice(0, -'index.html'.length);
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
            image.src = imagePrefix + 'images/home/' + link[2];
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
