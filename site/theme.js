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

    if (document.readyState === 'loading') {
        document.addEventListener('DOMContentLoaded', createToggle);
    } else {
        createToggle();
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
