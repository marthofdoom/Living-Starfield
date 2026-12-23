// Generation off the main thread: ultra can take seconds.
import { loadGenerator } from './ls.js?v=6ea1218';
import { COMMIT } from './version.js?v=6ea1218';

const get = async (url) => {
  const r = await fetch(url + '?v=' + COMMIT);
  if (!r.ok) throw new Error(url + ': HTTP ' + r.status);
  return r.arrayBuffer();
};
const load = () => Promise.all([get('lsgen.wasm'), get('modules.lsm')]).then(([w, m]) => loadGenerator(w, m));
let ready = load();

onmessage = async ({ data: q }) => {
  try {
    const g = await ready;
    if (q.type === 'recipes') return postMessage({ id: q.id, result: g.recipes() });
    const t0 = performance.now();
    const json = g.generate(q.recipe, q.seed, q.holder);
    postMessage({ id: q.id, result: { json, ms: performance.now() - t0 } });
  } catch (e) {
    ready = load();  // a trapped instance is not used again
    postMessage({ id: q.id, error: e.message || String(e) });
  }
};
