import React, { useEffect, useLayoutEffect, useMemo, useRef, useState } from 'react'
import GiftClock from './GiftClock'
import { Icon } from './ui'
import { openExternal } from '../bridge'
import { openVideo, youtubeId } from '../video'
import { shortName, usd } from '../catalog'
import { Bay, Screws } from './Plate'
import { buildSlides, clockOf, durationOf, hideSlide, readHidden } from '../heroSlides'

// The banner: the Center's own slides (heroSlides.js) and the console's (roneaudio.com/admin#banners) - launch films,
// the plugin working in a short clip, deals with a clock, tips in video, the rack this person owns. Liran 22.11.2026:
// "ads that do not bother, a level up"; 21.12.2026: the Hardware look (one panel with four screws, the film or the
// unit's bay on the right, an LED per slide in a column on the edge). Low since 21.12.2026 (Liran: "the banner cannot take
// half the place, leave room for the plugins"): one line for the name with its short tag beside it, no plate above it.
// The slides move on by themselves; the mouse on the banner holds them. No time bar: the brand book does not allow one. A video is muted, loads only when its slide is up and stops when the
// window is away; "Hide for 14 days" on every ad; reduced motion = still pictures and no rotation.

const EVENTS = 'https://roneaudio.com/api/v1/banner'
const seen = new Set()   // a console banner counts one view per Center session
function sendEvent (id, type) {
  try {
    // A "simple" request (text/plain, no-cors): no preflight from the WebView, nothing to read back.
    fetch(EVENTS, { method: 'POST', mode: 'no-cors', keepalive: true, headers: { 'Content-Type': 'text/plain' }, body: JSON.stringify({ id, type }) }).catch(() => {})
  } catch {}
}

function Clock ({ t, slide, tight, bare }) {
  const [now, setNow] = useState(Date.now())
  useEffect(() => { const id = setInterval(() => setNow(Date.now()), 1000); return () => clearInterval(id) }, [])
  const c = clockOf(slide, now)
  if (!c) return null
  const labels = [t('hero.days'), t('hero.hrs'), t('hero.min'), t('hero.sec')]
  return (
    <div className="flex items-center gap-2" aria-label={c.before ? t('hero.opensIn') : t('hero.endsIn')}>
      {!bare && <span className="lbl">{c.before ? t('hero.opensIn') : t('hero.endsIn')}</span>}
      {/* No room for four windows: all of it in one ("13d 10h 58m 52s") */}
      {tight ? <span className="readout" style={{ fontSize: 13, padding: '6px 8px' }}>{c.parts.map((v, k) => (k === 0 && v === 0 ? '' : v + labels[k].charAt(0))).filter(Boolean).join(' ')}</span> : c.parts.map((v, k) => (k === 0 && v === 0 ? null : (   // no "00 days" on the last day
        <span key={k} className="readout" style={{ fontSize: 13.5, padding: '6px 8px' }}>
          {String(v).padStart(2, '0')}<span className="ml-1.5 text-[11px] font-medium text-rone-text-faint">{labels[k]}</span>
        </span>
      )))}
    </div>
  )
}

/** The slide's moving picture: a muted loop that plays only while it is the slide on screen and the window is here.
 *  With onDone it plays once, to its last frame, and says so (a film is as long as it is: 7.5 to 8 s). */
function Clip ({ src, poster, playing, onFail, onShape, onDone, className }) {
  const ref = useRef(null)
  useEffect(() => {
    const v = ref.current
    if (!v) return
    if (playing) { const p = v.play(); if (p && p.catch) p.catch(() => {}) } else v.pause()
  }, [playing, src])
  return <video ref={ref} className={className} src={src} poster={poster || undefined} muted loop={!onDone} playsInline preload="metadata"
                disablePictureInPicture onError={onFail} onEnded={onDone} aria-hidden="true"
                onLoadedMetadata={(e) => { const v = e.currentTarget; if (v.videoWidth && v.videoHeight) onShape?.(v.videoWidth / v.videoHeight) }} />
}

/** The first sentence of a long text: a plugin's catalog description says what it is there. (No lookbehind: old Macs.) */
const lead = (b) => { const i = b.search(/[.!?](\s|$)/); return i > 24 && i < b.length - 2 ? b.slice(0, i + 1) : b }

