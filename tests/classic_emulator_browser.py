#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Boot the portable emulator and exercise the screen and controls."""
import hashlib
from pathlib import Path
from playwright.sync_api import sync_playwright

html = Path("build/JIANT-FM-V10.9.28-emulador.html").resolve()
with sync_playwright() as p:
    browser = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"])
    page = browser.new_page(viewport={"width": 1100, "height": 900})
    errors = []
    messages = []
    page.on("pageerror", lambda e: errors.append(str(e)[:400]))
    page.on("console", lambda m: messages.append(m.text[:400]) if m.type in ("warning", "error") else None)
    page.goto(html.as_uri())
    page.locator("#go").click()
    try:
        page.locator("#start").wait_for(state="hidden", timeout=15000)
    except Exception:
        print("Boot diagnostics", {
            "status": page.locator("#status").text_content(),
            "button": page.locator("#go").text_content(),
            "environment": page.evaluate("({secure: isSecureContext, audio: typeof AudioContext, api: !!window.jiantEmu})"),
            "errors": errors, "console": messages[-8:]
        }, flush=True)
        raise
    page.wait_for_function("""() => {
      const c = document.querySelector('#screen'), d = c.getContext('2d').getImageData(0,0,240,240).data;
      for (let i=0;i<d.length;i+=4) if (d[i] || d[i+1] || d[i+2]) return true;
      return false;
    }""", timeout=20000)
    edit = page.locator('.hit[aria-label="EDIT"]').first
    box = edit.bounding_box()
    assert box
    page.mouse.move(box["x"] + box["width"]/2, box["y"] + box["height"]/2)
    page.mouse.down()
    page.wait_for_timeout(180)
    page.mouse.up()
    page.wait_for_timeout(800)
    page.locator('.hit.knob').nth(4).focus()
    page.keyboard.press("ArrowUp")
    page.wait_for_timeout(500)
    page.locator("#screen").screenshot(path="build/classic-ui-screen.png")
    assert not errors, errors
    print("Portable emulator boot, audio worklet, display and controls OK")
    print("Screen SHA256", hashlib.sha256(Path("build/classic-ui-screen.png").read_bytes()).hexdigest())
    browser.close()
