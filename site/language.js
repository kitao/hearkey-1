const key = 'kitao.dev.language';
const menu = document.querySelector('nav');
const buttons = menu.querySelectorAll('button');
let preference;

try {
  const stored = localStorage.getItem(key);
  if (stored === 'en' || stored === 'ja') preference = stored;
} catch {
  // Language selection also works without storage.
}

function showLanguage() {
  const languages = navigator.languages?.length ? navigator.languages : [navigator.language];
  const language =
    preference ||
    languages
      .map((tag) => tag.toLowerCase().split('-')[0])
      .find((lang) => lang === 'en' || lang === 'ja') ||
    'en';
  document.documentElement.lang = language;
  for (const button of buttons) button.setAttribute('aria-pressed', button.lang === language);
}

for (const button of buttons) {
  button.addEventListener('click', () => {
    preference = button.lang;
    showLanguage();
    try {
      localStorage.setItem(key, preference);
    } catch {
      // Keep the selection for this page.
    }
  });
}
// Keep the Workbench's language and font metrics when the article switches languages.
document.getElementById('instrument').lang = document.documentElement.lang;
showLanguage();
menu.hidden = false;
window.addEventListener('languagechange', showLanguage);

// The original release links to #install, an ID also used by the SDK updater.
function followInstallationLink() {
  if (location.hash === '#install') location.replace('#installation');
}
window.addEventListener('hashchange', followInstallationLink);
followInstallationLink();

// On a phone the panel's PLAY button may be outside the visible part of the keyboard.
const preview = document.getElementById('preview-play');
const play = document.querySelector('#sim-device [data-button="12"]');
function showAvailability() {
  preview.disabled = play.disabled;
}
new MutationObserver(showAvailability).observe(play, { attributes: true, attributeFilter: ['disabled'] });
showAvailability();
preview.addEventListener('click', () => {
  play.click();
  document.querySelector('.device-scroll').scrollIntoView({ block: 'nearest' });
});
