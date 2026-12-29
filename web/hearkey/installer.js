// The SDK's generic updater also supports migration from unknown firmware.
// HearKey-1 only accepts V15, a compatible Open build or the bundled loader.
async function identify(updater, force) {
  const { identity, pkg, link } = updater;
  const stock = pkg.kind === 'stock';
  // Force on an install is a second check of the V15 device just seen.
  if (force && !stock) check(identity === FM1_PACKAGE.stock.product, '设备身份已改变，请重新连接');
  if (identity === pkg.loaderIdentity) {
    updater.mode = 'loader';
    return { identity, resume: true };
  }
  if (identity === FM1_PACKAGE.stock.product) {
    updater.mode = force ? 'legacy' : 'migration';
    return { identity, migration: !force, legacy: force };
  }
  check(stock ? identity === FM1_PACKAGE.product : !force && openIdentity(identity),
        '不支持此设备或固件。');
  const cap = capability(await link.query(49));
  check(cap.family === pkg.family, '设备升级协议不匹配');
  check(cap.state === 0, '设备正在处理另一次升级');
  updater.mode = 'tagged';
  updater.family = cap.family;
  updater.current = cap.build;
  return { identity, current: cap.build, same: cap.build === pkg.build_id };
}
