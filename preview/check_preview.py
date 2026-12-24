"""Drives preview.html in a real browser (Playwright): every screen, clicks and typed keys, desktop and phone, and
frames over time for every scene. usage: python check_preview.py <preview.html> <folder for screenshots>"""
import base64, sys
from pathlib import Path
from playwright.sync_api import sync_playwright

page_url, out = Path(sys.argv[1]).resolve().as_uri(), Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
failed, problems = 0, []
def check(name, ok, info=""):
    global failed
    failed += not ok; print("PASS" if ok else "FAIL", name, info, flush=True)

GRAB = """()=>{var s=document.getElementById('screen'),c=document.createElement('canvas');c.width=480;c.height=270;
var x=c.getContext('2d');x.imageSmoothingEnabled=false;x.drawImage(s,0,0,480,270);return c.toDataURL()}"""
# listens to what the page sends to the loudspeaker
EAR = """(function(){var make=AudioContext.prototype.createGain;AudioContext.prototype.createGain=function(){
var g=make.call(this),n=this.createAnalyser(),d=new Float32Array(2048);g.connect(n);window.heard=0;
setInterval(function(){n.getFloatTimeDomainData(d);for(var i=0;i<d.length;i++)if(d[i]>window.heard)window.heard=d[i]},10);return g}})()"""
RINGING = "document.getElementById('speedNow').textContent.indexOf('Alarm')==0"
SCENES = ["Work start", "Half way", "Last minute", "Break", "Long break", "Timer", "Alarm", "Finished"]

with sync_playwright() as pw:
    browser = pw.chromium.launch(args=["--mute-audio"])
    def open_page(**kw):
        p = browser.new_context(**kw).new_page(); p.set_default_timeout(9000)
        p.on("pageerror", lambda e: problems.append(str(e))); p.on("console", lambda m: m.type == "error" and problems.append(m.text))
        p.on("request", lambda r: r.url.startswith("http") and problems.append("outside request " + r.url))
        p.add_init_script(EAR); p.goto(page_url); p.wait_for_function("document.getElementById('title').textContent.indexOf('2.1')>0"); return p
    p = open_page(viewport={"width": 1100, "height": 1060})
    key = lambda k: p.keyboard.press(k)
    click = lambda name: p.locator(f"#keys button:text-is('{name}')").click()
    jump = lambda name: p.locator(f"#scenes button:text-is('{name}')").click()
    def shot(name, wait=90):
        p.wait_for_timeout(wait); d = p.evaluate(GRAB); (out / f"{name}.png").write_bytes(base64.b64decode(d.split(",")[1])); return d
    def wait_alarm(): p.wait_for_function(RINGING, timeout=60000)
    class_ = lambda: p.evaluate("document.getElementById('screen').className")
    dimmed = "document.getElementById('screen').style.filter.indexOf('brightness')==0"

    # Full: everything moves
    for i in range(10): shot(f"00-splash-{i}", 200)
    p.wait_for_timeout(1200); p.screenshot(path=str(out / "page.png"), full_page=True)
    for n, s in enumerate(SCENES):
        jump(s); seen = {shot(f"{n + 10}-{s.replace(' ', '-').lower()}-{i}", 90 if i < 4 else 500) for i in range(8)}
        check(f"{s} moves", len(seen) >= 7, f"{len(seen)} different pictures of 8")
        key("x")
    f0 = p.evaluate("[previewFrames, previewSent, performance.now()]"); p.wait_for_timeout(3000); f1 = p.evaluate("[previewFrames, previewSent, performance.now()]")
    check("pictures per second", 24 < (f1[0] - f0[0]) * 1000 / (f1[2] - f0[2]) < 34, f"{(f1[0] - f0[0]) * 1000 / (f1[2] - f0[2]):.1f}")
    key("Backspace")

    # Off: pictures can be compared, so this checks what the keys do
    p.wait_for_timeout(700); key("3"); shot("20-menu-calm"); key("3"); menu = shot("21-menu-off")
    p.wait_for_timeout(700); check("Off: the menu stands still", shot("21-menu-off") == menu)
    click("1"); a = shot("22-work"); check("clicking 1 opens Pomodoro", a != menu)
    click(";"); b = shot("22-work-plus"); check("; changes the minutes", a != b); click("."); check(". changes them back", shot("22-work") == a)
    key("ArrowUp"); check("arrow up = ;", shot("22-work-plus") == b); key("ArrowDown")
    click("Enter"); shot("23-break"); click("Enter"); shot("24-long"); click("Enter"); shot("25-rounds"); click("Enter"); shot("26-run")
    click("Space"); a = shot("27-paused"); p.wait_for_timeout(2300); check("paused stands still", shot("27-paused") == a)
    click("Space"); a = shot("26-run"); p.wait_for_timeout(1100); check("runs again", shot("26-run") != a)
    click("S"); shot("28-ask-skip"); click("Del"); click("Del"); shot("29-ask-quit"); click("Del")
    p.click("[data-speed='60']"); p.wait_for_function(dimmed); check("dims while running", True)
    wait_alarm(); shot("30-alarm-off"); check("wakes for the alarm", not p.evaluate(dimmed))
    t = p.evaluate("window.previewTones"); p.evaluate("window.heard=0"); p.wait_for_timeout(1000)
    check("beeps repeat", p.evaluate("window.previewTones") > t); check("there is sound", p.evaluate("window.heard") > 0.05)
    key("Backspace"); p.wait_for_timeout(100); check("any key stops the alarm", not p.evaluate(RINGING))
    a = shot("31-break"); p.wait_for_timeout(300); check("that key did nothing else", shot("31-break") != a)
    wait_alarm(); key("x")
    for k in ("s", "Enter", "s", "s", "Enter", "s"): key(k)
    shot("32-round-4"); wait_alarm(); key("x"); shot("33-long-break"); wait_alarm(); key("x"); shot("34-finished"); key("Backspace")
    for _ in range(5): key(".")
    key("1")
    for _ in range(3):
        for _ in range(20): key("+")
        key("Enter")
    for _ in range(3): key("=")
    shot("35-rounds-max"); key("Enter"); shot("36-run-max"); key("Delete"); key("Enter"); shot("37-menu-max")
    key("2"); shot("38-timer"); key("Enter"); shot("39-timer-run"); wait_alarm(); shot("40-timer-finished"); key("x"); key("Backspace")
    p.click("#turn"); check("turn button", class_() == "flip")
    p.reload(); p.wait_for_timeout(3200); check("settings and turn are kept", class_() == "flip"); a = shot("41-after-reload")
    p.wait_for_timeout(500); check("motion setting is kept", shot("41-after-reload") == a); p.click("#g0"); check("G0 turns back", class_() == "")

    p = open_page(viewport={"width": 375, "height": 760}, has_touch=True, is_mobile=True, device_scale_factor=2)
    p.wait_for_timeout(3000); p.locator("#pad button", has_text="Pomodoro").tap(); p.locator("#pad button", has_text="pause").tap(); p.wait_for_timeout(1500)
    check("phone: no sideways scrolling", p.evaluate("document.documentElement.scrollWidth<=window.innerWidth"))
    p.screenshot(path=str(out / "page-phone.png"), full_page=True); browser.close()
check("no errors, no outside requests " + str(problems[:3]), not problems)
print(failed, "failed"); sys.exit(1 if failed else 0)
