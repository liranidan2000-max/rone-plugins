// The icon FILE of every plugin, drawn from the same mark the Center shows (ui/src/glyphs.jsx on the plate of
// ui/src/components/Plate.jsx): one drawing for the Center, the site, the mails and the manuals.
//
//   node tools/center-icons.mjs                      Resources/<Id>_icon.png (256 px) for every plugin with a mark
//   node tools/center-icons.mjs --out <dir> --size 512 [--ext png|webp] [--svg] [--only RoneThrow,RoneWide]
//
//   --versions <file>  another catalog, for a plugin that is not released yet
//
// RONE VST MANAGER has no mark on purpose: it keeps its own white icon (Liran, 21.12.2026).
// Needs `npm ci` in Resources/ui, and `sharp` from the site repo (or SHARP_FROM=<a folder that has it>).
import fs from 'node:fs'; import path from 'node:path'; import { createRequire } from 'node:module'; import { fileURLToPath } from 'node:url'
const here = path.dirname(fileURLToPath(import.meta.url)), ui = path.join(here, '..', 'Resources', 'ui')
const arg = (n, d) => { const i = process.argv.indexOf('--' + n); return i < 0 ? d : process.argv[i + 1] }
const req = createRequire(path.join(ui, 'package.json')), esbuild = req('esbuild')
const sharp = createRequire(path.join(process.env.SHARP_FROM || 'D:/RONE PLUGINS/WEBSITE RONE AUDIO', 'package.json'))('sharp')

const tmp = path.join(ui, 'node_modules', '.center-icons.cjs')
esbuild.buildSync({
  stdin: { contents: `export { GLYPHS, Glyph } from './src/glyphs.jsx'; export { accentOf, mixHex } from './src/catalog.js'; export { renderToStaticMarkup } from 'react-dom/server'; export { createElement } from 'react'`, resolveDir: ui, loader: 'jsx' },
  bundle: true, platform: 'node', format: 'cjs', outfile: tmp, loader: { '.js': 'jsx' }, logLevel: 'error', define: { 'import.meta.env': '{}' },
})
const { GLYPHS, Glyph, accentOf, mixHex, renderToStaticMarkup, createElement } = req(tmp)
fs.rmSync(tmp)
const man = JSON.parse(fs.readFileSync(arg('versions') || path.join(here, '..', '..', 'versions.json'), 'utf8'))
const catalog = new Map(man.plugins.map(p => [p.id, p]))

// One 100-unit square: the plate, its frame (the Plate's 1.5 px at 44 px, a touch finer when big), the mark on 70%.
export function iconSvg (id, size = 512) {
  const acc = accentOf(catalog.get(id) || { id }), mark = mixHex(acc, 0.88, '#FFFFFF')
  const glyph = renderToStaticMarkup(createElement(Glyph, { id, color: mark }))
    .replace(/<svg [^>]*>/, '<svg x="15" y="15" width="70" height="70" viewBox="0 0 100 100">').replace(/currentColor/g, mark)
  return `<svg xmlns="http://www.w3.org/2000/svg" width="${size}" height="${size}" viewBox="0 0 100 100"><defs>` +
    `<linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#202328"/><stop offset="1" stop-color="#131519"/></linearGradient>` +
    `<radialGradient id="r" cx=".5" cy="0" r="1" gradientTransform="translate(.5 0) scale(.9 .7) translate(-.5 0)"><stop offset="0" stop-color="${acc}" stop-opacity=".16"/><stop offset=".7" stop-color="${acc}" stop-opacity="0"/></radialGradient></defs>` +
    `<rect x="1.5" y="1.5" width="97" height="97" rx="23.5" fill="url(#g)"/><rect x="1.5" y="1.5" width="97" height="97" rx="23.5" fill="url(#r)" stroke="${mixHex(acc, 0.8, '#2A2E35')}" stroke-width="3"/>${glyph}</svg>`
}

const out = arg('out'), size = +arg('size', 256), ext = arg('ext', 'png'), only = (arg('only', '') || '').split(',').filter(Boolean)
const dir = out || path.join(here, '..', 'Resources')
fs.mkdirSync(dir, { recursive: true })
for (const id of Object.keys(GLYPHS)) {
  if (only.length && !only.includes(id)) continue
  const file = out ? path.join(dir, `${id}.${ext}`) : path.join(dir, `${id}_icon.png`)
  if (!only.length && !catalog.has(id)) continue   // a plugin still in development has no colour in the catalog yet: --only
  const img = sharp(Buffer.from(iconSvg(id, size)))
  await (ext === 'webp' ? img.webp({ quality: 92, alphaQuality: 100 }) : img.png({ compressionLevel: 9 })).toFile(file)
  if (process.argv.includes('--svg')) fs.writeFileSync(path.join(dir, id + '.svg'), iconSvg(id))
}
