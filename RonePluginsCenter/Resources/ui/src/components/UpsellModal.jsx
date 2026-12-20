import React, { useEffect, useRef, useState } from 'react'
import { motion } from 'framer-motion'
import { usd } from '../catalog'
import { Screws, CloseKey } from './AnnouncementModal'

// "One more for $19" (2026-10-13): after a purchase, once the bought plugin is installed, the Center shows the one
// plugin picked for it, on the same RONE faceplate as the announcements (20.12.2026) - its tutorial Short on the left, MUTED until the speaker is tapped (Liran: our Shorts, never
// the Instagram reels, and no sound by itself) - with the personal price and its clock. The button opens the signed
// roneaudio.com/owner link, where checkout applies the price. App.jsx decides when (once per offer).

const SITE = 'https://roneaudio.com'

function left (endsAt) {
  const ms = Date.parse(endsAt) - Date.now()
  if (!(ms > 0)) return '00:00:00'
  const pad = (n) => String(n).padStart(2, '0')
  return pad(Math.floor(ms / 3600000)) + ':' + pad(Math.floor(ms % 3600000 / 60000)) + ':' + pad(Math.floor(ms % 60000 / 1000))
}

export default function UpsellModal ({ t, offer, plugin, accent, reduced, onBuy, onClose }) {
  const video = useRef(null)
  const [muted, setMuted] = useState(true)
  const [clock, setClock] = useState(left(offer.endsAt))
  const [videoOk, setVideoOk] = useState(!!offer.video)

  useEffect(() => {
    const id = setInterval(() => setClock(left(offer.endsAt)), 1000)
    const onKey = (e) => { if (e.key === 'Escape') onClose() }
    window.addEventListener('keydown', onKey)
    return () => { clearInterval(id); window.removeEventListener('keydown', onKey) }
  }, [offer.endsAt, onClose])

  const toggleSound = () => {
    const v = video.current
    if (!v) return
    v.muted = !v.muted
    if (!v.muted) { try { v.currentTime = 0 } catch {} }   // they chose to watch: from the start, with sound
    v.play?.()?.catch?.(() => {})
    setMuted(v.muted)
  }

  return (
    <motion.div
      className="fixed inset-0 z-50 flex items-center justify-center bg-black/70"
      role="dialog" aria-modal="true" aria-label={offer.name}
      onClick={(e) => { if (e.target === e.currentTarget) onClose() }}
      initial={{ opacity: 0 }} animate={{ opacity: 1 }} exit={{ opacity: 0 }} transition={{ duration: 0.25 }}
    >
      <motion.div
        className="fp-panel w-[720px] max-w-[94vw] min-h-[440px]"
        style={{ '--led': accent }}
        initial={{ opacity: 0, y: 14 }} animate={{ opacity: 1, y: 0 }}
        exit={{ opacity: 0, y: 10 }} transition={{ duration: 0.3, ease: 'easeOut' }}
      >
        <Screws />

        {/* The bay: the Short (9:16), or the unit when the plugin has none yet */}
        <div className="fp-bay w-[224px] my-6 ml-6">
          {videoOk ? (
            <>
              <video ref={video} src={SITE + offer.video} poster={offer.poster ? SITE + offer.poster : undefined}
                     muted playsInline loop autoPlay={!reduced} preload="metadata" onError={() => setVideoOk(false)}
                     aria-label={offer.name + ' tutorial short'} className="absolute inset-0 w-full h-full object-cover" />
              <button onClick={toggleSound} className="key key-d key-sm absolute left-3 bottom-3">
                <svg width="13" height="13" viewBox="0 0 16 16" aria-hidden="true">
                  <path d="M2 6h3l4-3v10L5 10H2z" fill="currentColor" />
                  <path d={muted ? 'M11 6l4 4M15 6l-4 4' : 'M11 5.5a3.5 3.5 0 0 1 0 5M13 3.5a6 6 0 0 1 0 9'}
                        stroke="currentColor" strokeWidth="1.4" fill="none" strokeLinecap="round" />
                </svg>
                {muted ? t('up.tapSound') : t('up.soundOn')}
              </button>
            </>
          ) : plugin?.unitUrl ? (
            <>
              <div className="fp-floor top-[64%] w-[170px] h-4" />
              <img src={plugin.unitUrl} alt="" draggable={false}
                   className="absolute inset-x-0 mx-auto top-[36px] h-[58%] w-auto max-w-[88%] object-contain"
                   style={{ filter: 'drop-shadow(0 16px 20px rgba(0,0,0,0.6))' }} />
              <div className="fp-engr absolute inset-x-0 bottom-[11px] text-center">Hardware Series</div>
            </>
          ) : null}
        </div>

        <div className="flex-1 min-w-0 flex flex-col pl-8 pr-[34px] pt-[30px] pb-6">
          <div className="fp-plate self-start mr-12">
            <span className="fp-led" />
            {offer.kind === 'first' && !offer.becauseName ? t('hero.first') : t('hero.because', { name: offer.becauseName || '' })}
          </div>
          <h2 className="mt-[22px] font-display text-[34px] leading-[1.08] font-extrabold tracking-tight text-white">{offer.name}</h2>
          {offer.line && <p className="mt-2.5 text-[14.5px] leading-[1.6] text-[#A3A9B2]">{offer.line}.</p>}

          <div className="mt-5 flex items-stretch gap-3.5">
            <div className="flex items-baseline gap-2.5 pr-4 border-r border-[#23262C] num">
              <b className="font-display text-[34px] leading-none font-extrabold text-white">{usd(offer.price)}</b>
              <s className="text-[15px] text-[#6A6F78]">{usd(offer.regular)}</s>
            </div>
            <div className="flex flex-col justify-center gap-1.5">
              <div className="fp-engr !text-[9px] !tracking-[.2em] !text-[#6E737C]">{t('up.ends', { time: '' })}</div>
              <div className="fp-readout self-start">{clock}</div>
            </div>
          </div>

          <div className="flex-1 min-h-[16px]" />

          <div className="flex items-center gap-3">
            <button onClick={onBuy} autoFocus className="key key-w">{t('hero.getIt', { price: usd(offer.price) })}</button>
            <button onClick={onClose} className="key key-d">{t('up.later')}</button>
          </div>
          <p className="mt-3 mb-0 text-[11.5px] text-[#737882] leading-relaxed">{t('up.note')} {t('card.vatNote')}</p>
        </div>

        <CloseKey onClose={onClose} label="Close" />
      </motion.div>
    </motion.div>
  )
}
