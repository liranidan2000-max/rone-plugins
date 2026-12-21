import React, { useEffect, useRef, useState } from 'react'
import { Icon, timeAgo } from './ui'

function initials (name) {
  if (!name) return ''
  const parts = name.trim().split(/\s+/)
  return (parts.length === 1 ? parts[0].substring(0, 2) : parts[0][0] + parts[parts.length - 1][0]).toUpperCase()
}

export default function TopBar ({ t, searchQuery, onSearchChange, onRefresh, manifest, account, license, daws, dawId, onPickDaw, onAccount, onSettings }) {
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
  const daw = daws.find(d => d.id === dawId) || daws[0]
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
        <span className="engr ml-2 whitespace-nowrap" style={{ letterSpacing: '.12em' }}>{mac ? 'Cmd K' : 'Ctrl K'}</span>
      </label>

      <div className="ml-auto" />

      {/* The DAW the install steps are written for: found on this computer, or picked in Settings */}
      <button onClick={onPickDaw} className="plate h-[34px] hover:text-white" style={{ '--l': 'rgb(var(--ok))' }}>
        <span className={`led ${daw ? 'on' : ''}`} />
        {daw ? daw.name : t('top.pickDaw')}
        {daws.length > 1 && <span className="text-rone-text-faint">+{daws.length - 1}</span>}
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
