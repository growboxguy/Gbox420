#!/usr/bin/env python3
"""Format mirrored HTML files with GitHub Pages style and navigation menu."""
import posixpath
import subprocess
import sys
from pathlib import Path
from bs4 import BeautifulSoup

SITE_DIR = Path(__file__).resolve().parent / "site"

# Navigation structure based on the original Google Sites page
NAV_STRUCTURE = [
    ("Home", "home.html", []),
    ("Announcements", "announcements.html", []),
    ("Grow tent", "box.html", []),
    ("Arduino automation", "arduino.html", [
        ("Main module", "arduino/main-module.html"),
        ("Main module extension", "arduino/dc-side.html"),
        ("Reservoir module", "arduino/reservoir-module.html"),
        ("Hempy module", "hempy-bucket/hempy-module.html"),
        ("Aeroponics module", "aeroponics/aero-module.html"),
        ("Arduino IDE", "arduino/arduinoIDE.html"),
        ("Visual Studio Code", "arduino/visual-studio-code.html"),
    ]),
    ("ESP-link", "esp-link.html", [
        ("ESP8266", "esp-link/esp8266.html"),
        ("ESP-01S", "esp-link/esp-01s.html"),
        ("ESP-link setup", "esp-link/esp-link-setup.html"),
        ("Logging", "esp-link/logging.html"),
        ("MQTT", "esp-link/mqtt.html"),
    ]),
    ("ESPHome", "esphome.html", [
        ("ESPHome gate", "esphome/esphome_gate.html"),
        ("ESPHome hempy", "esphome/esphome_hempy.html"),
    ]),
    ("Home Assistant", "home-assistant.html", [
        ("Installation", "home-assistant/installation.html"),
        ("Add-ons", "home-assistant/add-ons.html"),
        ("Dashboards", "home-assistant/dashboards.html"),
        ("Router", "home-assistant/router.html"),
    ]),
    ("Hempy buckets", "hempy-bucket.html", [
        ("Bucket", "hempy-bucket/bucket.html"),
        ("Grow medium", "hempy-bucket/grow-medium.html"),
        ("Hempy module", "hempy-bucket/hempy-module.html"),
        ("Hempy table", "hempy-bucket/hempy-table.html"),
        ("Irrigation", "hempy-bucket/irrigation.html"),
        ("Weight platform", "hempy-bucket/weight-platform.html"),
        ("Weight scale", "hempy-bucket/weight-scale.html"),
    ]),
    ("Aeroponics", "aeroponics.html", [
        ("Aero module", "aeroponics/aero-module.html"),
        ("Maintenance", "aeroponics/maintenance.html"),
        ("Misting loop", "aeroponics/misting-loop.html"),
        ("Pressure pump", "aeroponics/pressure-pump.html"),
        ("Spray bypass", "aeroponics/spray-bypass.html"),
        ("Tank", "aeroponics/tank.html"),
        ("Tote", "aeroponics/tote.html"),
    ]),
    ("LED lights", "lights.html", [
        ("LED strips", "lights/led-strips.html"),
        ("Simple LED COB", "lights/simple-led-cob.html"),
    ]),
    ("Nutrients", "nutrients.html", []),
    ("Power and UPS", "power-and-ups.html", []),
    ("Ventilation", "ventilation.html", []),
]

