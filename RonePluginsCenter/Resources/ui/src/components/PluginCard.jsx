import React, { useEffect, useRef, useState } from 'react'
import { Icon, FloatingMenu, useFloatingMenu } from './ui'
import { HoldButton, useHolders } from './Press'
import Plate, { Bay } from './Plate'
import { shake } from '../press'
import { accentOf, categoriesOf, closeLabel, descriptionOf, isBusy, isInstalled, isNew, isUnlocked, priceOf, shortName, shortVersion, tint, updateVersions, usd } from '../catalog'

// What the card's footer says and does, from the plugin's state and access.
export function cardAction (plugin, access, t) {
  const st = plugin.status
  const un = isUnlocked(plugin, access)
  if (st === 'queued') return { status: t('card.queued'), busy: true, cancel: true }
  if (st === 'downloading') return { status: t('card.downloading'), busy: true, cancel: true, progress: plugin.downloadProgress }
  if (st === 'ready') return { status: t('card.ready'), busy: true, cancel: true }
  if (st === 'installing') return { status: t('card.installing'), busy: true }
  if (st === 'waiting') return { status: plugin.waitingFor ? t('card.waitingHost', { host: plugin.waitingFor }) : t('card.waitingOwn'), busy: true, cancel: true, waiting: true }
  if (st === 'uninstalling') return { status: t('card.uninstalling'), busy: true }
  if (!un) {
    if (plugin.free) return { status: t('card.freeLine'), primary: { label: t('card.getFree'), kind: 'signin' } }
    if (plugin.gift) return { status: t('card.giftLine', { n: plugin.gift }), primary: { label: t('card.giftHow'), kind: 'buy' } }
    const price = priceOf(plugin)
    return { price, primary: { label: t('card.getIt'), kind: 'buy' } }
  }
  if (st === 'update_available') return { version: true, primary: { label: t('card.update'), kind: 'install', icon: Icon.download } }
  if (st === 'error') return { status: t('card.error'), error: true, primary: { label: t('card.retry'), kind: 'install', icon: Icon.retry } }
  if (st === 'up_to_date') return { status: t('card.installed'), ok: true, secondary: plugin.hasStandalone ? { label: t('card.open'), kind: 'open', icon: Icon.open } : null }
  return { status: t('card.notInstalled'), primary: { label: t('card.install'), kind: 'install', icon: Icon.download } }
}

// The one grey line under a plugin's name: what it is for, which version, and where it stands. `hot` is the amber end.
export function metaOf (plugin, a, access, t, catLabel) {
  const parts = []
  const cat = categoriesOf(plugin)[0]
  if (cat) parts.push(catLabel(cat))
  if (plugin.free) parts.push(t('card.free'))
  else if (plugin.gift) parts.push(t('card.gift'))
  let hot = ''
  const pct = plugin.status === 'downloading' && plugin.downloadProgress > 0 ? ' · ' + Math.round(plugin.downloadProgress * 100) + '%' : ''
  if (a.waiting) hot = a.status
  else if (a.busy) parts.push(a.status + pct)
  else if (a.version) { const v = updateVersions(plugin); parts.push(v.from, t('card.installed')); hot = t('card.updateTo', { v: v.to }) }
  else if (a.ok) parts.push(shortVersion(plugin.installedVersion || plugin.remoteVersion), t('card.installed'))
  else if (a.price) parts.push(t('card.lifetimeLicence'))
  else if (!a.error) { if (plugin.owned && !plugin.free && !plugin.gift) parts.push(t('card.lifetime')); parts.push(a.status) }
  return { text: parts.filter(Boolean).join(' · '), hot, bad: a.error ? a.status : '' }
}

