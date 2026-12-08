import React, { useState } from 'react'
import { Icon } from '../components/ui'
import { HoldButton, useHolders } from '../components/Press'
import { cardAction } from '../components/PluginCard'
import { accentOf, categoriesOf, descriptionOf, formatSize, isInstalled, isUnlocked, parseChangelog, priceOf, shortName, tagsOf, tint, updateVersions, usd } from '../catalog'
import { openVideo } from '../video'

// A plugin's own page: the unit, what is new, where it shows
// up in the user's DAW, the guide and the manual - everything that used to hide
// in a small Details window and a ⋮ menu.
export default function DetailView ({ t, plugin, access, reduced, daws, dawId, onDaw, catLabel,
                                      onBack, onInstall, onCancel, onOpen, onBuy, onSignIn, onManualPdf, onOpenFolder, onUninstall,
                                      onHolders, onTryAll, signedIn, videoMode }) {
  const acc = accentOf(plugin)
  const videoTitle = t('detail.video') + ' · RONE ' + shortName(plugin)
  const otherWay = videoMode === 'browser' ? 'center' : 'browser'

  const a = cardAction(plugin, access, t)
  const un = isUnlocked(plugin, access)
  const latest = parseChangelog(plugin.whatsNew)[0]
  const name = shortName(plugin)
  const steps = stepsFor(t, dawId, name)
  const price = priceOf(plugin)
  const version = (plugin.remoteVersion || '').split('.').slice(0, 3).join('.')
  const dawChoices = daws.length ? daws : [{ id: 'fl', name: 'FL Studio' }, { id: 'ableton', name: 'Ableton Live' }, { id: 'cubase', name: 'Cubase' }]

  const act = (kind) => kind === 'install' ? onInstall(plugin.id) : kind === 'open' ? onOpen(plugin.id) : kind === 'buy' ? onBuy(plugin) : onSignIn()

  // Uninstall is held (the one button language): gray, with the program to close, while one holds the plugin.
  // The key stays a moment after it worked, so its check is seen before the plugin's status takes it away.
  const [line, setLine] = useState({ text: '', tone: '' })
  const [gone, setGone] = useState(false)
  const canUninstall = un && isInstalled(plugin)
  const [hosts, recheck] = useHolders(plugin.id, canUninstall, onHolders)
  const why = hosts.length ? t('why.inUse', { host: hosts.join(', '), name: 'RONE ' + name }) : ''
  const confirmUninstall = async () => {
    const r = await onUninstall(plugin)
    if (r?.ok) { setGone(true); setTimeout(() => { setGone(false); setLine({ text: '', tone: '' }) }, 1200) }
    else recheck(true)
    return r
  }

  return (
    <div style={{ '--acc': acc }}>
      <button onClick={onBack} className="inline-flex items-center gap-1.5 text-[12.5px] font-bold text-rone-text-dim hover:text-rone-text-primary mb-3">
        <Icon.back className="w-3.5 h-3.5" />{t('detail.back')}
      </button>

      <div className="grid grid-cols-[minmax(260px,340px)_1fr] gap-7 items-start">
        <div className="relative h-[560px] rounded-[16px] border border-rone-border grid place-items-center overflow-hidden"
             style={{ background: `radial-gradient(70% 55% at 50% 60%, ${tint(acc, 0.22)}, transparent 70%), linear-gradient(180deg,#16181C,#0F1114)` }}>
          <div className="absolute left-[12%] right-[12%] bottom-5 h-3.5 rounded-full blur-[14px]" style={{ background: `${tint(acc, 0.4)}` }} />
          {/* Absolute inside the fixed 560px box: a % max-height on a grid item resolves against an auto row and is
              ignored, so a tall unit (Listen 1:2, Clipper 1:2.17) grew past the box and was cut (22.11.2026).
              test/unit-fit.test.mjs + tools/unit-fit-check.mjs guard it. */}
          <img src={plugin.unitUrl || plugin.logoUrl} alt={'RONE ' + name} data-unit-frame
               className={plugin.unitUrl ? 'absolute inset-0 m-auto max-w-[88%] max-h-[90%] object-contain' : 'w-[140px] h-[140px] rounded-[30px]'}
               style={{ filter: 'drop-shadow(0 26px 40px rgba(0,0,0,.65))' }} />
        </div>

        <div className="min-w-0 flex flex-col gap-4">
          <div>
            <div className="text-[11.5px] font-extrabold tracking-[0.16em] uppercase" style={{ color: acc }}>
              {[...categoriesOf(plugin).map(catLabel), ...tagsOf(plugin).slice(0, 2)].join(' · ')}
            </div>
            <h1 className="m-0 mt-1 font-display font-extrabold text-[34px] leading-[1.05] text-rone-text-primary">
              <span className="block font-sans text-[12px] tracking-[0.2em] text-rone-text-faint font-extrabold mb-1">RONE</span>{name}
            </h1>
          </div>
          <p className="m-0 text-[14px] leading-relaxed text-rone-text-secondary max-w-[62ch]">{descriptionOf(plugin)}</p>

          <div className="flex items-center gap-2.5 flex-wrap">
            {a.primary && (
              <button className="btn btn-pri" onClick={() => act(a.primary.kind)} style={a.primary.amber ? { '--acc': '#FFD02B' } : undefined}>
                {a.primary.icon && <a.primary.icon className="w-3.5 h-3.5" />}
                {a.primary.kind === 'buy' && price ? `${t('card.getIt')} · ${usd(price.live)}` : a.primary.label}
                {a.primary.kind === 'install' && plugin.status === 'update_available' ? ` → ${updateVersions(plugin).to}` : ''}
              </button>
            )}
            {a.secondary && <button className="btn btn-out" onClick={() => act(a.secondary.kind)}><Icon.open className="w-3.5 h-3.5" />{a.secondary.label}</button>}
            {a.busy && <span className="text-[13px] font-bold text-rone-text-secondary">{a.status}{plugin.status === 'downloading' ? ` · ${Math.round((plugin.downloadProgress || 0) * 100)}%` : ''}</span>}
            {a.cancel && <button className="btn btn-ghost" onClick={() => onCancel(plugin.id)}>{t('card.cancel')}</button>}
            {a.ok && <span className="text-[12px] font-extrabold uppercase tracking-[0.08em] text-rone-green">✓ {t('card.installed')}</span>}
            {!un && onTryAll && (
              <button className="btn btn-out" onClick={onTryAll}>
                {t('card.tryAll')}
              </button>
            )}
            {!un && price && (price.onSale || (!onTryAll && !signedIn)) && (
              <span className="text-[12px] text-rone-text-dim">
                {price.onSale && <>{price.kind ? t(price.kind === 'offer' ? 'card.todayOnly' : 'card.ownerPrice') : t('card.lifetime')} · <s>{usd(price.regular)}</s></>}
                {!onTryAll && !signedIn && <>{price.onSale ? ' · ' : ''}{t('card.trial')}</>}
              </span>
            )}
            <span className="flex-1" />
            {un && isInstalled(plugin) && <button className="btn btn-ghost btn-sm" onClick={() => onOpenFolder(plugin.id)}><Icon.folder className="w-3.5 h-3.5" />{t('menu.openFolder')}</button>}
            {un && plugin.status === 'up_to_date' && <button className="btn btn-ghost btn-sm" onClick={() => onInstall(plugin.id)}>{t('menu.reinstall')}</button>}
            {(canUninstall || gone) && (
              <HoldButton small label={t('hold.uninstall')} busyLabel={t('hold.uninstalling')} doneLabel={t('hold.uninstalled')}
                          keepLabel={t('hold.keep')} earlyLabel={t('hold.early')} restLine="" why={why}
                          onConfirm={confirmUninstall} onLine={(text, tone) => setLine({ text, tone })}
                          onPeek={(e) => { recheck(e); if (!line.text) setLine({ text: t('hold.rest'), tone: '' }) }} />
            )}
          </div>
          {line.text && (
            <p className={`m-0 -mt-2 text-right text-[11.5px] ${line.tone === 'bad' ? 'text-rone-error' : 'text-rone-text-faint'}`} aria-live="polite">{line.text}</p>
          )}
          {/* Lifetime licences are plus VAT since 2.12.2026: the price stays clean and one small grey line says it
              where the licence is bought, as on the site (assets/checkout.js markVat). Business audit C2, 6.12.2026. */}
          {!un && price && a.primary?.kind === 'buy' && (
            <p className="m-0 -mt-2 text-[11.5px] text-rone-text-faint">{t('card.vatNote')}</p>
          )}

          <div className="grid grid-cols-2 gap-3">
            <div className="p-4 rounded-[14px] border border-rone-border bg-rone-card min-w-0">
              <h3 className="m-0 mb-2 text-[11px] font-extrabold tracking-[0.14em] uppercase text-rone-text-dim">{t('detail.whatsNew', { version: latest?.version || version })}</h3>
              <ul className="m-0 pl-4 text-[12.5px] text-rone-text-secondary space-y-1 list-disc marker:text-[var(--acc)]">
                {(latest?.items || []).slice(0, 5).map((x, i) => <li key={i}>{x}</li>)}
              </ul>
            </div>
            <div className="p-4 rounded-[14px] border border-rone-border bg-rone-card min-w-0">
              <h3 className="m-0 mb-2 text-[11px] font-extrabold tracking-[0.14em] uppercase text-rone-text-dim">{t('detail.findIt')}</h3>
              <div className="flex gap-1 mb-2 flex-wrap" role="radiogroup" aria-label={t('set.dawMain')}>
                {dawChoices.map(d => (
                  <button key={d.id} role="radio" aria-checked={(dawId || dawChoices[0].id) === d.id} onClick={() => onDaw(d.id)}
                          className={`text-[11.5px] font-bold px-2.5 py-1 rounded-[7px] border ${(dawId || dawChoices[0].id) === d.id ? 'border-[var(--acc)] text-rone-text-primary' : 'border-rone-border-2 text-rone-text-dim'}`}>
                    {d.name}
                  </button>
                ))}
              </div>
              <ol className="m-0 pl-4 text-[12.5px] text-rone-text-secondary space-y-1 list-decimal">
                {steps.map((s, i) => <li key={i}>{s}</li>)}
              </ol>
            </div>
          </div>

          <div className="p-4 rounded-[14px] border border-rone-border bg-rone-card flex items-center gap-4 flex-wrap">
            {plugin.videoUrl ? (
              <button onClick={() => openVideo(plugin.videoUrl, videoTitle)} className="flex items-center gap-3 text-left group">
                <span className="relative w-[150px] h-[84px] rounded-[10px] overflow-hidden flex-none"
                      style={{ background: `radial-gradient(80% 90% at 70% 40%, ${tint(acc, 0.4)}, #0F1114)` }}>
                  {plugin.unitUrl && <img src={plugin.unitUrl} alt="" className="absolute right-[-6px] top-[6px] h-[150%]" />}
                  <span className="absolute left-3 top-1/2 -translate-y-1/2 w-[34px] h-[34px] rounded-full bg-white/90 grid place-items-center text-[#101216] group-hover:scale-110 transition-transform">
                    <Icon.play className="w-3 h-3 ml-0.5" />
                  </span>
                </span>
                <span>
                  <b className="block text-[13.5px] text-rone-text-primary">{t('detail.video')} · RONE {name}</b>
                  <span className="text-[12px] text-rone-text-dim">{videoMode === 'browser' ? t('detail.watchOn') : t('vid.playsHere')} · @RONEPLUGINS</span>
                </span>
              </button>
            ) : null}
            {plugin.videoUrl ? (
              <button className="btn btn-ghost btn-sm" onClick={() => openVideo(plugin.videoUrl, videoTitle, otherWay)}>
                {otherWay === 'browser' ? <><Icon.open className="w-3 h-3" />{t('vid.youtube')}</> : <><Icon.learn className="w-3.5 h-3.5" />{t('vid.inCenter')}</>}
              </button>
            ) : (
              <span className="text-[13px] text-rone-text-dim">{t('detail.videoSoon')}</span>
            )}
            <span className="flex-1" />
            {plugin.hasManual && <button className="btn btn-out" onClick={() => onManualPdf(plugin)}><Icon.pdf className="w-3.5 h-3.5" />{t('detail.pdf')}</button>}
            <span className="text-[12px] text-rone-text-faint">
              {(plugin.formats || []).join(' · ')}{plugin.sizeBytes ? ' · ' + formatSize(plugin.sizeBytes) : ''}
            </span>
          </div>
        </div>
      </div>
    </div>
  )
}

export function stepsFor (t, dawId, name) {
  const id = ['fl', 'ableton', 'cubase', 'studioone', 'reaper', 'bitwig', 'logic', 'protools'].includes(dawId) ? dawId : 'generic'
  const steps = t('steps.' + id, { name: 'RONE ' + name })
  return Array.isArray(steps) ? steps : [steps]
}
