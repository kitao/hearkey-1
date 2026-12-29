// Installed in the Workbench controls' scope. The panel-only app has no
// writable sample bank. Updater.install already checks the rebooted device.
function showUpdateState() {
  const stock = pkg?.kind === 'stock';
  const voices = stock && connected && updater.identity === stockPkg.product;
  const force = $('force-update').checked;
  const resume = connected && updater.mode === 'loader';
  const action = stock ? (voices ? '恢复原厂音色' : '刷入原厂 V15')
                       : force ? '强制烧录' : '开始更新';
  FM1I18n.text($('install'), action);
  $('quick-connect').hidden = !connecting;
  $('backup').disabled = busy || !connected || migration || same;
  $('force-warning').hidden = stock || !force;
  const next = !pkg || updateResult ? '' : busy ? '设备操作进行中，请稍候。'
    : migration ? '检测到其他固件：可点击“启用强制烧录并重新连接”。'
    : !connected ? ($('error').textContent ? '' : '下一步：连接设备。')
    : same ? ''
    : !$('backup').checked ? '下一步：勾选已备份确认，才能开始烧录。'
    : resume ? '请核对上次中断的烧录目标。'
    : voices ? '仅恢复 128 个出厂音色。'
    : stock ? '下一步：恢复原厂固件和音色，确认后开始写入。'
    : force ? '下一步：点击“强制烧录”，阅读并确认兼容风险。'
    : '下一步：点击“开始更新”。';
  FM1I18n.text($('update-next'), next);
}

$('install').addEventListener('click', async () => {
  if (busy || !connected || migration || same || !$('backup').checked || updater.link?.lost) return;
  const force = $('force-update').checked;
  const stock = pkg.kind === 'stock';
  if (updater.mode === 'loader') {
    const target = stock ? 'V15' : 'HearKey-1';
    if (!confirm(FM1I18n.t('仅在上次写入相同软件时继续。继续写入 ') + target + '?')) return;
  }
  if (stock) {
    const prompt = updater.identity === stockPkg.product
      ? '覆盖所有音色并恢复 128 个出厂音色？'
      : '安装原厂 V15 并覆盖所有音色？项目和采样可能丢失。';
    if (!confirm(FM1I18n.t(prompt))) return;
  } else if (force) {
    const risk = '警告：可能与设备不兼容，可能丢失数据或无法开机，需要专用工具恢复。仅当确认目标设备为 FM1 并接受风险时继续。';
    if (!confirm(FM1I18n.t('确认强制烧录？当前设备：') + updater.identity + '\n\n' + FM1I18n.t(risk))) return;
  }
  busy = writing = true;
  enable();
  FM1I18n.text($('error'), '');
  try {
    await updater.install({ force });
    updateResult = stock ? 'stock' : 'ready';
    $('device-identity').textContent = pkg.product;
    status(stock ? '原厂 V15 和 128 个出厂音色已恢复。请切换音色试听。' : 'HearKey-1 已安装。', 100);
  } catch (error) {
    clearUpdateConnection('升级未完成；请保留本网页，检查设备连接后重试');
    FM1I18n.text($('error'), error.message);
  } finally {
    busy = writing = connected = false;
    $('backup').checked = false;
    enable();
  }
});
