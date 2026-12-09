import React, { forwardRef, useCallback, useEffect, useLayoutEffect, useRef, useState } from 'react'
import { say, shake } from '../press'

// The Center's keys in the one button language (brand-kit DESIGN.md, "Buttons and behaviour"; press.js).

const Check = () => <svg className="rb-ck" viewBox="0 0 24 24" aria-hidden="true"><path d="M5 12.5l4.2 4.2L19 7" /></svg>
const word = (s) => String(s || '').replace(/(…|\.\.\.)$/, '')

function useMerged (outer) {
  const own = useRef(null)
  const set = (n) => {
    own.current = n
    if (typeof outer === 'function') outer(n)
    else if (outer) outer.current = n
  }
  return [own, set]
}

// The size at rest, measured while the key shows its words: busy and done keep it, the key never jumps.
function useRestSize (ref, atRest) {
  const size = useRef(null)
  useLayoutEffect(() => {
    if (atRest && ref.current && ref.current.offsetWidth) size.current = { minWidth: ref.current.offsetWidth, minHeight: ref.current.offsetHeight }
  })
  return atRest ? null : size.current
}

// ---- Spinner, then check ----
// state: 'idle' (its words) | 'busy' (a ring; the busy word for screen readers, or beside the ring with showBusyLabel)
//        | 'done' (a check draws itself beside doneLabel). why: a gray key that says why (press.js installWhy).
export const PressButton = forwardRef(function PressButton (
  { state = 'idle', busyLabel, doneLabel, showBusyLabel = false, why = '', className = '', style, children, disabled, onClick, type = 'button', ...rest }, outer) {
  const [own, setRef] = useMerged(outer)
  const idle = state === 'idle'
  const held = useRestSize(own, idle)
  const gray = idle && !!why
  useEffect(() => { if (state === 'done' && doneLabel) say(word(doneLabel)) }, [state, doneLabel])

  return (
    <button ref={setRef} type={type} {...rest}
            className={className}
            style={held ? { ...style, ...held } : style}
            disabled={idle ? (!gray && disabled) : true}
            aria-disabled={gray ? 'true' : undefined}
            data-why={gray ? why : undefined}
            data-rb={idle ? undefined : state}
            aria-busy={state === 'busy' ? 'true' : undefined}
            onClick={gray || !idle ? undefined : onClick}>
      {state === 'busy' ? (
        <>
          <span className="rb-sp" aria-hidden="true" />
          {showBusyLabel ? <span className="rb-gap">{word(busyLabel)}</span> : <span className="rb-sr">{word(busyLabel)}</span>}
        </>
      ) : state === 'done' ? (
        <><Check /><span>{word(doneLabel)}</span></>
      ) : children}
    </button>
  )
})

// ---- Which programs hold a plugin right now (App.jsx pluginHolders) ----
// Asked when its hold key appears, when the mouse or the keyboard comes to the key (at most every 1.5 s: a full scan of
// the running programs is ~150 ms) and, forced, after a refusal. [] while not active.
export function useHolders (id, active, onHolders) {
  const [hosts, setHosts] = useState([])
  const last = useRef(0)
  const check = useCallback((force) => {
    if (!active || !onHolders || !id) return
    const now = Date.now()
    if (force !== true && now - last.current < 1500) return
    last.current = now
    onHolders(id).then(h => setHosts(Array.isArray(h) ? h : []), () => {})
  }, [id, active, onHolders])
  useEffect(() => { if (active) check(true); else setHosts([]) }, [active, check])
  return [hosts, check]
}

// ---- Hold to confirm ----
// For what one click must not do: uninstall. Hold `ms` (1.2 s): a red fill grows at an even speed and the TIMER decides,
// never the animation. Let go early: the fill runs back and nothing happens. Mouse, touch and a held Space / Enter.
// onConfirm() -> { ok, error }: busy while it runs, then the check (ok) or back with a shake and the error (refused).
// onLine(text, tone) tells the parent what the line under the key should say.
export function HoldButton ({ label, busyLabel, doneLabel, keepLabel, earlyLabel, restLine = '', why = '', onConfirm, onLine, onPeek,
                              ms = 1200, className = '', small = false }) {
  const ref = useRef(null)
  const [phase, setPhase] = useState('idle')        // idle | holding | busy | done
  const [back, setBack] = useState(false)           // the fill is running back
  const timer = useRef(0)
  const started = useRef(0)
  const atRest = phase === 'idle' || phase === 'holding'
  const held = useRestSize(ref, atRest)
  const gray = atRest && !!why

  useEffect(() => () => clearTimeout(timer.current), [])
  useEffect(() => { if (phase === 'done' && doneLabel) say(word(doneLabel)) }, [phase, doneLabel])

  const start = () => {
    if (gray || phase !== 'idle') return
    started.current = performance.now()
    setBack(false)
    setPhase('holding')
    onLine?.(keepLabel, '')
    timer.current = setTimeout(finish, ms)
  }
  const stop = () => {
    if (phase !== 'holding') return
    clearTimeout(timer.current)
    setPhase('idle')
    setBack(true)
    onLine?.(performance.now() - started.current > 60 ? earlyLabel : restLine, '')
  }
  async function finish () {
    setPhase('busy')
    onLine?.('', '')
    let r
    try { r = await onConfirm?.() } catch (e) { r = { ok: false, error: e?.message || String(e) } }
    if (r && r.ok) { setPhase('done'); return }
    setPhase('idle')
    setBack(true)
    onLine?.(r?.error || '', 'bad')
    requestAnimationFrame(() => shake(ref.current))
  }

  return (
    <button ref={ref} type="button"
            className={`btn rb-hold ${small ? 'btn-sm' : ''} ${phase === 'holding' ? 'ing' : ''} ${back ? 'rel' : ''} ${className}`}
            style={{ '--p': phase === 'holding' ? 1 : 0, '--hold': ms + 'ms', ...(held || {}) }}
            disabled={phase === 'busy' || phase === 'done'}
            aria-disabled={gray ? 'true' : undefined}
            data-why={gray ? why : undefined}
            data-rb={atRest ? undefined : phase}
            aria-busy={phase === 'busy' ? 'true' : undefined}
            onPointerDown={(e) => { if (e.button !== 0) return; try { e.currentTarget.setPointerCapture(e.pointerId) } catch {} ; start() }}
            onPointerUp={stop} onPointerCancel={stop} onLostPointerCapture={stop}
            onContextMenu={(e) => e.preventDefault()}
            onPointerEnter={onPeek} onFocus={onPeek}
            onKeyDown={(e) => { if (e.key === ' ' || e.key === 'Enter') { e.preventDefault(); if (!e.repeat) start() } }}
            onKeyUp={(e) => { if (e.key === ' ' || e.key === 'Enter') stop() }}>
      {phase === 'busy' ? (
        <><span className="rb-sp" aria-hidden="true" /><span className="rb-gap">{word(busyLabel)}</span></>
      ) : phase === 'done' ? (
        <><Check /><span>{word(doneLabel)}</span></>
      ) : <span className="rb-hold-lb">{label}</span>}
    </button>
  )
}
