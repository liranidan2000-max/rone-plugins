// ============================================================================
// The Center's half of the one button language of RONE PLUGINS (design reels, step 4, 9.12.2026).
// The rules, the clocks and the words are written once in
// WEBSITE RONE AUDIO/קידום/brand-kit/DESIGN.md, "Buttons and behaviour"; the site's half is
// WEBSITE RONE AUDIO/assets/buttons.js. Same numbers here, so a producer meets the same answer
// to a press on roneaudio.com and in the Center.
//
//   shake(el)          one short shake: a wrong password, a refused key, a field left empty
//   say(text)          one polite voice for screen readers ("Signed in", "Uninstalled")
//   installWhy()       a gray key that says why: aria-disabled="true" data-why="reason" on any button,
//                      its reason shows on hover or focus, a click shows it bright with a shake.
//                      Called once from main.jsx.
//   growTo(update, …)  a card grows into the plugin's page (a same-document view transition)
//
// The look is in index.css (rb-*). Reduced motion (Settings or the system): no shake, no grow,
// the words still change.
// ============================================================================
import { flushSync } from 'react-dom'

const calm = () => {
  if (document.documentElement.classList.contains('rm')) return true
  try { return matchMedia('(prefers-reduced-motion: reduce)').matches } catch { return false }
}

export function shake (el) {
  if (!el || calm()) return
  el.classList.remove('rb-shake')
  void el.offsetWidth
  el.classList.add('rb-shake')
  clearTimeout(el._rbS)
  el._rbS = setTimeout(() => el.classList.remove('rb-shake'), 500)
}

let live = null
export function say (text) {
  if (!document.body || !text) return
  if (!live) {
    live = document.createElement('div')
    live.className = 'rb-sr'
    live.setAttribute('aria-live', 'polite')
    document.body.appendChild(live)
  }
  live.textContent = ''
  setTimeout(() => { live.textContent = text }, 40)
}

// ---- a gray key that says why -----------------------------------------------------------------------------
let tip = null, tipFor = null, tipT = 0
function tipEl () {
  if (tip) return tip
  tip = document.createElement('div')
  tip.className = 'rb-tip'
  tip.id = 'rb-tip'
  tip.setAttribute('role', 'tooltip')
  tip.innerHTML = '<span></span>'
  document.body.appendChild(tip)
  return tip
}
function grayOf (t) {
  const el = t && t.closest && t.closest('[data-why]')
  return el && el.getAttribute('aria-disabled') === 'true' && el.getAttribute('data-why') ? el : null
}
function showWhy (el, hot) {
  const reason = el.getAttribute('data-why')
  if (!reason) return
  const t = tipEl(), inner = t.firstChild
  inner.textContent = reason
  tipFor = el
  el.setAttribute('aria-describedby', 'rb-tip')
  // Settings > text size zooms the root: positions are in zoomed pixels (FloatingMenu does the same)
  const zoom = parseFloat(getComputedStyle(document.documentElement).zoom) || 1
  const r = el.getBoundingClientRect()
  const left = r.left / zoom, top = r.top / zoom, w = r.width / zoom, bottom = r.bottom / zoom
  const vw = innerWidth / zoom
  const tw = t.offsetWidth, th = t.offsetHeight
  const x = Math.max(12, Math.min(vw - tw - 12, left + w / 2 - tw / 2))
  const up = top > th + 18
  t.setAttribute('data-at', up ? 'up' : 'down')
  t.style.left = x.toFixed(0) + 'px'
  t.style.top = (up ? top - th - 10 : bottom + 10).toFixed(0) + 'px'
  t.style.setProperty('--ax', Math.max(14, Math.min(tw - 14, left + w / 2 - x)).toFixed(0) + 'px')
  t.classList.add('on')
  clearTimeout(tipT)
  if (hot) {
    t.classList.add('hot')
    shake(inner)
    tipT = setTimeout(() => t.classList.remove('hot'), 700)
  }
}
export function hideWhy () {
  if (!tip) return
  tip.classList.remove('on', 'hot')
  if (tipFor) tipFor.removeAttribute('aria-describedby')
  tipFor = null
}

