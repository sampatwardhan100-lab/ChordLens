/* ChordLens offline support: keeps the app, audio engine and sounds on the device. */
const CACHE = 'chordlens-5.0';
const CORE = [
  "./",
  "index.html",
  "next/",
  "next/index.html",
  "vendor/tone.js",
  "manifest.webmanifest",
  "brand/favicon.svg",
  "brand/favicon.ico",
  "brand/apple-touch-icon.png",
  "brand/app-icon-192.png",
  "brand/app-icon-512.png",
  "samples/piano/A1.mp3",
  "samples/piano/A2.mp3",
  "samples/piano/A3.mp3",
  "samples/piano/A4.mp3",
  "samples/piano/A5.mp3",
  "samples/piano/A6.mp3",
  "samples/piano/A7.mp3",
  "samples/piano/C1.mp3",
  "samples/piano/C2.mp3",
  "samples/piano/C3.mp3",
  "samples/piano/C4.mp3",
  "samples/piano/C5.mp3",
  "samples/piano/C6.mp3",
  "samples/piano/C7.mp3",
  "samples/piano/C8.mp3",
  "samples/piano/Ds1.mp3",
  "samples/piano/Ds2.mp3",
  "samples/piano/Ds3.mp3",
  "samples/piano/Ds4.mp3",
  "samples/piano/Ds5.mp3",
  "samples/piano/Ds6.mp3",
  "samples/piano/Ds7.mp3",
  "samples/piano/Fs1.mp3",
  "samples/piano/Fs2.mp3",
  "samples/piano/Fs3.mp3",
  "samples/piano/Fs4.mp3",
  "samples/piano/Fs5.mp3",
  "samples/piano/Fs6.mp3",
  "samples/piano/Fs7.mp3",
  "samples/guitar/B2.mp3",
  "samples/guitar/B3.mp3",
  "samples/guitar/B4.mp3",
  "samples/guitar/D2.mp3",
  "samples/guitar/D3.mp3",
  "samples/guitar/D4.mp3",
  "samples/guitar/D5.mp3",
  "samples/guitar/F2.mp3",
  "samples/guitar/F3.mp3",
  "samples/guitar/F4.mp3",
  "samples/guitar/Gs2.mp3",
  "samples/guitar/Gs3.mp3",
  "samples/guitar/Gs4.mp3"
];

self.addEventListener('install', (e) => {
  e.waitUntil(caches.open(CACHE).then((c) => c.addAll(CORE)).then(() => self.skipWaiting()));
});
self.addEventListener('activate', (e) => {
  e.waitUntil(caches.keys().then((keys) => Promise.all(keys.filter((k) => k.startsWith('chordlens-') && k !== CACHE).map((k) => caches.delete(k)))).then(() => self.clients.claim()));
});
self.addEventListener('fetch', (e) => {
  const req = e.request;
  if (req.method !== 'GET') return;
  const url = new URL(req.url);
  if (url.origin !== self.location.origin) return;
  const isPage = req.mode === 'navigate' || url.pathname.endsWith('/') || url.pathname.endsWith('.html');
  if (isPage) {
    // Pages: try the network first so updates arrive, fall back to the saved copy offline
    e.respondWith(fetch(req).then((r) => { if (r.ok) { const cp = r.clone(); caches.open(CACHE).then((c) => c.put(req, cp)); } return r; })
      .catch(() => caches.match(req).then((m) => m || caches.match(new URL('index.html', self.registration.scope).href))));
    return;
  }
  // Everything else (engine, sounds, icons): saved copy first, network if missing
  e.respondWith(caches.match(req).then((m) => m || fetch(req).then((r) => { if (r.ok) { const cp = r.clone(); caches.open(CACHE).then((c) => c.put(req, cp)); } return r; })));
});
