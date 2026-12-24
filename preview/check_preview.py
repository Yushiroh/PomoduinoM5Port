"""Drives preview.html in a real browser (Playwright): every screen, clicks and typed keys, desktop and phone.
usage: python check_preview.py <preview.html> <folder for screenshots>"""
import base64, sys
from pathlib import Path
from playwright.sync_api import sync_playwright

page_url, out = Path(sys.argv[1]).resolve().as_uri(), Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
failed, problems = 0, []
def check(name, ok):
    global failed
    failed += not ok; print("PASS" if ok else "FAIL", name, flush=True)

GRAB = """()=>{var s=document.getElementById('screen'),c=document.createElement('canvas');c.width=480;c.height=270;
var x=c.getContext('2d');x.imageSmoothingEnabled=false;x.drawImage(s,0,0,480,270);return c.toDataURL()}"""
# listens to what the page sends to the loudspeaker
EAR = """(function(){var make=AudioContext.prototype.createGain;AudioContext.prototype.createGain=function(){
var g=make.call(this),n=this.createAnalyser(),d=new Float32Array(2048);g.connect(n);window.heard=0;
setInterval(function(){n.getFloatTimeDomainData(d);for(var i=0;i<d.length;i++)if(d[i]>window.heard)window.heard=d[i]},10);return g}})()"""
RINGING = "document.getElementById('speedNow').textContent.indexOf('Alarm')==0"

with sync_playwright() as pw:
    browser = pw.chromium.launch(args=["--mute-audio"])
    def open_page(**kw):
        p = browser.new_context(**kw).new_page()
        p.on("pageerror", lambda e: problems.append(str(e))); p.on("console", lambda m: m.type == "error" and problems.append(m.text))
        p.on("request", lambda r: r.url.startswith("http") and problems.append("outside request " + r.url))
        p.add_init_script(EAR); p.goto(page_url); p.wait_for_function("document.getElementById('title').textContent.indexOf('2.0')>0"); return p
    p = open_page(viewport={"width": 1100, "height": 1000})
    key = lambda k: p.keyboard.press(k)
    click = lambda name: p.locator(f"#keys button:text-is('{name}')").click()
    def shot(name):
        p.wait_for_timeout(60); d = p.evaluate(GRAB); (out / f"{name}.png").write_bytes(base64.b64decode(d.split(",")[1])); return d
    def wait_alarm(): p.wait_for_function(RINGING, timeout=60000)

    shot("00-splash"); p.wait_for_timeout(1400); menu = shot("01-menu")
    p.wait_for_timeout(500); check("menu stands still", shot("01-menu") == menu)
    click("1"); a = shot("02-work"); check("clicking 1 opens Pomodoro", a != menu)
    click(";"); b = shot("02-work-plus"); check("; changes the minutes", a != b); click("."); check(". changes them back", shot("02-work") == a)
    key("ArrowUp"); check("arrow up = ;", shot("02-work-plus") == b); key("ArrowDown")
    click("Enter"); shot("03-break"); click("Enter"); shot("04-long"); click("Enter"); shot("05-rounds"); click("Enter"); shot("06-run")
    click("Space"); a = shot("07-paused"); p.wait_for_timeout(2300); check("paused stands still", shot("07-paused") == a)
    click("Space"); a = shot("06-run"); p.wait_for_timeout(1100); check("runs again", shot("06-run") != a)
    click("S"); shot("08-ask-skip"); click("Del"); click("Del"); shot("09-ask-quit"); click("Del")
    p.click("[data-speed='60']"); p.click("[data-speed='10']"); p.click("[data-speed='60']")
    p.wait_for_function("document.getElementById('screen').style.filter.indexOf('brightness')==0", timeout=9000); check("dims while running", True)
    wait_alarm(); shot("10-break-alarm"); check("wakes for the alarm", p.evaluate("document.getElementById('screen').style.filter") == "none")
    t = p.evaluate("window.previewTones"); p.evaluate("window.heard=0"); p.wait_for_timeout(1000)
    check("beeps repeat", p.evaluate("window.previewTones") > t); check("there is sound", p.evaluate("window.heard") > 0.05)
    key("x"); p.wait_for_timeout(60); check("any key stops the alarm", not p.evaluate(RINGING)); shot("11-break")
    wait_alarm(); shot("12-work2-alarm"); key("Space"); a = shot("13-work2"); p.wait_for_timeout(300); check("that key did nothing else", shot("13-work2") != a)
    for k in ("s", "Enter", "s", "s", "Enter", "s"): key(k)
    shot("14-work4"); wait_alarm(); key("x"); p.wait_for_timeout(1500); shot("15-long-break")
    wait_alarm(); shot("16-session-alarm"); key("x"); shot("17-session-finished"); key("Backspace")
    for _ in range(5): key(".")
    shot("18-menu-mute"); key("1")
    for _ in range(3):
        for _ in range(20): key("+")
        key("Enter")
    for _ in range(3): key("=")
    shot("19-rounds-max"); key("Enter"); shot("20-run-max"); key("Delete"); key("Enter"); shot("21-menu-max")
    key("2"); shot("22-timer"); key("Enter"); p.wait_for_timeout(1500); shot("23-timer-run"); key("Backspace"); shot("24-timer-quit"); key("Backspace")
    wait_alarm(); shot("25-timer-alarm"); key("x"); shot("26-timer-finished"); key("Backspace"); a = shot("21-menu-max")
    p.click("#turn"); check("turn button", p.evaluate("document.getElementById('screen').className") == "flip"); p.screenshot(path=str(out / "page-turned.png"), full_page=True)
    p.reload(); p.wait_for_timeout(2000); check("settings and turn are kept", p.evaluate("document.getElementById('screen').className") == "flip")
    shot("27-menu-after-reload"); click("G0") if p.locator("#keys button:text-is('G0')").count() else p.click("#g0")
    check("G0 turns back", p.evaluate("document.getElementById('screen').className") == "")

    p = open_page(viewport={"width": 375, "height": 760}, has_touch=True, is_mobile=True, device_scale_factor=2)
    p.wait_for_timeout(1500); p.locator("#pad button", has_text="Pomodoro").tap(); p.locator("#pad button", has_text="pause").tap(); p.wait_for_timeout(1200)
    check("phone: no sideways scrolling", p.evaluate("document.documentElement.scrollWidth<=window.innerWidth"))
    p.screenshot(path=str(out / "page-phone.png"), full_page=True); browser.close()
check("no errors, no outside requests " + str(problems[:3]), not problems)
print(failed, "failed"); sys.exit(1 if failed else 0)