let installed = false
export function installWhy () {
  if (installed || typeof document === 'undefined') return
  installed = true
  // capture phase: a gray key's click never reaches React's own handler (React listens on the root)
  document.addEventListener('click', (e) => {
    const el = grayOf(e.target)
    if (!el) return
    e.preventDefault()
    e.stopImmediatePropagation()
    showWhy(el, true)
  }, true)
  document.addEventListener('keydown', (e) => {
    if (e.key === 'Escape') { hideWhy(); return }
    if (e.key !== 'Enter' && e.key !== ' ') return
    const el = grayOf(e.target)
    if (!el || e.target !== el) return
    e.preventDefault()
    e.stopImmediatePropagation()
    showWhy(el, true)
  }, true)
  // a gray hold key must not start its hold either
  document.addEventListener('pointerdown', (e) => { if (grayOf(e.target)) e.stopImmediatePropagation() }, true)
  document.addEventListener('pointerover', (e) => {
    const el = grayOf(e.target)
    if (el && el !== tipFor) showWhy(el, false)
    else if (!el && tipFor && !(e.target.closest && e.target.closest('.rb-tip'))) hideWhy()
  })
  document.addEventListener('focusin', (e) => { const el = grayOf(e.target); if (el) showWhy(el, false); else hideWhy() })
  document.addEventListener('focusout', (e) => { if (e.target === tipFor) hideWhy() })
  addEventListener('scroll', hideWhy, { passive: true, capture: true })
  addEventListener('resize', hideWhy)
}

// ---- a card grows into the plugin's page --------------------------------------------------------------------
// The card's unit picture (or its logo) and the page's unit share one view-transition name for the length of the
// change: the browser grows the one into the other; everything else crossfades. Back from the page, the unit goes
// back into its card. No view transitions (an old WebKit on the Mac), reduced motion, or a card that is not on
// screen: the page just changes.
const VT = 'rb-unit'
function clearNames () {
  document.querySelectorAll('[data-rb-vt]').forEach(n => { n.style.viewTransitionName = ''; n.removeAttribute('data-rb-vt') })
}
function nameIt (el) {
  if (!el) return false
  const r = el.getBoundingClientRect()
  if (!r.width || r.bottom < 0 || r.top > innerHeight) return false
  el.style.viewTransitionName = VT
  el.setAttribute('data-rb-vt', '')
  return true
}
const cardPic = (id) => {
  const card = document.querySelector(`[data-card="${CSS.escape(id)}"]`)
  return card && (card.querySelector('.card-unit') || card.querySelector('.card-icon'))
}
const pagePic = () => document.querySelector('[data-unit-frame]')

// toPage: true = card -> page, false = page -> card. update() changes the React state; after() runs once the new
// view is in the page (the scroll back to the top), so the new picture is measured where it will be.
export function growTo (update, id, toPage, after) {
  const plain = () => { update(); after?.() }
  // a hidden window (the Center minimised or behind the tray) cannot animate: the browser would skip it and reject
  // the transition's promise, which printed an uncaught error (design audit 9.12.2026) - just change the page
  if (!document.startViewTransition || calm() || !id || document.visibilityState !== 'visible') { plain(); return }
  clearNames()
  const from = toPage ? cardPic(id) : pagePic()
  if (!nameIt(from)) { plain(); return }
  let vt
  try {
    vt = document.startViewTransition(() => {
      clearNames()
      flushSync(update)
      after?.()
      nameIt(toPage ? pagePic() : cardPic(id))
    })
  } catch { clearNames(); plain(); return }
  vt.ready.catch(() => {})            // skipped (hidden in the meantime, another transition): the page has changed anyway
  vt.finished.finally(clearNames)
}
