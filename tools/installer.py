"""Adapt the pinned SDK Workbench only in the USB distribution."""

import json
from build_web import read, replace_once


MESSAGES = {
    "无": "None",
    "设备采样读取失败。仍要保存网页中的采样库吗？":
        "The device samples could not be read. Save the browser’s sample bank anyway?",
    "将覆盖所有音色并恢复 128 个出厂音色。若已安装 V15，仅恢复音色。":
        "All sounds will be overwritten with the 128 factory voices. If V15 is already installed, only the voices will be restored.",
    "切回 HearKey-1": "Switch to HearKey-1",
    "不支持此设备或固件。": "Unsupported device or firmware.",
    "请核对上次中断的烧录目标。": "Check that the selected software matches the interrupted update.",
    "仅在上次写入相同软件时继续。继续写入 ": "Only resume the same interrupted update. Continue installing ",
    "仅恢复 128 个出厂音色。": "Only the 128 factory voices will be restored.",
    "覆盖所有音色并恢复 128 个出厂音色？": "Overwrite all sounds with the 128 factory voices?",
    "安装原厂 V15 并覆盖所有音色？项目和采样可能丢失。":
        "Install original V15 and overwrite all sounds with the 128 factory voices? Projects and samples may be lost.",
    "HearKey-1 已安装。": "HearKey-1 installed.",
    "仅连接一台 FM-1。写入期间保持供电和 USB 连接。":
        "Connect only one FM-1. Keep it powered on and connected by USB while writing.",
    "此固件不支持项目备份。": "Project backup is unavailable for this firmware.",
    "从 V15 安装 HearKey-1 需要强制烧录，可能导致数据丢失或无法开机。":
        "Installing HearKey-1 from V15 requires a force flash. You could lose data or the FM-1 may fail to start.",
    "恢复原厂 V15 会覆盖所有音色。若恢复中断，请重新选择同一目标。":
        "Restoring V15 overwrites all sounds. If interrupted, select the same target before reconnecting.",
}


def section(page, start, end, replacement):
    """Replace one SDK block, leaving its following marker in place."""
    begin = page.index(start)
    stop = page.index(end, begin)
    return replace_once(page, page[begin:stop], replacement + "\n")


def installer_page(page):
    # Keep the SDK protocol, package validation, transfer and read-back checks.
    page = replace_once(page, "  class Updater {", read("web/hearkey/installer.js") + "\n  class Updater {")
    page = section(page, "        if(this.identity===this.pkg.loaderIdentity", "      } catch(e) { await this.disconnect();",
                   "        return await identify(this, force);")
    page = replace_once(page, "async waitFor(identity,legacyLoader=false)", "async waitFor(identity)")
    page = replace_once(page, " || (legacyLoader && /^ota-/i.test(device.identity))", "")
    page = replace_once(page, "this.pkg.loaderIdentity,this.mode==='legacy'||this.pkg.kind==='stock'", "this.pkg.loaderIdentity")
    page = replace_once(page, "cap.family===this.family && cap.state===0",
                        "cap.family===this.family && cap.state===0 && cap.build===this.current")
    # A close error after successful verification must never trigger a second flash.
    page = replace_once(page, "let failure;\n      try {\n        check(!this.force", "try {\n        check(!this.force")
    page = section(page, "      } catch(error) {failure=error;throw error;}", "  }\n  const crc32Table", """      } finally {
        await this.disconnect().catch(() => {});
        this.link = this.identity = null;
        this.busy = false;
      }
    }""")

    # Project transfers use a separate protocol. Check the very same port pair
    # before opening that protocol, including direct sample reads.
    page = replace_once(page, "const {input,output}=found[0];", """const {input,output}=found[0];
      const device = await new Updater(this.access, FM1_PACKAGE).open(found[0], signal);
      await device.link.close();
      check(openIdentity(device.identity) && device.identity !== FM1_PACKAGE.product,
            '此固件不支持项目备份。');""")
    page = replace_once(page, "await library.query(8,[slot]);await refreshLibrary();",
                        "libraryReady=false;await library.query(8,[slot]);await refreshLibrary(true);")
    page = replace_once(page, "connected=false;same=false;migration=false;",
                        "$('backup').checked=false;connected=false;same=false;migration=false;")
    # A force request applies to the immediate V15 reconnect only.
    page = replace_once(page, "async function connectDevice(){", """async function connectDevice(migrate=false){
    if(!busy && !finishingUpdate && pkg) $('force-update').checked=pkg.kind==='stock'||migrate===true;""")
    page = replace_once(page, "if(reconnect)await connectDevice();\n    return true;",
                        "if(reconnect)await connectDevice(value);\n    return true;")
    page = replace_once(page, "forceSuggested=error.code==='FIRMWARE_MISMATCH';", "forceSuggested=false;")
    page = replace_once(page, '<p><label class="update-choice"><input id="force-update"', '<p hidden><label class="update-choice"><input id="force-update"')
    page = section(page, "    FM1I18n.text($('update-next'),", "    $('library-connect').disabled=", "    showUpdateState();")
    page = section(page, "  $('install').addEventListener('click'", "  let firmwareTask;", read("web/hearkey/install_controls.js"))

    page = section(page, '<p id="stock-warning"', '<p id="force-warning"',
                   '<p id="stock-warning" role="alert" hidden>将覆盖所有音色并恢复 128 个出厂音色。若已安装 V15，仅恢复音色。</p>')
    page = replace_once(page, "$('sample-read').onclick=()=>action(async()=>{",
                        "let readFailed=false;\n  $('sample-read').onclick=()=>action(async()=>{readFailed=true;")
    page = replace_once(page, "entries=read(await FM1Workbench.samplesRead(progress));",
                        "entries=read(await FM1Workbench.samplesRead(progress));readFailed=false;")
    page = replace_once(page, "$('sample-export').onclick=()=>action(async()=>{", """$('sample-export').onclick=()=>action(async()=>{
    if(readFailed && !confirm(FM1I18n.t('设备采样读取失败。仍要保存网页中的采样库吗？')))return;
    """)

    translations = json.dumps(MESSAGES, ensure_ascii=False, indent=2)[1:-1]
    page = replace_once(page, "const messages={", "const messages={" + translations + ",")
    page = replace_once(page, ">切回官方 Open 固件</button>", ">切回 HearKey-1</button>")
    page = replace_once(page, ":'官方 Open 固件');", ":'HearKey-1');")
    page = replace_once(page, ",'连接 FM1，确认备份后点击“开始更新”。');", ",'仅连接一台 FM-1。写入期间保持供电和 USB 连接。');")
    page = section(page, '<article id="manual-update"', '<article id="manual-help"', """<article id="manual-update" class="manual-chapter" tabindex="-1">
<h3>09 · 更新固件</h3>
<p>从 V15 安装 HearKey-1 需要强制烧录，可能导致数据丢失或无法开机。</p>
<p>恢复原厂 V15 会覆盖所有音色。若恢复中断，请重新选择同一目标。</p>
<p><a href="https://kitao.dev/hearkey-1/#installation">HearKey-1 · kitao.dev</a></p>
</article>""")
    return page
