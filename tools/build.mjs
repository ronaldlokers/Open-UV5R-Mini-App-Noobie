// node tools/build.mjs <dir>: builds the app in <dir> with the firmware's own web toolchain and prints its size.
import { execFileSync } from 'node:child_process';
import { existsSync, mkdirSync, readFileSync, readdirSync, writeFileSync, renameSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const REPO = 'https://github.com/MegaTheLEGEND/Open-UV5R-Mini', SITE = 'https://megathelegend.github.io/Open-UV5R-Mini/';
const COMMIT = 'd0be92969eee0d4ba8596bf9aed318039a30ae28';
const root = resolve(import.meta.dirname, '..'), fw = `${root}/.cache/fw`, site = `${root}/.cache/site`;

const dir = process.argv[2];
if (!dir) { console.error('usage: node tools/build.mjs <dir>'); process.exit(1); }
const app = resolve(dir);

if (!existsSync(fw)) execFileSync('git', ['clone', '-q', REPO, fw], { stdio: 'inherit' });
execFileSync('git', ['-C', fw, '-c', 'advice.detachedHead=false', 'checkout', '-q', COMMIT], { stdio: 'inherit' });
mkdirSync(`${site}/toolchain`, { recursive: true });
for (const n of ['llvm.wasm.gz', 'clang-include.json', 'libclang_rt.builtins.a']) {
  const to = `${site}/toolchain/${n}`;
  if (existsSync(to)) continue;
  const r = await fetch(`${SITE}toolchain/${n}`);
  if (!r.ok) throw new Error(`${n}: HTTP ${r.status}`);
  writeFileSync(`${to}.part`, new Uint8Array(await r.arrayBuffer()));
  renameSync(`${to}.part`, to);
}

const from = p => import(pathToFileURL(`${fw}/${p}`).href);
const { joinFiles } = await from('web/lib/appfiles.js');
const { applyManifest, sourceList } = await from('web/lib/repos.js');
// with a manifest.json: exactly what the web app's Sources page builds, so a file missing from its list fails here too
const man = existsSync(`${app}/manifest.json`) ? readFileSync(`${app}/manifest.json`, 'utf8') : null;
const names = (man && sourceList(man)) || readdirSync(app).filter(n => /\.(c|cpp|h|hpp)$/.test(n)).sort();
const text = names.map(name => ({ name, text: readFileSync(`${app}/${name}`, 'utf8').replace(/\r/g, '') }));
process.chdir(fw); // checkout() reads the firmware's sources from the current folder
const { checkout } = await from('tests/userbuild.mjs');
const { buildApp } = await from('web/tools/nodebuild.mjs');
try {
  const m = await buildApp(site, checkout(), man ? applyManifest(joinFiles(text), man) : joinFiles(text));
  if (!m) throw new Error('it needs something this system has not');
  console.log(`${m.name}: ${m.data.length} bytes`);
} catch (e) {
  console.error(e.message.split(' | ').join('\n'));
  process.exit(1);
}
