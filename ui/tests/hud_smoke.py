"""Optional Chrome smoke test for the built HUD. Run after npm run build."""
from pathlib import Path
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[2] / "server/scriptfiles/cef/rp_ui"
blips = list((root / "shared/blips").glob("*.png"))
assert len(blips) == 22
with sync_playwright() as pw:
    browser = pw.chromium.launch(channel="chrome", args=["--allow-file-access-from-files"])
    for width, height, fallback in [(1600, 900, True), (1024, 768, False), (1920, 1080, False)]:
        page = browser.new_page(viewport={"width": width, "height": height})
        errors = []
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.on("requestfailed", lambda r: errors.append(r.url))
        page.add_init_script("""window.events = {}; window.sent = [];
            window.cef = {on:(k,fn)=>events[k]=fn, emit:(...args)=>sent.push(args)}""")
        if fallback:
            page.route("**/tuff/index.html", lambda r: r.fulfill(content_type="text/html", body="<body></body>"))
        page.goto((root / "pages/hud/index.html").as_uri())
        page.set_default_timeout(3000)
        page.evaluate("""urls => Promise.all(urls.map(url => {
            const img = new Image(); img.src = url; return img.decode();
        }))""", [p.as_uri() for p in blips])

        def emit(event, *args):
            page.evaluate("([key, ...args]) => events[key](...args)", [event, *args])

        loc = page.locator
        emit("hud:update", 94, 0, 85, 72, 100, 100, 0)
        emit("hud:updateInfo", "EVOSTATE ROLEPLAY", "21", 9500, 13000)
        emit("hud:updateMeta", "Mekanik", "NE", "LS", "Market", "101")
        emit("hud:telemetry", "15:47", "25/12/2026", 3, "M4", 42, 31)
        emit("hud:voiceState", dict(talking=True, radioOn=True, freq=17, range=1))
        emit("hud:minimapTick", "1554|-1675|90|40|0|0")
        emit("hud:minimapJobCp", "1|1700|-1440|3")
        emit("hud:minimapWaypoint", "1|1480|-1200|1")
        if not fallback:
            page.wait_for_selector("body.pack-ready")
            pack = page.frames[-1]
            pack.get_by_text("Mekanik", exact=True).first.wait_for(timeout=3000)
            assert "9,500" in pack.locator("body").inner_text()
            assert loc("#pack-radio").is_visible()
            emit("hud:update", 12, 25, 10, 8, 100, 100, 80)
            emit("hud:updateVehicle", True, 95, 12, 65, False, True, True, False)
            pack.get_by_text("RPM", exact=True).first.wait_for(timeout=3000)
            emit("hud:toggleSettings", True)
            def click(label):
                pack.get_by_text(label, exact=True).first.click(timeout=3000)
            click("Status Icons & Player Info")
            click("Choose")
            click("Go Back")
            click("Speedometer")
            click("General")
            click("Edit")
            pack.get_by_text("EDITOR MODE", exact=True).first.wait_for(timeout=3000)
            emit("cef:escape_menu")
            page.wait_for_timeout(450)
            emit("cef:escape_menu")
            page.wait_for_timeout(300)
            assert page.evaluate("sent.filter(e=>e[0]==='hud:closeSettings').length===1")
            assert not loc("#pack-hud.interactive").count()
            pack.get_by_text("Hud Settings", exact=True).first.wait_for(state="hidden", timeout=2500)
            emit("hud:updateVehicle", False, 0, 0, 0, False, False, False, False)
            page.wait_for_timeout(1000)
            assert not pack.get_by_text("RPM", exact=True).count(), pack.locator("body").inner_text()[:500]
            assert not errors, errors
            print(width, height, "Tuff OK")
            page.close()
            continue
        assert loc("#tuff-vehicle-group").is_hidden()
        assert loc("#tuff-stat-armor").is_hidden()
        assert loc("#hud-weapon").inner_text() == "M4 · 42"
        assert loc("#tuff-clock-value").inner_text() == "15:47"
        assert loc("#cash-value").inner_text() == "$9,500"
        assert loc("#kirp-voice-pill.is-talking").is_visible()
        emit("hud:update", 12, 25, 10, 8, None, None, 80)
        emit("hud:updateVehicle", True, 95, 12, 65, False, True, True, False)
        page.wait_for_timeout(350)
        assert loc("#tuff-stat-health.is-low").is_visible()
        assert loc("#tuff-fuel-arc.is-low").is_visible()
        assert loc("#speed-value").text_content() == "95"
        assert loc("#tuff-minimap-wrap").bounding_box()["y"] < loc("#tuff-status-group").bounding_box()["y"]
        emit("hud:toggleSettings", True)
        page.click('[data-seg="waypointMode"] [data-val="NEVER"]')
        assert loc("#mm-target-dist").is_hidden()
        assert page.evaluate("getComputedStyle(document.querySelector('#mm-job-route-line')).display !== 'none'")
        page.click("#hud-hide")
        assert loc("#tuff-player-info").is_hidden()
        page.click("#hud-hide")
        for tab, key, maximum in [("status", "status", 7), ("speedometer", "speedo", 4)]:
            page.click(f'[data-tab="{tab}"]')
            if key == "status":
                for button in ["editInfo", "editVisibility"]:
                    page.click("#" + button)
                    page.click("dialog[open] .tuff-set-close")
                page.click("#chooseStatus")
                assert loc(".sample-row .tuff-stat").count() == 49
            for variant in reversed(range(1, maximum + 1)):
                page.locator(f'[data-{key}-pick="{variant}"]').evaluate("btn => btn.click()")
                if key == "speedo":
                    assert loc(f"#tuff-speedo-{variant}").is_visible()
                else:
                    assert loc("#tuff-status-group").get_attribute("data-status-style") == str(variant)
        page.click('[data-tab="general"]')
        page.click("#btnOpenEditor")
        assert loc("#tuff-editor-bar").is_visible()
        page.keyboard.press("Escape")
        emit("cef:escape_menu")
        assert page.evaluate("sent.filter(a=>a[0]==='hud:closeSettings').length===1 && !sent.some(a=>a[0]==='pause:esc_pressed')")
        assert loc("#tuff-editor-bar").is_hidden()
        assert page.evaluate("getComputedStyle(document.querySelector('#hud-container')).pointerEvents==='none'")
        emit("hud:updateVehicle", False, 0, 0, 0, False, False, False, False)
        emit("hud:telemetry", "15:48", "25/12/2026", 3, "", 0, 0)
        page.wait_for_timeout(350)
        assert loc("#tuff-vehicle-group").is_hidden() and loc("#hud-weapon").is_hidden()
        emit("cef:escape_menu")
        assert page.evaluate("sent.filter(a=>a[0]==='pause:esc_pressed').length===1")
        assert all(key not in loc("body").inner_text() for key in ("NaN", "undefined"))
        assert not errors, errors
        print(width, height, "OK")
        page.close()
    browser.close()
