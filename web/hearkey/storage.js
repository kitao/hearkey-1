/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Keep track of the Workbench's own saves, including those made while this tab is
 * in the background. The separate trial uses the same interface with a private prefix.
 */
((prefix, install) => {
  let address, last;
  function checkMemory() {
    try {
      if (address && window.localStorage.getItem(address) !== last) location.reload();
    } catch {
      // The Workbench shows a warning if it cannot save.
    }
  }
  window.addEventListener('storage', event => {
    if (event.key === address || event.key === null) checkMemory();
  });
  window.addEventListener('focus', checkMemory);
  install({
    getItem(key) {
      address = undefined;
      last = window.localStorage.getItem(prefix + key);
      // The SDK silently boots empty on an unreadable or short image.
      // Only authorize writes after checking the same v4 image size it reads.
      if (last !== null && atob(last).length !== 536576)
        throw new Error('Incomplete progress record.');
      address = prefix + key;
      return last;
    },
    setItem(key, value) {
      // A failed initial read starts an empty simulation. Never let that
      // simulation replace a record that the browser would not let us read.
      if (address !== prefix + key) throw new Error('Progress could not be read.');
      window.localStorage.setItem(address, value);
      last = value;
    },
  });
})(/*PREFIX*/, localStorage => {
/*WORKBENCH*/
});
