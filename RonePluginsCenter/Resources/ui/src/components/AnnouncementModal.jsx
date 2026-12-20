import React, { useEffect, useState } from 'react'
import { motion } from 'framer-motion'

// One of the website's popups (roneaudio.com/api/v1/popup), shown in the Center as a RONE faceplate
// (20.12.2026, Liran: the old one "looks AI slop", the keys must be ours): graphite panel with four screws,
// the plugin's Hardware Series unit in a recessed bay in neutral light, an engraved plate whose LED is the
// ONLY place the plugin's colour shows, the name in white, price and formats in one engraved strip, and the
// site's keys - white "Install now" / "Update now" (or the site's own words when it has to open the site),
// graphite "Later". The look is in index.css (.fp-*, .key*). App.jsx decides which popup, when, and what
// the key does.

const SITE = 'https://roneaudio.com/'

// "Free · no card needed" -> ["Free", "No card needed"]: one engraved cell each
export function stripCells(line) {
  return String(line || '').split(/\s+·\s+/).map((s) => s.trim()).filter(Boolean)
    .map((s) => s.charAt(0).toUpperCase() + s.slice(1))
}

export function Screws() {
  return (
    <>
      <span className="fp-screw" style={{ top: 9, left: 9 }} />
      <span className="fp-screw" style={{ top: 9, right: 9 }} />
      <span className="fp-screw" style={{ bottom: 9, left: 9 }} />
      <span className="fp-screw" style={{ bottom: 9, right: 9 }} />
    </>
  )
}

export function CloseKey({ onClose, label }) {
  return (
    <button onClick={onClose} aria-label={label} className="key key-d key-x absolute right-5 top-5">
      <svg width="12" height="12" viewBox="0 0 12 12" aria-hidden="true">
        <path d="M2 2l8 8M10 2l-8 8" stroke="currentColor" strokeWidth="1.8" strokeLinecap="round" />
      </svg>
    </button>
  )
}

export default function AnnouncementModal({ t, item, onPrimary, onClose }) {
  const { popup, plugin, primary, priceLine } = item
  const led = /^#[0-9a-f]{6}$/i.test(popup.accent || '') ? popup.accent : '#E8EAED'
  const image = popup.image
    ? (/^https:\/\//.test(popup.image) ? popup.image : SITE + String(popup.image).replace(/^\/+/, ''))
    : null
  const [imageOk, setImageOk] = useState(!!image)
  const cells = stripCells(priceLine)
  const formats = (plugin?.formats || []).map((f) => String(f).toUpperCase()).join(' · ')

  useEffect(() => {
    const onKey = (e) => { if (e.key === 'Escape') onClose() }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [onClose])

  return (
    <motion.div
      className="fixed inset-0 z-50 flex items-center justify-center bg-black/70"
      role="dialog" aria-modal="true" aria-label={popup.title}
      onClick={(e) => { if (e.target === e.currentTarget) onClose() }}
      initial={{ opacity: 0 }} animate={{ opacity: 1 }} exit={{ opacity: 0 }} transition={{ duration: 0.25 }}
    >
      <motion.div
        className="fp-panel w-[720px] max-w-[94vw] min-h-[400px]"
        style={{ '--led': led }}
        initial={{ opacity: 0, y: 14 }} animate={{ opacity: 1, y: 0 }}
        exit={{ opacity: 0, y: 10 }} transition={{ duration: 0.3, ease: 'easeOut' }}
      >
        <Screws />

        {/* The bay: the unit on its floor, in neutral light */}
        <div className="fp-bay w-[236px] my-6 ml-6">
          <div className="fp-floor bottom-[34px] w-[150px] h-[18px]" />
          {imageOk ? (
            <img
              src={image} alt="" draggable={false} onError={() => setImageOk(false)}
              className="absolute inset-x-0 mx-auto top-4 bottom-[42px] h-[calc(100%-58px)] max-w-[88%] object-contain select-none"
              style={{ filter: 'drop-shadow(0 16px 20px rgba(0,0,0,0.6))' }}
            />
          ) : plugin?.logoUrl ? (
            <img src={plugin.logoUrl} alt="" className="absolute inset-0 m-auto w-24 h-24 rounded-2xl"
                 onError={(e) => { e.currentTarget.style.display = 'none' }} />
          ) : null}
          <div className="fp-engr absolute inset-x-0 bottom-[11px] text-center">Hardware Series</div>
        </div>

        {/* Words and the one action */}
        <div className="flex-1 min-w-0 flex flex-col pl-8 pr-[34px] pt-[30px] pb-[26px]">
          <div className="fp-plate self-start mr-12">
            <span className="fp-led" />{popup.eyebrow || 'New'}
          </div>

          <h2 className="mt-[22px] font-display text-[34px] leading-[1.08] font-extrabold tracking-tight text-white">
            {popup.title}
          </h2>
          {popup.body && (
            <p className="mt-2.5 text-[14.5px] leading-[1.6] text-[#A3A9B2] max-w-[40ch]">{popup.body}</p>
          )}

          {(cells.length > 0 || formats) && (
            <div className="fp-strip mt-5">
              {cells.map((c) => <span key={c}>{c}</span>)}
              {formats && <span className="fp-fmt">{formats}</span>}
            </div>
          )}

          <div className="flex-1 min-h-[20px]" />

          <div className="flex items-center gap-3">
            <button onClick={onPrimary} autoFocus className="key key-w">{primary.label}</button>
            <button onClick={onClose} className="key key-d">{t ? t('ann.later') : 'Later'}</button>
          </div>
        </div>

        <CloseKey onClose={onClose} label={t ? t('ann.close') : 'Close'} />
      </motion.div>
    </motion.div>
  )
}
