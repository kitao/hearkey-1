"""Exercise the packaged installer in offline Chromium with simulated MIDI ports."""

from pathlib import Path

from playwright.sync_api import sync_playwright


PAGE = Path(__file__).resolve().parents[1] / "build/HearKey-1-Installer.html"
APP, OPEN, V15, LOADER = "FM-1_8960001", "FM-1_8000014", "FM-1_015", "ota-FM-1_015"

# Only emulate the peer. Exercise the actual UI, package checks, SysEx framing,
# identity and capability queries, both OTA phases and factory voice transfers.
PORTS = """
const port = () => Object.assign(new EventTarget(), {
  name: 'FM-1', state: 'connected', open() {}, close() {}
});
const input = port(), output = port();
const access = Object.assign(new EventTarget(), {
  inputs: new Map([[1, input]]), outputs: new Map([[1, output]]), sysexEnabled: true
});
Object.defineProperty(navigator, 'requestMIDIAccess', {value: async () => access});
globalThis.device = {family: 7, writes: [], access, input};
output.send = bytes => {
  const {frame, parse} = FM1Web;
  const reply = (command, data) => input.dispatchEvent(
    Object.assign(new Event('midimessage'), {data: frame(command, data)}));
  const packet = parse(bytes);
  if (!packet) {
    if (String(bytes) !== '240,34,36,53,127,247') throw Error('Unexpected device command');
    device.writes.push('start');
    reply(48, [1,0,0,0,0,16,0,0]);
    return;
  }
  const {command, data} = packet;
  if (command === 17) {
    const id = new Uint8Array(27);
    id.set(new TextEncoder().encode(device.id));
    return reply(17, id);
  }
  if (command === 49) {
    const cap = new Uint8Array(47);
    cap.set([70,77,67,49,1,device.family,0,1,0,2,0,0,16,0]);
    if (device.id === FM1_PACKAGE.product && !device.badBuild)
      cap.set(FM1_PACKAGE.build_id.match(/../g).map(s => parseInt(s,16)), 14);
    if (device.changed) cap[14] ^= 1;
    if (device.id === device.target && device.closeError) output.close = () => {throw Error('Close failed')};
    return reply(49, cap);
  }
  device.writes.push(command);
  if (command === 50) return reply(50, [0]);
  if (command === 48) {
    const loader = device.id === 'ota-FM-1_015';
    if (!data[4]) return reply(48, [2,0,0,0,loader ? 240 : 224,8,0,0]);
    device.id = loader ? device.target : 'ota-FM-1_015';
    return;
  }
  if (command === 33 || command === 34) return reply(0, [device.rejectBank ? 1 : 0]);
  throw Error('Unexpected command ' + command);
};
"""


def exercise(browser):
    page = browser.new_page(offline=True, locale="en-US")
    page.set_default_timeout(6000)
    page.add_init_script(PORTS)
    errors, dialogs = [], []
    page.on("pageerror", lambda error: errors.append(str(error)))

    def respond(dialog):
        dialogs.append(dialog.message)
        if cancel:
            dialog.dismiss()
        else:
            dialog.accept()

    cancel = False
    page.on("dialog", respond)
    button = lambda name: page.locator("#" + name)
    text = lambda name: button(name).inner_text()
    writes = lambda: page.evaluate("device.writes")

    def click(name):
        button(name).click()
        page.wait_for_selector("#connect:enabled", state="attached")

    def connect(identity, stock=False, **options):
        dialogs.clear()
        page.goto(PAGE.as_uri())
        click("mode-update")
        assert text("profile") == "HearKey-1" and not button("quick-connect").is_visible()
        if stock:
            button("update-options").locator("summary").click()
            click("stock-restore")
            assert text("open-firmware") == "Switch to HearKey-1"
        page.evaluate("o => Object.assign(device, o)", dict(id=identity, target=V15 if stock else APP, **options))
        click("connect")
        assert not button("backup").is_checked() and button("install").is_disabled()

    def start(label):
        assert text("install") == label, text("install")
        button("backup").check()
        click("install")

    for identity, stock in [("FM-1_016", False), ("ota-other", True), (OPEN, True)]:
        connect(identity, stock)
        assert "Unsupported" in text("error") and button("backup").is_disabled()
        assert not writes() and not button("force-activate").is_visible()
        assert not text("update-next")
        if identity == "FM-1_016":
            assert button("connection-details").evaluate("box => box.open")
            assert text("connection-attempts") == "None"
    connect(OPEN, family=6)
    assert button("backup").is_disabled() and not writes()
    connect(APP)
    assert "already installed" in text("status")
    click("mode-library")
    click("library-connect")
    assert "unavailable" in text("library-status") and button("project-load").is_disabled()
    connect(V15)
    assert "Different firmware detected" in text("update-next")
    page.evaluate("device.id = 'ota-FM-1_015'")
    click("force-activate")
    assert button("backup").is_disabled() and not writes()
    connect(V15)
    click("force-activate")
    cancel = True
    start("Force flash")
    assert not writes() and len(dialogs) == 1
    cancel = False
    page.evaluate("device.id = 'FM-1_016'")
    click("install")
    assert "Update incomplete" in text("status") and not writes()
    page.evaluate("device.id = 'FM-1_015'")
    click("connect")
    assert button("backup").is_disabled() and button("force-activate").is_visible()
    click("force-activate")
    start("Force flash")
    assert text("status") == "HearKey-1 installed.", text("error")
    assert writes() == ["start", 48, 48] * 2
    connect(OPEN)
    assert "Ready to update" in text("status")
    button("backup").check()
    click("connect")
    assert not button("backup").is_checked()
    page.evaluate("device.changed = true")
    start("Start update")
    assert not writes() and "Update incomplete" in text("status")
    connect(OPEN, badBuild=True)
    start("Start update")
    assert "Update incomplete" in text("status") and not button("backup").is_checked()
    page.evaluate("device.badBuild = false")
    click("connect")
    assert "already installed" in text("status") and button("backup").is_disabled()
    connect(OPEN, closeError=True)
    start("Start update")
    assert writes() == [50] + ["start", 48, 48] * 2
    assert text("status") == "HearKey-1 installed." and not dialogs, (text("status"), text("error"), dialogs)
    for stock in (False, True):
        connect(LOADER, stock)
        cancel = True
        start("Install original V15" if stock else "Start update")
        assert ("V15" if stock else "HearKey-1") in dialogs[0] and not writes()
        cancel = False
        click("install")
        assert writes()[:3] == ["start", 48, 48]
        assert ("128 factory voices restored" if stock else "HearKey-1 installed.") in text("status")
    connect(APP, stock=True, rejectBank=True)
    start("Install original V15")
    assert "Update incomplete" in text("status")
    assert writes() == [50] + ["start", 48, 48] * 2 + [33]
    page.evaluate("device.rejectBank = false; device.writes = []")
    click("connect")
    assert not button("backup").is_checked() and button("install").is_disabled()
    start("Restore factory voices")
    assert writes() == ([33] + [34] * 8) * 4
    assert "128 factory voices restored" in text("status")
    assert not errors, errors
    page.close()


if __name__ == "__main__":
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch()
        try:
            exercise(browser)
        finally:
            browser.close()
    print("Packaged installer passed with simulated USB MIDI.")