CSS = """
:root {
    --primary-color: #0366d6;
    --text-color: #24292e;
    --border-color: #e1e4e8;
    --bg-color: #ffffff;
    --sidebar-bg: #f6f8fa;
    --code-bg: #f6f8fa;
}

* {
    box-sizing: border-box;
}

body {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Helvetica, Arial, sans-serif;
    font-size: 16px;
    line-height: 1.5;
    color: var(--text-color);
    background-color: var(--bg-color);
    margin: 0;
    padding: 0;
}

.container {
    display: flex;
    max-width: 1280px;
    margin: 0 auto;
}

.sidebar {
    width: 250px;
    background-color: var(--sidebar-bg);
    border-right: 1px solid var(--border-color);
    padding: 20px;
    position: sticky;
    top: 0;
    height: 100vh;
    overflow-y: auto;
    flex-shrink: 0;
}

.sidebar h2 {
    font-size: 18px;
    margin-top: 0;
    margin-bottom: 15px;
    color: var(--text-color);
}

.sidebar nav ul {
    list-style: none;
    padding: 0;
    margin: 0;
}

.sidebar nav li {
    margin-bottom: 5px;
}

.sidebar nav a {
    color: var(--text-color);
    text-decoration: none;
    display: block;
    padding: 5px 10px;
    border-radius: 6px;
    transition: background-color 0.2s;
}

.sidebar nav a:hover {
    background-color: #e1e4e8;
}

.sidebar nav a.active {
    background-color: var(--primary-color);
    color: white;
}

.sidebar nav .submenu {
    padding-left: 15px;
    margin-top: 5px;
}

.sidebar nav .submenu li {
    margin-bottom: 3px;
}

.sidebar nav .submenu a {
    font-size: 14px;
    padding: 3px 8px;
}

.main-content {
    flex: 1;
    padding: 30px 40px;
    max-width: 900px;
}

.main-content h1 {
    font-size: 32px;
    margin-top: 0;
    margin-bottom: 16px;
    padding-bottom: 0.3em;
    border-bottom: 1px solid var(--border-color);
}

.main-content h2 {
    font-size: 24px;
    margin-top: 24px;
    margin-bottom: 16px;
    padding-bottom: 0.3em;
    border-bottom: 1px solid var(--border-color);
}

.main-content h3 {
    font-size: 20px;
    margin-top: 24px;
    margin-bottom: 16px;
}

.main-content h4 {
    font-size: 16px;
    margin-top: 24px;
    margin-bottom: 16px;
}

.main-content p {
    margin-top: 0;
    margin-bottom: 16px;
}

.main-content a {
    color: var(--primary-color);
    text-decoration: none;
}

.main-content a:hover {
    text-decoration: underline;
}

.main-content img {
    max-width: 100%;
    height: auto;
    border: 1px solid var(--border-color);
    border-radius: 6px;
    margin: 10px 0;
}

.main-content ul, .main-content ol {
    margin-top: 0;
    margin-bottom: 16px;
    padding-left: 2em;
}

.main-content li {
    margin-bottom: 0.25em;
}

.main-content code {
    background-color: var(--code-bg);
    padding: 0.2em 0.4em;
    border-radius: 6px;
    font-family: "SFMono-Regular", Consolas, "Liberation Mono", Menlo, monospace;
    font-size: 85%;
}

.main-content pre {
    background-color: var(--code-bg);
    padding: 16px;
    border-radius: 6px;
    overflow: auto;
}

.main-content pre code {
    background-color: transparent;
    padding: 0;
}

.main-content blockquote {
    margin: 0 0 16px 0;
    padding: 0 1em;
    color: #6a737d;
    border-left: 0.25em solid var(--border-color);
}

.main-content table {
    border-collapse: collapse;
    margin-bottom: 16px;
    width: 100%;
}

.main-content table th,
.main-content table td {
    padding: 6px 13px;
    border: 1px solid var(--border-color);
}

.main-content table th {
    font-weight: 600;
    background-color: var(--sidebar-bg);
}

.main-content table tr:nth-child(2n) {
    background-color: var(--sidebar-bg);
}

.header {
    background-color: var(--sidebar-bg);
    border-bottom: 1px solid var(--border-color);
    padding: 15px 20px;
    margin-bottom: 20px;
}

.header h1 {
    margin: 0;
    font-size: 24px;
    border: none;
    padding: 0;
}

.footer {
    margin-top: 40px;
    padding-top: 20px;
    border-top: 1px solid var(--border-color);
    text-align: center;
    color: #6a737d;
    font-size: 14px;
}

@media (max-width: 768px) {
    .container {
        flex-direction: column;
    }
    .sidebar {
        width: 100%;
        height: auto;
        position: relative;
        border-right: none;
        border-bottom: 1px solid var(--border-color);
    }
    .main-content {
        padding: 20px;
    }
}
"""


def get_relative_path(current_page, target_page):
    """Calculate a forward-slash relative URL between two site pages."""
    current_dir = posixpath.dirname(current_page) or "."
    return posixpath.relpath(target_page, current_dir)


