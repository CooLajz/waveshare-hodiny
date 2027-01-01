const assert = require("node:assert/strict");
const path = require("node:path");
const test = require("node:test");
const { chromium } = require("playwright");

test("Instalátor přijme pouze výsledek posledního výběru verze", async (t) => {
  const browser = await chromium.launch({ channel: "chrome", headless: true });
  t.after(() => browser.close());
  const page = await browser.newPage({ locale: "cs-CZ" });
  const latest = "2.1.2", older = "2.0.0";
  const releases = [latest, older].map(version => ({
    version, manifest: `firmware/releases/${version}/manifest.json`,
  }));
  await page.route("**/*", route => {
    const file = new URL(route.request().url()).pathname.slice(1) || "index.html";
    if (!["index.html", "app.js", "styles.css", "vendor/esp-web-tools/install-button.js"].includes(file)) {
      return route.fulfill({ status: 204 });
    }
    return route.fulfill({ path: path.join(__dirname, "../docs", file) });
  });
  await page.addInitScript(releases => {
    // Pořadí dokončení čtení JSON řídí test bez časových prodlev.
    window.pending = [];
    window.fetch = async url => {
      if (url === "firmware/releases.json") return Response.json({ releases });
      const { version } = releases.find(release => release.manifest === url);
      const builds = [{ chipFamily: "ESP32-S3", parts: [{}, {}, {}, {}] }];
      return { ok: true, json: () => new Promise((resolve, reject) => {
        window.pending.push(fail => fail ? reject(new Error("Chyba čtení")) : resolve({ version, builds }));
      }) };
    };
  }, releases);

  const choose = version => page.selectOption("#firmware-select", version);
  const finish = (index, fail = false) => page.evaluate(([i, fail]) => window.pending[i](fail), [index, fail]);
  const check = async (version, state) => {
    const ready = state === "ready";
    const button = page.locator("#install-button");
    assert.equal(await page.inputValue("#firmware-select"), version);
    assert.equal(await page.textContent("#firmware-version"), `Verze ${version}`);
    assert.equal(await button.getAttribute("manifest"), ready ? `firmware/releases/${version}/manifest.json` : null);
    assert.equal(await button.isVisible(), ready);
    assert.equal(await page.isVisible("#installer-downgrade"), ready && version === older);
    assert.equal(await page.isVisible("#installer-status.error"), state === "error");
  };

  await page.goto("http://localhost/");
  await choose(older);
  await choose(latest);
  await finish(2);
  await finish(1);       // Opožděný úspěch starší verze.
  await check(latest, "ready");
  await finish(0, true); // Opožděná chyba prvního načtení téže verze.
  await check(latest, "ready");

  await choose(older);
  await choose(latest);
  await finish(3);
  await check(latest, "loading");
  await finish(4, true);
  await check(latest, "error");

  await choose(older);
  await finish(5);
  await check(older, "ready");

  await choose(latest);
  await choose(older);
  await finish(7, true);
  await finish(6);       // Starší výsledek nesmí obnovit instalaci po chybě.
  await check(older, "error");
});
