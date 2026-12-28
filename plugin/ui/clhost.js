/* ChordLens plugin bridge.
   Loaded only inside the VST3 / AU / Standalone build. It connects the ChordLens page to the
   C++ side (JUCE): notes go out as sound and/or MIDI, DAW MIDI comes in, settings are saved
   with the DAW project, and files and drags go through the host. */
(function () {
  'use strict';
  const J = window.__JUCE__;
  if (!J || !J.backend) return;
  const init = J.initialisationData || {};
  const first = (x) => (Array.isArray(x) ? x[0] : x);
  const info = first(init.plugin) || {};
  const emit = (o) => J.backend.emitEvent('cl', o);
  const parse = (t) => { try { const o = JSON.parse(t || '{}'); return o && typeof o === 'object' ? o : {}; } catch (e) { return {}; } };

  /* ---------- native functions (same protocol as JUCE's own helper) ---------- */
  let nextId = 1000;
  const pending = new Map();
  J.backend.addEventListener('__juce__complete', ({ promiseId, result }) => {
    const r = pending.get(promiseId);
    if (r) { pending.delete(promiseId); r(result); }
  });
  const call = (name, ...params) => new Promise((res) => {
    const id = nextId++;
    pending.set(id, res);
    J.backend.emitEvent('__juce__invoke', { name, params, resultId: id });
  });

  /* ---------- storage: per-project keys live in the DAW project, the rest on this computer ---------- */
  const PROJECT_KEYS = new Set(['v5-history', 'v4-key', 'v4-mode', 'v4-patch', 'v4-vol', 'v4-verb', 'v4-capo',
    'v4-tuning', 'v5-scale', 'v5-scale-on', 'cl-out']); // 'cl-keysport' stays on this computer
  const stores = { project: parse(first(init.project)), global: parse(first(init.global)) };
  const flushT = {};
  const flush = (which) => {
    clearTimeout(flushT[which]);
    flushT[which] = setTimeout(() => emit({ t: 'store', which, json: JSON.stringify(stores[which]) }), 250);
  };
  const where = (k) => (PROJECT_KEYS.has(k) ? 'project' : 'global');
  const store = {
    get(k, d) { const s = stores[where(k)]; return Object.prototype.hasOwnProperty.call(s, k) ? s[k] : d; },
    set(k, v) {
      const w = where(k); stores[w][k] = String(v); flush(w);
      if (k === 'v4-vol') emit({ t: 'set', k: 'vol', v: parseFloat(v) });
      if (k === 'v4-verb') emit({ t: 'set', k: 'verb', v: parseFloat(v) });
    },
    del(k) { const w = where(k); delete stores[w][k]; flush(w); }
  };

  /* ---------- instruments: the page "plays" these, we turn them into note events ---------- */
  let quiet = 0; // > 0 while showing notes that came from the DAW (the plugin already plays those)
  const now = () => performance.now() / 1000;
  const toMidi = (n) => (typeof n === 'number' ? n : Math.round(window.Tone ? Tone.Frequency(n).toMidi() : 60));
  const toSec = (d) => (typeof d === 'number' ? d : (window.Tone ? Tone.Time(d).toSeconds() : 1));
  const later = (ms, f) => (ms < 4 ? f() : setTimeout(f, ms));
  function instrument(kind) {
    const i = kind === 'guitar' ? 1 : 0;
    const delay = (t) => (t === undefined || t === null ? 0 : Math.max(0, (t - now()) * 1000));
    const vel = (v) => Math.max(0.05, Math.min(1, v === undefined ? 0.8 : v));
    return {
      connect() { return this; },
      triggerAttack(n, t, v) { if (quiet) return; const m = toMidi(n); later(delay(t), () => emit({ t: 'on', n: m, v: vel(v), i })); },
      triggerRelease(n, t) { if (quiet) return; const m = toMidi(n); later(delay(t), () => emit({ t: 'off', n: m, i })); },
      triggerAttackRelease(n, dur, t, v) {
        if (quiet) return;
        const m = toMidi(n), d = delay(t), len = Math.max(0.05, toSec(dur)) * 1000;
        later(d, () => emit({ t: 'on', n: m, v: vel(v), i }));
        setTimeout(() => emit({ t: 'off', n: m, i }), d + len);
      },
      releaseAll() { emit({ t: 'alloff' }); }
    };
  }

  /* ---------- files ---------- */
  const toB64 = (bytes) => { let s = ''; const u = new Uint8Array(bytes); for (let k = 0; k < u.length; k += 0x8000) s += String.fromCharCode.apply(null, u.subarray(k, k + 0x8000)); return btoa(s); };
  const fromB64 = (b) => { const s = atob(b), u = new Uint8Array(s.length); for (let k = 0; k < s.length; k++) u[k] = s.charCodeAt(k); return u; };
  async function saveFile(blob, name) {
    const buf = await blob.arrayBuffer();
    const r = await call('saveFile', name, toB64(buf));
    if (r === 'error' && api.toast) api.toast('Could not save ' + name);
  }
  async function openFile() {
    const r = await call('openFile');
    if (!r || !r.b64) return null;
    const u = fromB64(r.b64);
    return { name: r.name, arrayBuffer: async () => u.buffer };
  }

  /* ---------- public object the page uses ---------- */
  const api = {
    kind: info.kind || 'instrument', // 'instrument' or 'midifx'
    host: info.host || '',
    bpm: 0, playing: false,
    store, instrument, saveFile, openFile,
    set(k, v) { emit({ t: 'set', k, v }); },
    onMidi(cb) {
      J.backend.addEventListener('midi', (o) => {
        quiet++;
        try { (o.e || []).forEach(m => cb(m)); } finally { quiet--; }
      });
    },
    expose(o) { Object.assign(api, o); }
  };
  J.backend.addEventListener('host', (h) => { api.bpm = +h.bpm || 0; api.playing = !!h.playing; });
  window.CLHost = api;

  /* ---------- settings the C++ side needs right away ---------- */
  const midiFx = api.kind === 'midifx';
  let out = midiFx ? 'midi' : (store.get('cl-out', 'own') === 'midi' ? 'midi' : 'own');
  const isMac = /Mac/.test(navigator.platform || navigator.userAgent);
  let keysPort = store.get('cl-keysport', isMac ? 'virtual' : '');
  emit({ t: 'set', k: 'vol', v: parseFloat(store.get('v4-vol', '-8')) });
  emit({ t: 'set', k: 'verb', v: parseFloat(store.get('v4-verb', '25')) });
  emit({ t: 'set', k: 'patch', v: store.get('v4-patch', 'grand') });
  emit({ t: 'set', k: 'out', v: out });
  emit({ t: 'set', k: 'keysport', v: keysPort });

  /* ---------- extra controls: output mode and drag-to-DAW ---------- */
  let dragged = false;
  function startDrag(getter, e, arg, quiet) {
    if (e.button !== undefined && e.button !== 0) return;
    const m = api[getter] && api[getter](arg);
    if (!m) { if (!quiet && api.toast) api.toast(getter === 'progMidi' ? 'Play or type a few chords first' : 'Play or set a chord first'); return; }
    emit({ t: 'prep', name: m.name, b64: toB64(m.bytes) });
    const x0 = e.clientX, y0 = e.clientY;
    let sent = false;
    const move = (ev) => {
      if (sent || Math.hypot(ev.clientX - x0, ev.clientY - y0) < 6) return;
      sent = true; dragged = true; emit({ t: 'drag' });
    };
    const up = () => { window.removeEventListener('pointermove', move); window.removeEventListener('pointerup', up); };
    window.addEventListener('pointermove', move); window.addEventListener('pointerup', up);
  }
  document.addEventListener('DOMContentLoaded', () => {
    document.body.classList.add('in-plugin');
    const css = document.createElement('style');
    css.textContent = `.cl-drag{cursor:grab;touch-action:none}.cl-drag:active{cursor:grabbing}
      .cl-out{display:flex;gap:6px}.cl-out .chipbtn{min-width:52px}
      .cl-row{display:flex;align-items:center;justify-content:space-between;gap:10px;margin:6px 0 4px}.cl-row select{max-width:62%}
      #hist-strip .hchip,#c-name,#p-box .pb{cursor:grab}
      .cl-note{color:var(--dim);font-size:.72rem;line-height:1.35;margin:0 0 6px}`;
    document.head.appendChild(css);
    // Output mode, at the top of the Sound menu
    const pop = document.getElementById('pop-sound');
    if (pop) {
      const h = pop.querySelector('h4');
      const box = document.createElement('div');
      if (midiFx) {
        box.innerHTML = '<p class="cl-note">MIDI FX: every chord you play here goes out as MIDI to the instrument on this track.</p>';
        ['patches', 'vol', 'verb', 'mute'].forEach(id => { const el = document.getElementById(id); if (el) (el.closest('.row') || el).style.display = 'none'; });
        pop.querySelectorAll('hr').forEach(x => x.style.display = 'none');
      } else {
        box.innerHTML = `<div class="cl-row"><span>Own sound</span><div class="cl-out" id="cl-out">
            <button class="chipbtn" data-o="own" title="ChordLens plays its piano or guitar">On</button>
            <button class="chipbtn" data-o="midi" title="Silent: use the MIDI out with your own instruments">Off</button></div></div>
          <p class="cl-note">MIDI out always carries every note, from the DAW track and from playing here. Set another instrument's MIDI input to ChordLens to play it with any sound.</p>`;
        const paint = () => box.querySelectorAll('[data-o]').forEach(b => b.classList.toggle('on', b.dataset.o === out));
        box.addEventListener('click', (e) => {
          const b = e.target.closest('[data-o]'); if (!b) return;
          out = b.dataset.o; store.set('cl-out', out); emit({ t: 'set', k: 'out', v: out }); paint();
        });
        paint();
      }
      // Play into the DAW, so it records what you play here like a hardware keyboard
      const keys = document.createElement('div');
      keys.innerHTML = `<div class="cl-row"><span>Play into the DAW</span><select class="mini" id="cl-keys"><option value="">Off</option></select></div>
        <p class="cl-note" id="cl-keys-note"></p><hr>`;
      box.appendChild(keys);
      const sel = keys.querySelector('#cl-keys'), note = keys.querySelector('#cl-keys-note');
      const explain = () => {
        note.textContent = keysPort === 'virtual'
          ? 'ChordLens appears as a MIDI keyboard called "ChordLens Keys". Record on any track and what you play here is recorded (Logic and Ableton see it automatically; in Ableton turn on Track for it in Settings > Link, Tempo & MIDI).'
          : keysPort ? 'Notes you play here go to this MIDI port. Choose it as the input of the track you record on.'
          : (canVirtual ? 'Turn on to record what you play here, like a hardware keyboard.' : 'To record what you play here, install a free loopback port such as loopMIDI, choose it here, and choose it as the track input in your DAW.');
      };
      let canVirtual = isMac;
      const fill = (r) => {
        canVirtual = !!(r && r.virtual);
        sel.innerHTML = '<option value="">Off</option>' + (canVirtual ? '<option value="virtual">ChordLens Keys (MIDI keyboard)</option>' : '') +
          ((r && r.ports) || []).map(p => `<option value="${String(p.id).replace(/"/g, '&quot;')}">${String(p.name).replace(/</g, '&lt;')}</option>`).join('');
        if (keysPort && ![...sel.options].some(o => o.value === keysPort)) sel.insertAdjacentHTML('beforeend', `<option value="${keysPort.replace(/"/g, '&quot;')}">(not connected)</option>`);
        sel.value = keysPort; explain();
      };
      fill({ virtual: isMac, ports: [] });
      call('midiPorts').then(fill);
      document.getElementById('btn-sound') && document.getElementById('btn-sound').addEventListener('click', () => call('midiPorts').then(fill));
      sel.addEventListener('change', () => { keysPort = sel.value; store.set('cl-keysport', keysPort); emit({ t: 'set', k: 'keysport', v: keysPort }); explain(); });
      if (h) h.after(box); else pop.prepend(box);
    }
    // Drag buttons
    const mk = (getter, title) => {
      const b = document.createElement('button');
      b.className = 'mini cl-drag'; b.textContent = '⇲ Drag MIDI'; b.title = title;
      b.addEventListener('pointerdown', (e) => startDrag(getter, e));
      b.addEventListener('click', (e) => e.preventDefault());
      return b;
    };
    const histTools = document.querySelector('#p-history .tools');
    if (histTools) histTools.insertBefore(mk('progMidi', 'Drag the progression onto a DAW track as a MIDI clip'), document.getElementById('hist-export'));
    const strip = document.getElementById('hist-strip');
    if (strip) strip.addEventListener('pointerdown', (e) => {
      const chip = e.target.closest('[data-i]');
      if (!chip || e.target.closest('[data-x]')) return;
      startDrag('entryMidi', e, +chip.dataset.i, true);
    });
    ['c-name'].forEach(id => { const el = document.getElementById(id); if (el) el.addEventListener('pointerdown', (e) => startDrag('chordMidi', e, null, true)); });
    const boxPanel = document.querySelector('#p-box .pb');
    if (boxPanel) boxPanel.addEventListener('pointerdown', (e) => startDrag('chordMidi', e, null, true));
    // a drag must not also count as a tap
    document.addEventListener('pointerdown', () => { dragged = false; }, true);
    document.addEventListener('click', (e) => { if (dragged) { dragged = false; e.stopPropagation(); e.preventDefault(); } }, true);
    const chordHead = document.querySelector('#p-chord .ph');
    if (chordHead) {
      const tools = document.createElement('span'); tools.className = 'tools';
      tools.appendChild(mk('chordMidi', 'Drag this chord onto a DAW track as a MIDI clip'));
      chordHead.appendChild(tools);
    }
    checkForUpdate();
  }, { once: true });

  /* ---------- tell the user when a newer version is out (checked once a day) ---------- */
  const newer = (a, b) => { const x = a.split('.').map(Number), y = b.split('.').map(Number); for (let i = 0; i < 3; i++) { if ((x[i] || 0) !== (y[i] || 0)) return (x[i] || 0) > (y[i] || 0); } return false; };
  function checkForUpdate() {
    const mine = String(info.version || '0.0.0');
    const last = +store.get('cl-upd-at', '0');
    const known = store.get('cl-upd-ver', '');
    const show = (v, url) => {
      if (!v || !newer(v, mine) || store.get('cl-upd-skip', '') === v) return;
      const bar = document.createElement('div');
      bar.id = 'cl-update';
      bar.style.cssText = 'position:fixed;left:50%;bottom:14px;transform:translateX(-50%);z-index:9999;background:#13303a;color:#e8edf3;border:1px solid #35d0e6;border-radius:12px;padding:9px 12px;display:flex;gap:10px;align-items:center;font-size:.85rem;box-shadow:0 6px 24px #0008';
      bar.innerHTML = `<span>ChordLens <b>${v}</b> is available (you have ${mine}).</span>
        <button class="chipbtn on" id="cl-upd-get">Download</button><button class="chipbtn" id="cl-upd-later">Later</button><button class="chipbtn" id="cl-upd-skip">Skip this version</button>`;
      document.body.appendChild(bar);
      bar.querySelector('#cl-upd-get').onclick = () => { call('openURL', url || 'https://sampatwardhan100-lab.github.io/ChordLens/download/'); bar.remove(); };
      bar.querySelector('#cl-upd-later').onclick = () => bar.remove();
      bar.querySelector('#cl-upd-skip').onclick = () => { store.set('cl-upd-skip', v); bar.remove(); };
    };
    if (known) show(known, 'https://sampatwardhan100-lab.github.io/ChordLens/download/');
    if (Date.now() - last < 20 * 3600 * 1000) return;
    fetch('https://api.github.com/repos/sampatwardhan100-lab/ChordLens/releases?per_page=20', { headers: { Accept: 'application/vnd.github+json' } })
      .then(r => (r.ok ? r.json() : []))
      .then(list => {
        store.set('cl-upd-at', String(Date.now()));
        const rel = (list || []).filter(r => !r.draft && /^plugin-v\d/.test(r.tag_name || ''))
          .map(r => ({ v: r.tag_name.replace(/^plugin-v/, ''), url: 'https://sampatwardhan100-lab.github.io/ChordLens/download/' }))
          .sort((a, b) => (newer(a.v, b.v) ? -1 : 1))[0];
        if (rel) { store.set('cl-upd-ver', rel.v); if (!known) show(rel.v, rel.url); }
      })
      .catch(() => {});
  }
})();
