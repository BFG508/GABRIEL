// Keeps the page in the browser, so that the game also opens without the
// Internet. With a connection, the player always gets the newest version.
const PLACE = 'gabriel';
const FILES = ['./', 'app.webmanifest', 'logo.svg'];

self.addEventListener('install', (event) => {
  event.waitUntil(caches.open(PLACE).then((cache) => cache.addAll(FILES)).then(() => self.skipWaiting()));
});

self.addEventListener('activate', (event) => event.waitUntil(self.clients.claim()));

async function answer(request) {
  const cache = await caches.open(PLACE);
  try {
    const fresh = await fetch(request, { cache: 'no-cache' });
    if (fresh.ok) await cache.put(request, fresh.clone());
    return fresh;
  } catch (error) {
    const kept = await cache.match(request, { ignoreSearch: true });
    if (kept) return kept;
    throw error;
  }
}

self.addEventListener('fetch', (event) => {
  if (event.request.method === 'GET' && new URL(event.request.url).origin === self.location.origin) event.respondWith(answer(event.request));
});
