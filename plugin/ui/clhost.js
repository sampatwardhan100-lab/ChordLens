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
    'v4-tuning', 'v5-scale', 'v5-scale-on', 'cl-out']);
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
  let out = midiFx ? 'midi' : store.get('cl-out', 'own');
  emit({ t: 'set', k: 'vol', v: parseFloat(store.get('v4-vol', '-8')) });
  emit({ t: 'set', k: 'verb', v: parseFloat(store.get('v4-verb', '25')) });
  emit({ t: 'set', k: 'patch', v: store.get('v4-patch', 'grand') });
  emit({ t: 'set', k: 'out', v: out });

  /* ---------- extra controls: output mode and drag-to-DAW ---------- */
  function startDrag(getter, e) {
    if (e.button !== undefined && e.button !== 0) return;
    const m = api[getter] && api[getter]();
    if (!m) { if (api.toast) api.toast(getter === 'progMidi' ? 'Play or type a few chords first' : 'Play or set a chord first'); return; }
    emit({ t: 'prep', name: m.name, b64: toB64(m.bytes) });
    const x0 = e.clientX, y0 = e.clientY;
    let sent = false;
    const move = (ev) => {
      if (sent || Math.hypot(ev.clientX - x0, ev.clientY - y0) < 5) return;
      sent = true; emit({ t: 'drag' });
    };
    const up = () => { window.removeEventListener('pointermove', move); window.removeEventListener('pointerup', up); };
    window.addEventListener('pointermove', move); window.addEventListener('pointerup', up);
  }
  document.addEventListener('DOMContentLoaded', () => {
    document.body.classList.add('in-plugin');
    const css = document.createElement('style');
    css.textContent = `.cl-drag{cursor:grab;touch-action:none}.cl-drag:active{cursor:grabbing}
      .cl-out{display:flex;gap:6px;margin:4px 0 8px}.cl-out .chipbtn{flex:1}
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
        box.innerHTML = `<div class="cl-out" id="cl-out">
            <button class="chipbtn" data-o="own" title="Play ChordLens's own piano and guitar">Own sound</button>
            <button class="chipbtn" data-o="midi" title="Send MIDI out to another instrument">MIDI out</button>
            <button class="chipbtn" data-o="both" title="Own sound and MIDI out">Both</button></div>
          <p class="cl-note">MIDI out: set another instrument track's MIDI input to ChordLens to play it with any sound.</p><hr>`;
        const paint = () => box.querySelectorAll('[data-o]').forEach(b => b.classList.toggle('on', b.dataset.o === out));
        box.addEventListener('click', (e) => {
          const b = e.target.closest('[data-o]'); if (!b) return;
          out = b.dataset.o; store.set('cl-out', out); emit({ t: 'set', k: 'out', v: out }); paint();
        });
        paint();
      }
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
    const chordHead = document.querySelector('#p-chord .ph');
    if (chordHead) {
      const tools = document.createElement('span'); tools.className = 'tools';
      tools.appendChild(mk('chordMidi', 'Drag this chord onto a DAW track as a MIDI clip'));
      chordHead.appendChild(tools);
    }
  }, { once: true });
})();
