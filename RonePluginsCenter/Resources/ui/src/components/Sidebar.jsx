import React from 'react'
import { Icon } from './ui'
import { openExternal } from '../bridge'
import { shortName } from '../catalog'
import { isGiftPass } from '../announcements'
import { Screws } from './Plate'

const NAV = [
  ['library', Icon.library], ['updates', Icon.updates], ['rack', Icon.rack], ['learn', Icon.learn], ['support', Icon.support], ['settings', Icon.settings],
]

// RONE VST MANAGER, always at hand under the menu - its ONLY place in the Center since
// 16.11.2026 (the library banner was dropped: it cluttered the first look). One click
// opens it, or installs it first. A newer version (19.11.2026) shows UPDATE here, and
// a click updates it - before, an installed copy only opened and stayed on its version.
function VstManagerEntry ({ t, app, onInstall, onOpen }) {
  const busy = ['queued', 'downloading', 'ready', 'installing', 'waiting'].includes(app.status)
  const update = app.status === 'update_available'
  const installed = app.status === 'up_to_date' || update
  const state = busy ? (app.status === 'downloading' && app.downloadProgress > 0 ? Math.round(app.downloadProgress * 100) + '%' : t('card.installing'))
              : update ? t('card.update') : installed ? null : t('card.install')
  const version = (app.remoteVersion || '').split('.').slice(0, 3).join('.')
  return (
    <button onClick={() => (busy ? null : update || !installed ? onInstall(app.id) : onOpen(app.id))} disabled={busy}
            title={update ? t('card.update') + ' ' + app.name + (version ? ' → ' + version : '') : installed ? t('card.open') + ' ' + app.name : app.name}
            className="w-full flex items-center gap-[11px] h-[42px] px-[11px] rounded-[9px] text-[13px] font-semibold text-rone-text-secondary hover:text-white hover:bg-white/[0.03] disabled:cursor-default">
      {/* Its own white icon, as it is (Liran 21.12.2026): never redrawn on a plate like the plugins' marks */}
      <img src={app.logoUrl} alt="" width={26} height={26} className="w-[26px] h-[26px] rounded-[7px] flex-none" />
      <span className="flex-1 min-w-0 truncate text-left">VST Manager</span>
      <span className="engr num" style={{ color: update ? 'rgb(var(--amber))' : 'rgb(var(--tx4))', letterSpacing: '.12em' }}>{state || t('card.open')}</span>
    </button>
  )
}

export default function Sidebar ({ t, view, onNavigate, updatesCount, account, license, ownedPlugins, locale, giftApp, onInstall, onOpen, onTryAll, version }) {
  const navView = view === 'detail' ? 'library' : view
  const signedIn = !!account.signedIn
  const pass = !!license.licensed
  const owned = ownedPlugins.filter(p => !p.free && !p.gift)
  const gift = isGiftPass(account.passSource)

  // The plan card says what is true for this person - before 2.0 a guest read
  // "PRO · Professional Plan · Not activated".
  let plan
  if (pass) {
    const renews = !gift && account.renewsAt ? new Date(account.renewsAt).toLocaleDateString(locale, { day: 'numeric', month: 'short' }) : ''
    plan = { k: t('plan.all'), body: renews ? t('plan.allRenews', { date: renews }) : t('plan.allBody'), go: t('plan.allGo'), to: 'account', on: true }
  } else if (owned.length) {
    const esc = (s) => String(s).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]))
    const names = owned.length <= 2 ? owned.map(p => esc(shortName(p))).join(', ') : t('plan.lifetimeCount', { n: owned.length })
    plan = { k: t('plan.lifetime'), body: t('plan.lifetimeBody', { names }), go: t('plan.lifetimeGo'), to: 'account', on: true }
  } else if (signedIn) {
    plan = { k: t('plan.free'), body: t('plan.freeBody'), go: t('plan.accountGo'), to: 'account', on: true }
  } else {
    plan = { k: t('plan.guest'), body: t('plan.guestBody'), go: t('plan.guestGo'), to: 'signup', on: false }
  }

  return (
    <aside className="sidebar-panel flex-shrink-0 w-[236px] h-full flex flex-col overflow-y-auto scroll-y" aria-label="RONE Plugins Center">
      <button onClick={() => onNavigate('library')} className="side-head block px-[22px] pt-[26px] pb-[20px] text-left flex-none" aria-label={t('nav.library')}>
        <span className="flex items-baseline whitespace-nowrap font-display text-[19px] leading-none tracking-[0.03em]">
          <span className="font-bold text-white">RONE</span><span className="ml-[7px] font-semibold text-rone-text-faint">PLUGINS</span>
        </span>
        <span className="engr block mt-[9px]">Center{version ? ' · ' + version : ''}</span>
      </button>

      <nav className="px-3 flex flex-col gap-[3px] flex-none" aria-label="Main">
        {NAV.map(([key, I]) => {
          const active = navView === key
          const badge = key === 'updates' ? updatesCount : 0
          return (
            <button key={key} onClick={() => onNavigate(key)} aria-current={active ? 'page' : undefined} className={`navi ${active ? 'on' : ''}`}>
              <span className={`led ${active ? 'on' : ''}`} aria-hidden="true" />
              <I className="w-[17px] h-[17px] flex-none ml-[11px]" />
              <span className="flex-1 min-w-0 truncate text-left ml-[11px]">{t('nav.' + key)}</span>
              {badge > 0 && <span className="readout readout-sm" style={{ color: 'rgb(var(--amber))' }} aria-label={String(badge)}>{badge}</span>}
            </button>
          )
        })}
        <button onClick={() => openExternal('https://roneaudio.com/?utm_source=plugins_center&utm_medium=sidebar')}
                className="mt-1 flex items-center gap-3 h-[40px] pl-[27px] pr-3 rounded-[9px] text-[13px] font-semibold text-rone-text-faint hover:text-rone-text-primary">
          <Icon.globe className="w-[17px] h-[17px] flex-none" />
          <span className="flex-1 text-left">roneaudio.com</span>
        </button>
      </nav>

      {giftApp && (
        <div className="side-apps mx-3 mt-[16px] mb-4 pt-[15px] border-t border-[#1C1E23] flex-none">
          <div className="engr px-[11px] pb-2.5">{t('side.apps')}</div>
          <VstManagerEntry t={t} app={giftApp} onInstall={onInstall} onOpen={onOpen} />
        </div>
      )}

      <div className="side-plan panel mt-auto mx-3 mb-3.5 px-4 pt-[18px] pb-4 flex-none">
        <Screws small top />
        <span className="plate" style={{ '--l': plan.on ? 'rgb(var(--ok))' : '#E8EAED' }}><span className="led on" />{plan.k}</span>
        <p className="m-0 mt-3 text-[13px] leading-[1.45] text-rone-text-secondary [&_b]:text-rone-text-primary [&_b]:font-bold"
           dangerouslySetInnerHTML={{ __html: plan.body }} />
        <button onClick={() => plan.to === 'signup' ? onNavigate('account') : onNavigate(plan.to)} className="btn btn-out btn-sm w-full mt-3">
          {plan.go}
        </button>
        {!pass && onTryAll && (
          <div className="side-try mt-3.5 pt-[13px] border-t border-rone-border">
            <p className="m-0 text-[12.5px] leading-[1.45] text-rone-text-dim">{t('plan.tryLine')}</p>
            <button onClick={onTryAll} className="btn btn-ghost btn-sm w-full mt-2.5">{t('plan.tryGo')}</button>
          </div>
        )}
      </div>
    </aside>
  )
}
