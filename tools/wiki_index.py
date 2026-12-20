"""Build the offline search index and verify local links. Python 3.9+."""
import argparse
from html.parser import HTMLParser
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WIKI = ROOT / "docs/wiki"


class Chapter(HTMLParser):
    def __init__(self, path):
        super().__init__()
        self.path = path
        self.text, self.labels, self.links, self.nav = [], [], [], []
        self.anchors = set()
        self.body = self.heading = False
        self.feed(path.read_text(encoding="utf-8"))
        self.close()

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if "id" in attrs:
            self.anchors.add(attrs["id"])
        if "data-page" in attrs:
            self.nav.append(attrs["data-page"])
        if tag == "article":
            self.body = True
        if tag == "footer":
            self.body = False
        self.heading = tag in ("h1", "h2", "dt") or self.heading
        for attr in ("src", "href"):
            if attr in attrs:
                self.links.append(attrs[attr])

    def handle_endtag(self, tag):
        if tag in ("h1", "h2", "dt"):
            self.heading = False

    def handle_data(self, data):
        if self.body:
            self.text.append(data)
            if self.heading:
                self.labels.append(data)

    def index(self):
        return [" ".join(" ".join(items).lower().split())
                for items in (self.labels, self.text)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    chapters = {p.stem: Chapter(p) for p in sorted(WIKI.glob("*.html"))}
    index = {name: page.index() for name, page in chapters.items()}
    data = "const wikiTopics = " + json.dumps(index, indent=2, ensure_ascii=False) + ";\n"
    target = WIKI / "topics.js"
    if args.check:
        if data != target.read_text(encoding="utf-8"):
            raise SystemExit("Offline index needs rebuilding. Run tools/wiki_index.py")
    else:
        target.write_bytes(data.encode("utf-8"))
    for name, page in chapters.items():
        if sorted(page.nav) != sorted(chapters):
            raise SystemExit(f"Check navigation in {name}.html")
        for link in page.links:
            path, _, anchor = link.partition("#")
            dest = (WIKI / path).resolve() if path else page.path
            valid = dest.is_relative_to(ROOT) and dest.is_file()
            if anchor:
                valid = valid and dest.stem in chapters and anchor in chapters[dest.stem].anchors
            if not valid:
                raise SystemExit(f"Broken link in {name}.html -> {link}")
    print(f"Verified {len(chapters)} chapters and {sum(len(p.links) for p in chapters.values())} local references")


if __name__ == "__main__":
    main()
