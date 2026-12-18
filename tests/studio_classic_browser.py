#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the classic installer and emulator in the generated Studio."""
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
        browser = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"])
        for viewport in ({"width": 390, "height": 844}, {"width": 1440, "height": 900}):
            page = browser.new_page(viewport=viewport)
            errors = []
            page.on("pageerror", lambda error: errors.append(str(error)))
            page.on("dialog", lambda dialog: dialog.accept())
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
            page.locator('nav.views [data-go="emu"]').click()
            page.locator("#emuvclassic").wait_for(state="visible")
            page.locator("#emuvclassic").click()
            page.wait_for_function("""() => document.querySelector('#f-emu').src.includes('/studio/classic/emu/')""")
            page.locator("#f-emu").scroll_into_view_if_needed()
            emu = page.frame_locator("#f-emu")
            try:
                emu.locator("#edition-info").wait_for(state="attached", timeout=12000)
            except Exception:
                print("Classic frame diagnostics", {
                    "frames": [f.url for f in page.frames],
                    "iframe": page.locator("#f-emu").evaluate("""e => ({
                      src:e.src, ready:e.contentDocument?.readyState,
                      title:e.contentDocument?.title, body:e.contentDocument?.body?.innerText?.slice(0,350)
                    })"""),
                    "errors": errors[:8]
                }, flush=True)
                raise
            assert "V10.9.28" in (emu.locator("#edition-info").text_content() or "")
            emu.locator("#go").click()
            emu.locator("#start").wait_for(state="hidden", timeout=45000)
            page.wait_for_function("""() => {
              const c = document.querySelector('#f-emu').contentDocument.querySelector('#screen');
              if (!c) return false;
              const d = c.getContext('2d').getImageData(0,0,240,240).data;
              for (let i=0;i<d.length;i+=4) if (d[i] || d[i+1] || d[i+2]) return true;
              return false;
            }""", timeout=20000)
            page.locator('[data-ver=""]').click()
            page.wait_for_function("""() => !document.querySelector('#f-emu').src.includes('/classic/emu/')""")
            assert not errors, errors
            page.close()
        browser.close()
finally:
    server.shutdown()
print("Studio classic installer and emulator passed on mobile and desktop")
