// Service Worker: hält die App offline verfügbar (Cache zuerst, dann Netz).
const CACHE = 'ds-emulator-v21';
const FILES = ['./', './index.html', './manifest.webmanifest', './apple-touch-icon.png', './icon-192.png', './icon-512.png', './icon-maskable-512.png'];
self.addEventListener('install', (e) => {
  // Immer frisch vom Server laden und nur installieren, wenn die Seite wirklich zu dieser Version gehört
  e.waitUntil((async () => {
    const res = await Promise.all(FILES.map((f) => fetch(new Request(f, {cache: 'reload'}))));
    if (res.some((r) => !r.ok)) throw new Error('Datei fehlt');
    for (const r of res.slice(0, 2)) if (!(await r.clone().text()).includes("'" + CACHE + "'")) throw new Error('Server liefert noch die alte Version');
    const c = await caches.open(CACHE);
    await Promise.all(FILES.map((f, i) => c.put(f, res[i])));
  })());
});
self.addEventListener('message', (e) => { if (e.data === 'skipWaiting') self.skipWaiting(); });
self.addEventListener('activate', (e) => {
  e.waitUntil(caches.keys().then((keys) => Promise.all(keys.filter((k) => k !== CACHE).map((k) => caches.delete(k)))).then(() => self.clients.claim()));
});
self.addEventListener('fetch', (e) => {
  const req = e.request;
  if (req.method !== 'GET' || new URL(req.url).origin !== location.origin || new URL(req.url).pathname.includes('/cheats/')) return;
  e.respondWith(
    caches.match(req, {ignoreSearch: true}).then((hit) => hit || fetch(req).then((res) => {
      if (res.ok) { const copy = res.clone(); caches.open(CACHE).then((c) => c.put(req, copy)); }
      return res;
    }).catch(() => (req.mode === 'navigate' ? caches.match('./index.html') : Response.error())))
  );
});
