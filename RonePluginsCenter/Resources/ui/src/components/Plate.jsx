import React, { useState } from 'react'
import { Glyph, hasGlyph } from '../glyphs'
import { accentOf, mixHex, shortName, tint } from '../catalog'

// A plugin's mark on a graphite plate with a thin frame in its own colour: the one icon of a plugin everywhere in the
// Center (lists, updates, the dock, the learn page). RONE VST MANAGER keeps its own white icon as it is (Liran
// 21.12.2026), and a plugin whose mark is not drawn yet shows its icon file, then its first letters.
export default function Plate ({ plugin, size = 44, className = '' }) {
  const [broken, setBroken] = useState(false)
  if (!plugin) return null
  const acc = accentOf(plugin)
  const r = Math.round(size * 0.25)
  const box = { width: size, height: size, borderRadius: r }
  if (plugin.kind !== 'app' && hasGlyph(plugin.id)) {
    return (
      <span className={`cp ${className}`} aria-hidden="true"
            style={{ ...box, borderWidth: size < 34 ? 1 : 1.5, borderColor: mixHex(acc, 0.8, '#2A2E35'),
              backgroundImage: `radial-gradient(90% 70% at 50% 0%, ${tint(acc, 0.16)}, transparent 70%), linear-gradient(#202328, #131519)` }}>
        <Glyph id={plugin.id} color={mixHex(acc, 0.88, '#FFFFFF')} style={{ width: Math.round(size * 0.7), height: Math.round(size * 0.7) }} />
      </span>
    )
  }
  if (!broken && plugin.logoUrl) {
    return <img src={plugin.logoUrl} alt="" width={size} height={size} className={`flex-none ${className}`} style={box} onError={() => setBroken(true)} />
  }
  return (
    <span className={`cp ttl ${className}`} style={{ ...box, borderWidth: 1, borderColor: 'rgb(var(--line3))', fontSize: Math.round(size * 0.34) }} aria-hidden="true">
      {shortName(plugin).substring(0, 2).toUpperCase()}
    </span>
  )
}

// The window a unit stands in: its colour as light from the side, its mark big and faded behind it, the unit on its
// floor. `drift` = the banner's slow move; `children` = tags, a play key, progress.
export function Bay ({ plugin, unit, onUnitError, power = false, wash = 0.12, drift = false, sheen = true, className = '', unitClass = '', unitStyle, frame = false, alt = '', style, children }) {
  const acc = accentOf(plugin)
  return (
    <span className={`bay ${className}`} style={{ '--w': tint(acc, wash), ...style }}>
      <span className="wash" />
      {plugin?.kind !== 'app' && hasGlyph(plugin?.id) && (
        <span className="echo" aria-hidden="true"><span className={drift ? 'go' : ''}><Glyph id={plugin.id} color={acc} /></span></span>
      )}
      <span className="unit-box">
        <span className={power ? 'fx-power absolute inset-0' : drift ? 'hero-push go' : 'absolute inset-0'}>
          {unit
            ? <img className={`unit ${unitClass}`} src={unit} alt={alt} style={unitStyle} onError={onUnitError} draggable={false} {...(frame ? { 'data-unit-frame': '' } : {})} />
            : plugin && <span className="absolute inset-0 grid place-items-center"><Plate plugin={plugin} size={84} className="card-icon" /></span>}
        </span>
      </span>
      <span className="floor" />
      {sheen && <span className="sheen" />}
      {children}
    </span>
  )
}

export function Screws ({ small = false, top = false }) {
  const c = `screw ${small ? 'screw-s' : ''}`
  return <>
    <span className={`${c} s-tl`} aria-hidden="true" /><span className={`${c} s-tr`} aria-hidden="true" />
    {!top && <><span className={`${c} s-bl`} aria-hidden="true" /><span className={`${c} s-br`} aria-hidden="true" /></>}
  </>
}
