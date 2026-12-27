import React, { useEffect, useRef, useState } from 'react'
import { Icon, timeAgo } from './ui'
import { dawOf } from '../daws'
import { usd } from '../catalog'
import { giftLeft } from '../gift'

// The $20 gift while it runs: the money in green, its clock in amber. A press opens the popup again.
function GiftChip ({ t, gift, onClick }) {
  const [clock, setClock] = useState(giftLeft(gift.endsAt))
  useEffect(() => { setClock(giftLeft(gift.endsAt)); const id = setInterval(() => setClock(giftLeft(gift.endsAt)), 1000); return () => clearInterval(id) }, [gift.endsAt])
  return (
    <button onClick={onClick} title={t('gift.title')} className="fp-plate !text-white whitespace-nowrap num" style={{ height: 36, '--led': 'rgb(var(--ok))' }}>
      <span className="fp-led" /><b className="text-rone-green">{t('gift.chip', { price: usd(gift.amount) })}</b><span className="text-rone-amber w-[62px] text-left">{clock}</span>
    </button>
  )
}

function initials (name) {
  if (!name) return ''
  const parts = name.trim().split(/\s+/)
  return (parts.length === 1 ? parts[0].substring(0, 2) : parts[0][0] + parts[parts.length - 1][0]).toUpperCase()
}

export default function TopBar ({ gift, onGift, t, searchQuery, onSearchChange, onRefresh, manifest, account, license, daws, dawId, onPickDaw, onAccount, onSettings }) {
  const input = useRef(null)
  const [spinning, setSpinning] = useState(false)

  // Ctrl+K (Cmd+K) jumps to the search from anywhere; Esc clears it.
  useEffect(() => {
    const onKey = (e) => {
      if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k') { e.preventDefault(); input.current?.focus(); input.current?.select() }
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [])

  const refresh = () => { setSpinning(true); onRefresh(); setTimeout(() => setSpinning(false), 800) }
  const name = account.signedIn ? (account.name || account.email) : license.customerName
  const daw = dawOf(daws, dawId)
  const others = daws.filter(d => d.id !== daw?.id).length
  const offline = manifest.offline || (!manifest.loaded && manifest.syncedAt === 0 && manifest.error)

  const when = offline ? (manifest.syncedAt ? t('top.offlineSince', { ago: timeAgo(manifest.syncedAt, t) }) : t('top.offline'))
                       : manifest.syncedAt ? t('top.synced', { ago: timeAgo(manifest.syncedAt, t) }) : ''
  const mac = typeof navigator !== 'undefined' && /Mac/.test(navigator.platform || '')

  return (
    <div className="flex-shrink-0 h-[64px] flex items-center gap-4 pl-[26px] min-[1121px]:pl-10 pr-[26px] border-b border-[#1A1C20]">
      <label className="field flex-1 basis-[460px] max-w-[460px] min-w-[180px]" style={{ height: 38 }}>
        <Icon.search className="w-[15px] h-[15px] flex-none" />
        <input ref={input} type="search" value={searchQuery} onChange={(e) => onSearchChange(e.target.value)}
               onKeyDown={(e) => { if (e.key === 'Escape') { onSearchChange(''); e.currentTarget.blur() } }}
               placeholder={t('top.search')} aria-label={t('top.searchAria')}
               className="flex-1 min-w-0 ml-[9px] bg-transparent text-[13.5px] font-medium text-rone-text-primary outline-none" />
        <span className="engr ml-2 whitespace-nowrap">{mac ? 'Cmd K' : 'Ctrl K'}</span>
      </label>

      <div className="ml-auto" />
      {gift && <GiftChip t={t} gift={gift} onClick={onGift} />}

      {/* The DAW the install steps are written for: found on this computer, or picked in Settings. Its own icon, read
          from the DAW itself (Source/DawIcon.h), and its name in the page's own letters (Liran 21.12.2026). */}
      <button onClick={onPickDaw} title={daws.map(d => d.name).join(' · ') || undefined}
              className="flex items-center gap-[9px] h-[36px] text-[13px] font-semibold text-rone-text-secondary hover:text-white whitespace-nowrap">
        {daw?.icon ? <img src={daw.icon} alt="" width={22} height={22} className="w-[22px] h-[22px] flex-none" draggable={false} />
                   : <Icon.daw className="w-[17px] h-[17px] flex-none text-rone-text-faint" />}
        {daw ? daw.name : t('top.pickDaw')}
        {others > 0 && <span className="font-medium text-rone-text-faint num">+{others}</span>}
      </button>

      <button onClick={refresh} title={when || t('top.refresh')} aria-label={t('top.refresh')}
              className="flex items-center gap-2 h-[36px] text-[12.5px] font-medium text-rone-text-faint hover:text-rone-text-primary whitespace-nowrap">
        {offline ? <Icon.offline className="w-[15px] h-[15px] text-rone-amber" />
                 : <Icon.refresh className={`w-[15px] h-[15px] ${spinning ? 'animate-spin text-rone-text-primary' : ''}`} />}
        <span className="num hidden min-[1060px]:inline">{when}</span>
      </button>

      {name ? (
        <button onClick={onAccount} title={name} aria-label={t('nav.account')}
                className="w-[38px] h-[38px] rounded-full grid place-items-center font-display text-[12px] font-bold tracking-[0.06em] text-rone-text-primary flex-none hover:text-white"
                style={{ background: 'linear-gradient(#2A2E35, #1D2025)', boxShadow: 'inset 0 1px 0 rgba(255,255,255,.1), 0 2px 0 #0A0B0D' }}>
          {initials(name)}
        </button>
      ) : (
        <button onClick={onAccount} className="btn btn-pri">{t('top.signIn')}</button>
      )}
    </div>
  )
}