export default function Hero ({ gift, onGift, t, plugins, app, access, account, license, personal, optinAsk, onBuy, tips, reduced, onInstall, onDetail, onAccount, onTryAll,
                                banners, ups, onUpdateAll, onNavigate, onManual, onOptin, optinOn }) {
  const [hidden, setHidden] = useState(() => readHidden())
  const slides = useMemo(() => buildSlides({ gift,
    t, plugins, app, access, account, license, personal, optinAsk, tips, banners, hidden, ups, hasTrial: !!onTryAll, optinOn,
  }), [gift, t, plugins, app, access, account, license, personal, optinAsk, tips, banners, hidden, ups, onTryAll, optinOn])

  const [i, setI] = useState(0)
  const [hover, setHover] = useState(false)
  const [away, setAway] = useState(() => typeof document !== 'undefined' && document.hidden)
  const [broken, setBroken] = useState({})
  const [shape, setShape] = useState({})   // video url -> its width / height, so the screen is the clip's own shape
  useEffect(() => { if (i >= slides.length) setI(0) }, [slides.length])

  // The words always fit the banner (Liran 22.11.2026: a two-line title was squeezed under the body and the
  // body cut mid-word). After every layout the copy is measured; while something does not fit - the column runs
  // past the banner, or the title or the body is clamped - it steps down: 30 px title with the whole
  // text, 30 with its first sentence, 27, 24 (smaller body and padding), 21 with small lines, 21 with no body.
  // A new slide, a resize or the fonts arriving start again from the top.
  const sectionRef = useRef(null)
  const copyRef = useRef(null)
  const [tick, setTick] = useState(0)
  const [bw, setBw] = useState(0)   // the banner's width
  const [bh, setBh] = useState(212)   // and its height (.hero in index.css: lower in a short window)
  const hasSlides = slides.length > 0
  useLayoutEffect(() => {
    const el = sectionRef.current
    if (!el) return
    let w = 0
    let h = 0
    let ro = null
    // Measured at once, before the first paint: a window behind another one gets no ResizeObserver call until it shows.
    const measure = () => {
      const nw = Math.round(el.clientWidth)
      const nh = Math.round(el.clientHeight)
      if (nw && (nw !== w || nh !== h)) { w = nw; h = nh; setBw(nw); setBh(nh); setTick(x => x + 1) }
    }
    measure()
    if (typeof ResizeObserver !== 'undefined') { ro = new ResizeObserver(measure); ro.observe(el) }
    window.addEventListener('resize', measure)
    let live = true
    // `ready` can answer before the first word asked for its font, so every batch that arrives measures again.
    const again = () => { if (live) setTick(x => x + 1) }
    try { document.fonts?.ready?.then(again); document.fonts?.addEventListener?.('loadingdone', again) } catch {}
    return () => { live = false; ro?.disconnect(); window.removeEventListener('resize', measure); try { document.fonts?.removeEventListener?.('loadingdone', again) } catch {} }
  }, [hasSlides])
  const [fit, setFit] = useState({ k: '', n: 0 })

  // A window that was away for a long time (overnight, minimised, behind the DAW) can come back with the unit
  // never painted again (22.11.2026, RONE Listen): after a minute away the pictures are mounted afresh and a
  // picture that failed meanwhile gets another try. While away, videos stop and the slide holds.
  const [wake, setWake] = useState(0)
  useEffect(() => {
    let since = document.hidden ? Date.now() : 0
    const leave = () => { if (!since) since = Date.now(); setAway(true) }
    const back = () => {
      if (since && Date.now() - since > 60000) { setWake(w => w + 1); setBroken({}) }
      since = 0
      setAway(false)
    }
    const onVisibility = () => (document.hidden ? leave() : back())
    document.addEventListener('visibilitychange', onVisibility)
    window.addEventListener('blur', leave)
    window.addEventListener('focus', back)
    return () => {
      document.removeEventListener('visibilitychange', onVisibility)
      window.removeEventListener('blur', leave)
      window.removeEventListener('focus', back)
    }
  }, [])

  const s = slides.length ? slides[Math.min(i, slides.length - 1)] : null
  useEffect(() => { if (s?.server && !seen.has(s.bannerId)) { seen.add(s.bannerId); sendEvent(s.bannerId, 'view') } }, [s?.key])
  const clipShape = s?.video ? shape[s.video] || 0 : 0
  const fitKey = `${s?.key}|${tick}|${clipShape}`
  const level = fit.k === fitKey ? fit.n : 0
  useLayoutEffect(() => {
    const el = copyRef.current
    if (!el || level >= 5) return
    // Layout boxes only (offsetTop / clientHeight): the entrance animation's transform must not count as overflow.
    const last = el.lastElementChild
    const room = el.clientHeight - (parseFloat(getComputedStyle(el).paddingBottom) || 0)
    const runsOver = last && last.offsetTop + last.offsetHeight > room + 1
    // A clamped line is a whole line; the font's own ascent and descent can poke a few px past a tight leading.
    const clamped = (x) => x && x.scrollHeight - x.clientHeight > (parseFloat(getComputedStyle(x).lineHeight) || 20) / 2
    if (runsOver || [...el.querySelectorAll('[data-fit]')].some(clamped)) setFit({ k: fitKey, n: level + 1 })
  })

  // The slide's time: it runs only while nobody holds the banner; after a hold at least 3 s are left. A film ends by
  // itself (Clip onDone); its clock is only there for a film that never starts or stalls.
  const nextRef = useRef(null)
  const left = useRef({ key: '', ms: 0 })
  const turning = !reduced && slides.length > 1 && !hover && !away
  useEffect(() => {
    if (!s || !turning) return
    const filming = s.kind === 'film' && s.video && !broken[s.video]
    if (filming || left.current.key !== s.key + wake) left.current = { key: s.key + wake, ms: durationOf(s) }
    const from = Date.now()
    const id = setTimeout(() => { left.current.key = ''; nextRef.current?.() }, left.current.ms)
    return () => { clearTimeout(id); left.current.ms = Math.max(3000, left.current.ms - (Date.now() - from)) }
  }, [s?.key, wake, turning, slides.length, broken])

  if (!s) return null
  const go = (n) => setI(((n % slides.length) + slides.length) % slides.length)
  const rotate = turning
  // The mouse holds the slide, the film goes on; a window that is away holds both.
  const playing = !reduced && !away
  nextRef.current = rotate ? () => go(i + 1) : null

  const run = (a) => {
    if (!a || !a.act) return
    if (a.server && s.server) sendEvent(s.bannerId, 'click')
    const x = a.act
    const plugin = x.id ? plugins.find(p => p.id === x.id) : null
    if (x.type === 'install') onInstall?.(x.id)
    else if (x.type === 'detail') onDetail?.(x.id)
    else if (x.type === 'buy') { if (plugin) onBuy?.(plugin, x.src || 'banner') }
    else if (x.type === 'url') { if (youtubeId(x.url)) openVideo(x.url, plugin ? t('detail.video') + ' · RONE ' + shortName(plugin) : ''); else openExternal(x.url) }
    else if (x.type === 'manual') { if (plugin) onManual?.(plugin) }
    else if (x.type === 'optin') onOptin?.(true)
    else if (x.type === 'optinAnswer') optinAsk?.(x.yes)
    else if (x.type === 'gift') onGift?.()
    else if (x.type === 'trial') onTryAll?.()
    else if (x.type === 'updates') onNavigate?.('updates')
    else if (x.type === 'updateAll') onUpdateAll?.()
    else if (x.type === 'account') onAccount?.()
  }
  const hide = () => {
    if (s.server) sendEvent(s.bannerId, 'hide')
    setHidden(hideSlide(s.key))
  }

  const video = s.video && !broken[s.video] ? s.video : null
  const unit = s.unit && !broken[s.unit] ? s.unit : null
  const fail = (u) => () => setBroken(b => ({ ...b, [u]: true }))
  const film = s.kind === 'film' && video
  const screen = (s.kind === 'action' || s.kind === 'tip') && video
  // A narrow banner (the smallest Center window, 22.11.2026): the price row and the clock did not fit next to a wide
  // picture and the buttons fell under the banner. There the bay is smaller and the units are 3.
  const narrow = bw > 0 && bw < 860
  const many = slides.length > 1
  const bayW = narrow ? (s.kind === 'deal' ? '36%' : '40%') : '44%'
  // The clip's screen: as tall as the banner leaves, as wide as the clip's own shape; the words stop before it.
  const screenW = screen ? Math.min(Math.round((bh - 34) * (shape[video] || 1.65)), Math.round((bw || 1120) * 0.46)) : 0
  const copyW = screen ? `calc(100% - ${screenW + 58}px)` : film ? '56%' : `calc(100% - ${bayW} - 44px)`
  const product = plugins.find(p => p.id === s.product) || null
  const inBay = !film && !screen
  // A deal, and a slide about no plugin in particular (the deals list, the pass), show a row of units.
  const row = s.kind === 'deal' || (s.kind === 'unit' && !s.unit && !product)
  const shelf = row ? plugins.filter(p => !p.free && p.kind !== 'app' && p.unitUrl && !broken[p.unitUrl]) : []
  const size = Math.min(shelf.length, narrow ? 3 : 5)
  // Two such slides in one banner show different units.
  const at = slides.slice(0, i).filter(x => x.kind === 'deal' || (x.kind === 'unit' && !x.unit && !x.product)).length * size
  const fan = Array.from({ length: size }, (_, k) => shelf[(at + k) % shelf.length])
  const own = /^RONE\s+\S/.test(s.title || '')   // "RONE Stutter": one line, the brand quieter than the plugin's name
  const title = own ? s.title.replace(/^RONE\s+/, '') : s.title
  const tag = title && s.tag ? s.eyebrow : ''   // "New drop": beside the name, as on the plugin's own card
  const k0 = s.key + '|' + wake
  const move = !reduced

  return (
    <section ref={sectionRef} className={`hero panel overflow-hidden flex-shrink-0 ${many ? 'many' : ''}`} style={{ '--l': s.color }} aria-roledescription="carousel"
             onMouseEnter={() => setHover(true)} onMouseLeave={() => setHover(false)}>
      {film && (
        <div key={k0} className={`hero-film ${move ? 'fx-power' : ''}`} aria-hidden="true">
          <Clip src={video} poster={s.poster} playing={playing} onFail={fail(video)} onDone={rotate ? () => nextRef.current?.() : undefined} />
        </div>
      )}
      {/* The words over a bright film were hard to read (22.11.2026): the panel itself fades in under the words. */}
      {film && <div className={`hero-scrim ${bw > 0 && bw < 1040 ? 'wide' : ''}`} aria-hidden="true" />}
      {screen && (
        <div key={k0} className={`hero-screen ${move ? 'fx-power' : ''}`} style={{ width: screenW }} aria-hidden="true">
          <Clip src={video} poster={s.poster} playing={playing} onFail={fail(video)}
                onShape={(r) => setShape(m => (Math.abs((m[video] || 0) - r) < 0.01 ? m : { ...m, [video]: r }))} />
          {/* A tip already says so above its title; a clip of a plugin you do not have gets the tag. */}
          {s.kind === 'action' && <span className="tag absolute left-2 top-2">{t('hero.liveTag')}</span>}
        </div>
      )}
      {inBay && (
        <div key={k0} className={`hero-bay ${move ? 'fx-power' : ''}`} style={{ width: bayW }} aria-hidden="true">
          {!row && (s.kind === 'unit' || s.kind === 'film' || s.kind === 'action' || s.kind === 'tip') ? (
            <Bay plugin={product || { accent: s.color, kind: 'app' }} unit={unit} onUnitError={unit ? fail(unit) : undefined} wash={0.18} drift={move} sheen={false} className="absolute inset-0"
                 unitStyle={{ maxHeight: '86%' }}>
              {move && <span className="sheen hero-sweep" />}
              {s.badge && !(s.title || '').includes(s.badge) && <span className="readout absolute left-3 top-3 z-[4]">{s.badge}</span>}
            </Bay>
          ) : (
            <span className="bay absolute inset-0">
              {row && (
                <span className="hero-fan absolute inset-0" style={{ '--mw': narrow ? '44%' : '32%' }}>
                  {fan.map((p, k) => (
                    <img key={p.id} src={p.unitUrl} alt="" onError={fail(p.unitUrl)}
                         style={{ left: `${(narrow ? [2, 29, 55] : [1, 18, 34, 51, 67])[k]}%`, bottom: `${k % 2 ? 36 : 12}%`, zIndex: k % 2 ? 1 : 2 }} />
                  ))}
                </span>
              )}
              {s.rack && (
                <span className={`hero-rack ${reduced ? 'still' : ''}`}>
                  {[...s.rack, ...(reduced ? [] : s.rack)].map((u, k) => <img key={u.id + k} src={u.url} alt="" onError={(e) => { e.currentTarget.style.display = 'none' }} />)}
                </span>
              )}
              {s.kind === 'coll' && (
                <span className="hero-coll-grid" style={{ '--n': s.units.length > 12 ? 8 : 5, '--h': s.units.length > 12 ? '42px' : '64px' }}>
                  {s.units.map(u => <img key={u.id} src={u.url} alt="" className={u.lit ? 'lit' : ''} onError={(e) => { e.currentTarget.style.visibility = 'hidden' }} />)}
                </span>
              )}
              {s.kind === 'soon' && s.word && <span className="hero-word">{s.word}</span>}
            </span>
          )}
        </div>
      )}

      <div key={'copy' + s.key} ref={copyRef} style={{ maxWidth: copyW }} aria-live="polite"
           className={`relative z-[3] h-full pl-[34px] flex flex-col items-start ${level >= 3 ? 'pt-[20px] pb-[18px]' : 'pt-[26px] pb-[22px]'} ${reduced ? '' : 'hero-copy'}`}>
        {!tag && s.eyebrow && !(title && (s.kind === 'deal' ? level >= 4 : level === 4)) && <div className="shrink-0 max-w-full lbl truncate mb-1.5">{s.eyebrow}</div>}
        {title && (
          <div className="shrink-0 max-w-full flex items-center gap-3">
            <h2 className="m-0 min-w-0 ttl text-white text-balance">
              <span data-fit className={`${[s.key === 'gift' ? 'text-[46px]' : 'text-[30px]', s.key === 'gift' ? 'text-[38px]' : 'text-[30px]', 'text-[27px]', 'text-[24px]', 'text-[21px]', s.kind === 'deal' ? 'text-[17px]' : 'text-[21px]'][level]} leading-[1.1] line-clamp-2`}>
                {own && <span className="text-rone-text-dim">RONE </span>}{s.key === 'gift' ? <>{t('gift.got')} <span className="text-rone-green num">{usd(gift.amount)}</span></> : title}
              </span>
            </h2>
            {tag && <span className="tag flex-none">{tag}</span>}
          </div>
        )}
        {s.kind === 'deal'
          ? (<div className={`shrink-0 flex items-center gap-x-5 gap-y-2 flex-wrap ${level >= 3 ? 'mt-2' : 'mt-3'}`}>
               {s.price && <div className="flex items-baseline gap-2.5"><b className={`ttl ${level >= 5 ? 'text-[20px]' : 'text-[25px]'} leading-none text-white num`}>{s.price}</b>{s.was && <s className="text-[16px] font-semibold text-rone-text-dim num">{s.was}</s>}</div>}
               {s.key === 'gift' ? <p className="m-0 text-[14.5px] text-[#C4C9D0]">{t('gift.short')}</p> : <Clock t={t} slide={s} tight={level >= 2} bare={level >= 5} />}
             </div>)
          : s.body && !(title && level >= 5) && <p data-fit className={`shrink-0 m-0 max-w-[500px] text-[#C4C9D0] ${title ? `${level >= 4 ? 'mt-1.5 text-[13px] line-clamp-4' : level === 3 ? 'mt-1.5 text-[13.5px] line-clamp-3' : 'mt-2 text-[14px] line-clamp-3'} leading-[1.5]` : 'mt-1 text-[16px] font-semibold leading-[1.4] text-rone-text-primary line-clamp-3'}`}>{level >= 1 ? lead(s.body) : s.body}</p>}
        <div className={`shrink-0 mt-auto pt-3 flex items-center ${s.key === 'gift' ? 'gap-3.5' : 'gap-2.5'}`}>
          {s.key === 'gift' && <GiftClock t={t} endsAt={s.endsAt} small />}
          {s.acts.map(a => {
            if (a.done) return <span key={a.label} className="flex items-center gap-2 text-[13px] font-semibold text-rone-text-secondary"><Icon.check className="w-3.5 h-3.5" />{a.label}</span>
            return <button key={a.label} onClick={() => run(a)} className={`btn ${a.primary ? 'btn-pri' : 'btn-out'}`}>{a.label}</button>
          })}
        </div>
      </div>

      <Screws />

      {many && (
        <div className="hero-chrome">
          {slides.map((x, k) => (
            <button key={x.key} onClick={() => go(k)} aria-label={t('hero.slide', { n: k + 1 })} aria-current={k === i} className="hero-dot">
              <span className={`led ${k === i ? 'on' : ''}`} style={{ '--l': '#FFFFFF' }} />
            </button>
          ))}
        </div>
      )}
      {!s.fixed && s.key !== 'optin' && (
        <button className="hero-hide plate" onClick={hide}>{t('hero.hide')}</button>
      )}
    </section>
  )
}