def build_navigation(current_page):
    """Build navigation HTML for the current page."""
    nav_html = '<nav class="sidebar-nav"><ul>'
    for item in NAV_STRUCTURE:
        if len(item) == 2:
            title, path = item
            is_active = " active" if path == current_page else ""
            rel_path = get_relative_path(current_page, path)
            nav_html += f'<li><a href="{rel_path}" class="nav-link{is_active}">{title}</a></li>'
        else:
            title, path, children = item
            is_active = " active" if path == current_page else ""
            rel_path = get_relative_path(current_page, path)
            nav_html += f'<li><a href="{rel_path}" class="nav-link{is_active}">{title}</a>'
            if children:
                nav_html += '<ul class="submenu">'
                for child_title, child_path in children:
                    child_active = " active" if child_path == current_page else ""
                    child_rel = get_relative_path(current_page, child_path)
                    nav_html += f'<li><a href="{child_rel}" class="nav-link{child_active}">{child_title}</a></li>'
                nav_html += '</ul>'
            nav_html += '</li>'
    nav_html += '</ul></nav>'
    return nav_html


def clean_content(content_html):
    """Prettify content without removing elements or changing image sources."""
    soup = BeautifulSoup(content_html, "html.parser")

    # Keep all IDs, links, images, and other content intact. Only normalize
    # Windows path separators in links for use in HTML URLs.
    for a in soup.find_all("a", href=True):
        a["href"] = a["href"].replace("\\", "/")

    return soup.prettify()


def format_html_file(filepath, source_html=None):
    """Format a single HTML file with navigation and GitHub Pages style."""
    if source_html is None:
        source_html = Path(filepath).read_text(encoding="utf-8")

    soup = BeautifulSoup(source_html, "html.parser")
    
    # Get the page name (relative to site dir)
    rel_path = Path(filepath).resolve().relative_to(SITE_DIR).as_posix()
    page_name = rel_path.removesuffix(".html")
    
    # Get title
    title = soup.title.get_text() if soup.title else page_name
    if title.startswith("Gbox420 - "):
        title = title[10:]
    elif title == "Gbox420":
        title = "Home"
    
    # Extract only the original content, making repeated runs idempotent.
    body = soup.body
    if body:
        main = body.find("main", class_="main-content")
        if main:
            header = main.find("div", class_="header", recursive=False)
            footer = main.find("div", class_="footer", recursive=False)
            if header:
                header.decompose()
            if footer:
                footer.decompose()
            content_html = main.decode_contents()
        else:
            for nav in body.find_all("nav"):
                nav.decompose()
            content_html = body.decode_contents()
    else:
        content_html = ""
    
    # Clean and prettify content
    pretty_content = clean_content(content_html)
    
    # Build the new HTML
    nav_html = build_navigation(rel_path)
    home_link = get_relative_path(rel_path, "home.html")
    
    new_html = f'''<!doctype html>
<html lang="en">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width,initial-scale=1">
    <title>Gbox420 - {title}</title>
    <style>{CSS}</style>
</head>
<body>
    <div class="container">
        <aside class="sidebar">
            <h2>Gbox420</h2>
            {nav_html}
        </aside>
        <main class="main-content">
            <div class="header">
                <h1>{title}</h1>
            </div>
            {pretty_content}
            <div class="footer">
                <p>Project by <a href="https://github.com/growboxguy/Gbox420">GrowBoxGuy</a> | 
                <a href="{home_link}">Home</a></p>
            </div>
        </main>
    </div>
</body>
</html>
'''
    
    with open(filepath, "w", encoding="utf-8") as f:
        f.write(new_html)
    
    print(f"Formatted: {filepath}")


def main():
    """Format all HTML files in the site directory."""
    from_git_index = "--from-git-index" in sys.argv
    html_files = sorted(SITE_DIR.rglob("*.html"))

    print(f"Found {len(html_files)} HTML files in {SITE_DIR}")
    for filepath in html_files:
        source_html = None
        if from_git_index:
            rel_path = filepath.resolve().relative_to(SITE_DIR).as_posix()
            source_html = subprocess.check_output(
                ["git", "-C", str(SITE_DIR.parent), "show", f":site/{rel_path}"]
            ).decode("utf-8")
        format_html_file(filepath, source_html)

    print(f"\nFormatted {len(html_files)} files successfully!")


if __name__ == "__main__":
    main()