function PluginCard ({ t, plugin, access, catLabel, list = false, onInstall, onCancel, onCloseHosts, onOpen, onDetail, onBuy, onSignIn, onManual, onOpenFolder, onUninstall, onHolders }) {
  const acc = accentOf(plugin)
  const un = isUnlocked(plugin, access)
  const a = cardAction(plugin, access, t)
  const menu = useFloatingMenu()
  const name = shortName(plugin)
  const [unitBroken, setUnitBroken] = useState(false)

  // Uninstall from the ⋮ menu turns the footer into a hold key (the one button language: hold to confirm, no dialog).
  // A program that holds the plugin turns the key gray, and it says which one to close.
  const [asking, setAsking] = useState(false)
  const [line, setLine] = useState({ text: '', tone: '' })
  const [hosts, recheck] = useHolders(plugin.id, asking, onHolders)
  const why = hosts.length ? t('why.inUse', { host: hosts.join(', '), name: 'RONE ' + name }) : ''
  const closeAsk = () => { setAsking(false); setLine({ text: '', tone: '' }) }
  const confirmUninstall = async () => {
    const r = await onUninstall(plugin)
    if (r?.ok) setTimeout(closeAsk, 900)     // the check is seen, then the footer is the card's own again
    else recheck(true)
    return r
  }

  // An install that was refused: its status line shakes once (the one button language: shake on error).
  const statusRef = useRef(null)
  const wasStatus = useRef(plugin.status)
  useEffect(() => {
    if (plugin.status === 'error' && wasStatus.current !== 'error') requestAnimationFrame(() => shake(statusRef.current))
    wasStatus.current = plugin.status
  }, [plugin.status])

  // The unit powers on when an install has just finished.
  const prev = useRef(plugin.status)
  const [power, setPower] = useState(false)
  useEffect(() => {
    if (['installing', 'downloading', 'ready', 'queued', 'waiting'].includes(prev.current) && plugin.status === 'up_to_date') {
      setPower(true)
      const id = setTimeout(() => setPower(false), 1200)
      prev.current = plugin.status
      return () => clearTimeout(id)
    }
    prev.current = plugin.status
  }, [plugin.status])

  const act = (kind) => {
    if (kind === 'install') onInstall(plugin.id)
    else if (kind === 'open') onOpen(plugin.id)
    else if (kind === 'buy') onBuy(plugin)
    else if (kind === 'signin') onSignIn()
  }

  const items = [
    { label: t('menu.details'), onSelect: () => onDetail(plugin.id) },
    (plugin.hasManual || plugin.videoUrl) && { label: plugin.videoUrl ? t('menu.manual') + ' / ' + t('menu.video') : t('menu.manual'), onSelect: () => onManual(plugin) },
    isInstalled(plugin) && { label: t('menu.openFolder'), onSelect: () => onOpenFolder(plugin.id) },
    a.cancel && { label: t('menu.cancel'), onSelect: () => onCancel(plugin.id) },
    un && plugin.status === 'up_to_date' && { label: t('menu.reinstall'), onSelect: () => onInstall(plugin.id) },
    un && isInstalled(plugin) && !isBusy(plugin) && '-',
    un && isInstalled(plugin) && !isBusy(plugin) && { label: t('menu.uninstall'), danger: true, onSelect: () => { setLine({ text: '', tone: '' }); setAsking(true) } },
  ]

  const m = metaOf(plugin, a, access, t, catLabel)
  const working = ['downloading', 'installing', 'queued', 'ready'].includes(plugin.status)
  const dots = (
    <button ref={menu.anchor} onClick={(e) => { e.stopPropagation(); menu.isOpen ? menu.close() : menu.open() }}
            aria-label={t('card.menu', { name: 'RONE ' + name })} aria-haspopup="menu" aria-expanded={menu.isOpen} className="key-i card-dots">
      <Icon.dots className="w-4 h-4" />
    </button>
  )
  const key = a.primary ? { ...a.primary, cls: 'btn-pri' } : a.secondary ? { ...a.secondary, cls: 'btn-out' } : null
  // Waiting for a DAW: the key closes it (Cancel stays in the ⋮ menu and in the dock).
  const keyEl = a.waiting
    ? <button className="btn btn-sm btn-pri min-w-[104px]" onClick={() => onCloseHosts(plugin.id)}>{closeLabel(plugin.waitingFor, t)}</button>
    : a.cancel
    ? <button className="btn btn-sm btn-out min-w-[104px]" onClick={() => onCancel(plugin.id)}>{t('card.cancel')}</button>
    : key && (
      <button className={`btn btn-sm ${key.cls} min-w-[104px]`} onClick={() => act(key.kind)}>
        {a.price ? `${key.label} · ${usd(a.price.live)}` : key.label}
      </button>
    )
  const meta = (
    <p ref={statusRef} className="card-meta num" title={m.bad || m.hot || undefined}>
      {m.text}
      {m.bad && <span className="text-rone-error">{m.text ? ' · ' : ''}{m.bad}</span>}
      {m.hot && <span className="text-rone-amber">{m.text ? ' · ' : ''}<span className="whitespace-nowrap">{m.hot}</span></span>}
      {a.price?.onSale && <> · <s>{usd(a.price.regular)}</s>{a.price.kind && <span className={a.price.kind === 'gift' ? 'text-rone-green' : 'text-rone-amber'}> {t(a.price.kind === 'gift' ? 'gift.card' : a.price.kind === 'offer' ? 'card.todayOnly' : 'card.ownerPrice')}</span>}</>}
    </p>
  )
  // The name is the keyboard's way into the plugin's page
  const title = (
    <h3 className="card-name ttl">
      <button className={`block max-w-full text-left ${list ? 'truncate' : ''}`} onClick={(e) => { e.stopPropagation(); onDetail(plugin.id) }}>{name}</button>
    </h3>
  )
  const hold = asking && (
    <div className={`flex items-center gap-2 ${list ? 'flex-1 min-w-0' : 'flex-wrap pt-1'}`} onClick={(e) => e.stopPropagation()}
         onKeyDown={(e) => { if (e.key === 'Escape') { e.stopPropagation(); closeAsk() } }}>
      <span className={`${list ? 'flex-1 min-w-0' : 'w-full'} text-[12.5px] leading-snug line-clamp-2 ${line.tone === 'bad' ? 'text-rone-error' : 'text-rone-text-dim'}`}
            title={line.text || t('hold.rest')} aria-live="polite">
        {line.text || t('hold.rest')}
      </span>
      <button className="btn btn-ghost btn-sm" onClick={closeAsk}>{t('dlg.cancel')}</button>
      <HoldButton small label={t('hold.uninstall')} busyLabel={t('hold.uninstalling')} doneLabel={t('hold.uninstalled')}
                  keepLabel={t('hold.keep')} earlyLabel={t('hold.early')} restLine={t('hold.rest')} why={why}
                  onConfirm={confirmUninstall} onLine={(text, tone) => setLine({ text, tone })} onPeek={recheck} />
    </div>
  )
  const bar = working && (
    <span className={`prog ${plugin.status !== 'downloading' ? 'indet' : ''} absolute left-0 right-0 bottom-0 z-[4] block rounded-none`} aria-hidden="true">
      <i style={{ width: `${Math.round((plugin.downloadProgress || 0) * 100)}%` }} />
    </span>
  )
  const floating = <FloatingMenu menu={menu} items={items} label={t('card.menu', { name: 'RONE ' + name })} />

  if (list) {
    return (
      <article className="card row-line list-row relative cursor-pointer" style={{ '--acc': acc }}
               onClick={() => onDetail(plugin.id)} data-card={plugin.id} aria-label={'RONE ' + name}>
        <Plate plugin={plugin} size={44} className={`card-icon ${power ? 'fx-power' : ''}`} />
        {title}
        {hold || <>
          <span className="list-line">{descriptionOf(plugin)}</span>
          {meta}
          <span className="flex justify-end" onClick={(e) => e.stopPropagation()}>{keyEl}</span>
        </>}
        <span className="flex" onClick={(e) => e.stopPropagation()}>{dots}{floating}</span>
        {bar}
      </article>
    )
  }

  return (
    <article className="card flex flex-col min-w-0 cursor-pointer" style={{ '--acc': acc, '--glow': tint(acc, 0.33) }}
             onClick={() => onDetail(plugin.id)} data-card={plugin.id} aria-label={'RONE ' + name}>
      <Bay plugin={plugin} unit={!unitBroken && plugin.unitUrl} onUnitError={() => setUnitBroken(true)} unitClass="card-unit" power={power}
           className="h-[196px]">
        <span className="absolute left-3 top-3 z-[4] flex gap-1.5">
          {plugin.dev && <span className="tag tag-dev" title="In development: only your account sees it">DEV</span>}
          {isNew(plugin) && <span className="tag">{t('card.new')}</span>}
        </span>
        {bar}
        <span className="absolute right-2 top-2 z-[4]" onClick={(e) => e.stopPropagation()}>{dots}</span>
      </Bay>
      {floating}
      {hold ? <div className="mt-[15px]">{title}{hold}</div> : (
        <div className="card-foot">
          {title}
          <p className="card-line">{descriptionOf(plugin)}</p>
          {meta}
          <span className="card-key" onClick={(e) => e.stopPropagation()}>{keyEl}</span>
        </div>
      )}
    </article>
  )
}

export default React.memo(PluginCard)
