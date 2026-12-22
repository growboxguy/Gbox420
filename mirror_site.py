#!/usr/bin/env python3
"""Mirror a Google Sites website to plain HTML files.

pip install requests beautifulsoup4
python mirror_site.py                    # keep image links as they are
python mirror_site.py --download-images  # save images into site/images/<page>/
python mirror_site.py arduino/logging    # fetch only the named page(s)
"""
import hashlib, html, os, re, sys, time
from urllib.parse import urljoin, urlparse, parse_qs
import requests
from bs4 import BeautifulSoup

HOST = "sites.google.com"
ROOT = "/site/growboxguy"
OUT = "site"
KEEP = {"href", "src", "alt", "id", "colspan", "rowspan", "width", "height",
        "allowfullscreen", "title"}
CSS = ("body{font-family:sans-serif;max-width:900px;margin:auto;padding:1em;line-height:1.5}"
       "img,iframe{max-width:100%}img{height:auto}")


def page_path(url):
    """Site-relative page name, or None for links that leave the site."""
    u = urlparse(url)
    if u.netloc != HOST or not (u.path == ROOT or u.path.startswith(ROOT + "/")):
        return None
    return u.path[len(ROOT):].strip("/") or "home"


def unwrap_redirect(url):
    u = urlparse(url)
    if u.netloc == "www.google.com" and u.path == "/url":
        return parse_qs(u.query).get("q", [url])[0]
    return url


def image_name(el, page, number):
    """Build a readable filename from alt text or the nearest heading."""
    label = el.get("alt", "").strip()
    if not label:
        heading = el.find_previous(["h1", "h2", "h3", "h4", "h5", "h6"])
        label = heading.get_text(" ", strip=True) if heading else ""
    label = re.sub(r"[^a-zA-Z0-9]+", "-", label).strip("-").lower()
    label = label[:60].strip("-") or page.replace("/", "-")
    return f"{number:02d}-{label}"


def clean(soup, url, name, session, download):
    """Return (content element, linked page URLs)."""
    links = [urljoin(url, a["href"]) for a in soup.find_all("a", href=True)]
    # A page is a series of <section> blocks: keep all of them, not only role="main"
    sections = [s for s in soup.find_all("section") if not s.find_parent("section")]
    if sections:
        main = soup.new_tag("div")
        for section in sections:
            main.append(section.extract())
    else:  # unknown layout: keep the whole body minus menus
        main = soup.body
        for el in main.select('nav, header, footer, [role="navigation"]'):
            el.extract()
    # Google keeps embeds in data attributes
    for el in main.find_all(attrs={"data-code": True}):
        el.clear()
        el.append(BeautifulSoup(el["data-code"], "html.parser"))
    for el in main.find_all(attrs={"data-url": True}):
        if not el.find("iframe"):
            el.append(soup.new_tag("iframe", src=el["data-url"]))
    for el in main.find_all(["script", "style", "noscript", "svg", "button"]):
        if not el.find_parent(attrs={"data-code": True}):
            el.decompose()
    here = os.path.dirname(name) or "."
    image_number = 0
    for el in main.find_all(True):
        el.attrs = {k: v for k, v in el.attrs.items() if k in KEEP}
        if el.name == "a" and el.get("href") and not el["href"].startswith("#"):
            target = unwrap_redirect(urljoin(url, el["href"]))
            page = page_path(target)
            if page:
                frag = urlparse(target).fragment
                el["href"] = os.path.relpath(page + ".html", here) + ("#" + frag if frag else "")
            else:
                el["href"] = target
        if el.name == "img" and el.get("src"):
            el["src"] = urljoin(url, el["src"])
            if download:
                image_number += 1
                response = None
                for attempt in range(4):
                    try:
                        response = session.get(el["src"], timeout=30)
                        response.raise_for_status()
                        break
                    except requests.RequestException as e:
                        if attempt == 3:
                            print("  image failed:", e)
                        else:
                            time.sleep(2 ** attempt)
                if response is None or response.status_code != 200:
                    continue
                r = response
                ext = r.headers.get("content-type", "image/jpeg").split("/")[-1].split(";")[0]
                ext = {"jpeg": "jpg"}.get(ext, ext)
                stem = image_name(el, name, image_number)
                file = f"images/{name}/{stem}-{hashlib.sha1(r.content).hexdigest()[:8]}.{ext}"
                os.makedirs(f"{OUT}/images/{name}", exist_ok=True)
                with open(f"{OUT}/{file}", "wb") as f:
                    f.write(r.content)
                el["src"] = os.path.relpath(file, here).replace(os.sep, "/")
                time.sleep(0.25)
    for el in main.find_all("span"):
        el.unwrap()
    return main, links


def main():
    download = "--download-images" in sys.argv
    session = requests.Session()
    only = [a.strip("/") for a in sys.argv[1:] if not a.startswith("--")]
    seen, failed = set(only or ["home"]), []
    queue = [f"https://{HOST}{ROOT}/{p}" for p in only or ["home"]]
    while queue:
        url = queue.pop(0)
        name = page_path(url)
        print(name)
        try:
            r = session.get(url, timeout=30)
            r.raise_for_status()
        except requests.RequestException as e:
            failed.append(f"{name}: {e}")
            continue
        soup = BeautifulSoup(r.content, "html.parser")
        title = soup.title.get_text() if soup.title else name
        body, links = clean(soup, url, name, session, download)
        for link in links:
            link = link.split("#")[0].split("?")[0]
            page = page_path(link)
            if not only and page and page not in seen:
                seen.add(page)
                queue.append(link)
        path = f"{OUT}/{name}.html"
        os.makedirs(os.path.dirname(path), exist_ok=True)
        home = os.path.relpath("home.html", os.path.dirname(name) or ".")
        with open(path, "w", encoding="utf-8") as f:
            f.write(f'<!doctype html>\n<html lang="en"><head><meta charset="utf-8">'
                    f'<meta name="viewport" content="width=device-width,initial-scale=1">'
                    f'<title>{html.escape(title)}</title><style>{CSS}</style></head><body>\n'
                    f'<nav><a href="{home}">Home</a></nav>\n{body.decode_contents()}\n</body></html>\n')
        time.sleep(0.5)
    print(f"\nSaved {len(seen) - len(failed)} pages to {OUT}/")
    if failed:
        print("Failed:", *failed, sep="\n  ")


if __name__ == "__main__":
    main()
