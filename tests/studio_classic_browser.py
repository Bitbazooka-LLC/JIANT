#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the Studio installer selector against the generated site."""
import sys
import threading
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from playwright.sync_api import sync_playwright

root = Path(sys.argv[1]).resolve()


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(root), **kwargs)

    def translate_path(self, path):
        if path.startswith("/JIANT/"):
            path = path[len("/JIANT"):]
        return super().translate_path(path)

    def log_message(self, *_):
        pass


server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
threading.Thread(target=server.serve_forever, daemon=True).start()
try:
    with sync_playwright() as p:
        browser = p.chromium.launch()
        for viewport in ({"width": 390, "height": 844}, {"width": 1440, "height": 900}):
            page = browser.new_page(viewport=viewport)
            errors = []
            page.on("pageerror", lambda error: errors.append(str(error)))
            page.goto(f"http://127.0.0.1:{server.server_port}/JIANT/studio/?mock=1#install")
            page.locator("#fm-install-channel").wait_for(state="visible")
            page.locator('[data-classic="1"]').click()
            frame = page.frame_locator("#f-install")
            frame.locator("#beta-banner").wait_for(state="visible")
            assert frame.locator("#beta-banner").inner_text() == "BETA CLÁSICA"
            option = frame.locator("#ver option").first.inner_text()
            assert "V10.9.28" in option and "CLÁSICA" in option, option
            page.locator('#v-install [data-fw="byte"]').click()
            assert not page.locator("#fm-install-channel").is_visible()
            page.locator('#v-install [data-fw="fm"]').click()
            frame.locator("#beta-banner").wait_for(state="visible")
            page.locator('[data-classic="0"]').click()
            page.wait_for_function("""() => document.querySelector('#f-install').src.includes('/webapp/installer/') &&
                !document.querySelector('#f-install').src.includes('/classic/')""")
            assert not errors, errors
            page.close()
        browser.close()
finally:
    server.shutdown()
print("Studio classic beta selector passed on mobile and desktop")
