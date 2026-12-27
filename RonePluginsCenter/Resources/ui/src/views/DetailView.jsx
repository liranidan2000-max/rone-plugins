import React, { useEffect, useRef, useState } from 'react'
import { Icon, Seg } from '../components/ui'
import { HoldButton, useHolders } from '../components/Press'
import { Bay } from '../components/Plate'
import { cardAction } from '../components/PluginCard'
import { accentOf, categoriesOf, closeLabel, descriptionOf, formatSize, isInstalled, isUnlocked, parseChangelog, priceOf, shortName, shortVersion, tagsOf, updateVersions, usd } from '../catalog'
import { aboutOf } from '../about'
import { openVideo } from '../video'
import { dawStrip } from '../daws'

// A plugin's own page: the unit, what is new, where it shows
// up in the user's DAW, the guide and the manual - everything that used to hide
// in a small Details window and a ⋮ menu.
export default function DetailView ({ t, plugin, access, reduced, daws, dawId, onDaw, catLabel,
                                      onBack, onInstall, onCancel, onCloseHosts, onOpen, onBuy, onSignIn, onManualPdf, onOpenFolder, onUninstall,
                                      onHolders, onTryAll, signedIn, videoMode, lang }) {
  const acc = accentOf(plugin)
  const videoTitle = t('detail.video') + ' · RONE ' + shortName(plugin)
  const otherWay = videoMode === 'browser' ? 'center' : 'browser'

  const a = cardAction(plugin, access, t)
  const un = isUnlocked(plugin, access)
  const latest = parseChangelog(plugin.whatsNew)[0]
  const about = aboutOf(plugin, lang, descriptionOf(plugin))
  const asks = [['what', about.what], ['when', about.when], ['special', about.special]].filter(([, a]) => a && a.length)
  const name = shortName(plugin)
  const steps = stepsFor(t, dawId, name)
  const price = priceOf(plugin)
  const version = (plugin.remoteVersion || '').split('.').slice(0, 3).join('.')
  const dawChoices = dawStrip(daws, dawId)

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

  // The unit powers on when an install has just finished.
  const [power, setPower] = useState(false)
  const was = useRef(plugin.status)
  useEffect(() => {
    const done = ['installing', 'downloading', 'ready', 'queued', 'waiting'].includes(was.current) && plugin.status === 'up_to_date'
    was.current = plugin.status
    if (!done) return
    setPower(true)
    const id = setTimeout(() => setPower(false), 1200)
    return () => clearTimeout(id)
  }, [plugin.status])
  const [unitBroken, setUnitBroken] = useState(false)
  const unit = !unitBroken && (plugin.unitUrl || null)
  const pct = Math.round((plugin.downloadProgress || 0) * 100)
  const bullet = <i className="flex-none w-1.5 h-1.5 mt-[7px] mr-2.5 rounded-[1px]" style={{ background: acc }} aria-hidden="true" />

  return (
    <div style={{ '--acc': acc }}>
      <button onClick={onBack} className="inline-flex items-center gap-[7px] mb-[18px] text-[13px] font-semibold text-rone-text-dim hover:text-white">
        <Icon.back className="w-3.5 h-3.5" />{t('detail.back')}
      </button>

      <div className="detail-grid">
        {/* The picture is absolute inside the fixed 560 px bay: a % max-height on a grid item resolves against an auto row
            and is ignored, so a tall unit (Listen 1:2, Clipper 1:2.17) grew past the box and was cut (22.11.2026).
            test/unit-fit.test.mjs + tools/unit-fit-check.mjs guard it. */}
        <div className="card">
          <Bay plugin={plugin} unit={unit} onUnitError={() => setUnitBroken(true)} alt={'RONE ' + name} frame power={power} wash={0.16}
               className="bay-tall h-[560px]" unitStyle={{ maxWidth: '88%', maxHeight: '80%' }} />
        </div>

        <div className="min-w-0 flex flex-col gap-5 fx-stagger">
          <div>
            <span className="lbl flex items-center gap-2.5" style={{ '--l': acc }}><span className="led on" />
              {[...categoriesOf(plugin).map(catLabel), ...tagsOf(plugin).slice(0, 2)].slice(0, 3).join(' · ') || 'RONE'}
            </span>
            <h1 className="m-0 mt-2.5 ttl text-[40px] leading-[1.08] text-white text-balance"><span className="text-rone-text-dim">RONE </span>{name}</h1>
          </div>

          <div>
            <div className="flex items-center gap-2.5 flex-wrap">
              {a.primary && (
                <button className="btn btn-pri" onClick={() => act(a.primary.kind)}>
                  {a.primary.kind === 'buy' && price ? `${t('card.getIt')} · ${usd(price.live)}`
                    : plugin.status === 'update_available' && a.primary.kind === 'install' ? t('card.updateTo', { v: updateVersions(plugin).to }) : a.primary.label}
                </button>
              )}
              {a.secondary && <button className="btn btn-out min-w-[96px]" onClick={() => act(a.secondary.kind)}>{a.secondary.label}</button>}
              {!a.secondary && un && plugin.status === 'update_available' && plugin.hasStandalone && <button className="btn btn-out min-w-[96px]" onClick={() => act('open')}>{t('card.open')}</button>}
              {a.busy && <span className="flex items-center gap-2.5 text-[13.5px] font-semibold text-rone-text-secondary"><span className={`led ${a.waiting ? 'led-upd' : 'on'}`} />{a.status}{plugin.status === 'downloading' && <span className="readout">{pct}%</span>}</span>}
              {a.error && <span className="flex items-center gap-2.5 text-[13.5px] font-semibold text-rone-error"><span className="led led-err" />{a.status}</span>}
              {a.waiting && <button className="btn btn-pri" onClick={() => onCloseHosts(plugin.id)}>{closeLabel(plugin.waitingFor, t)}</button>}
              {a.cancel && <button className="btn btn-ghost" onClick={() => onCancel(plugin.id)}>{t('card.cancel')}</button>}
              {!un && onTryAll && <button className="btn btn-out" onClick={onTryAll}>{t('card.tryAll')}</button>}
              {!un && price && (price.onSale || (!onTryAll && !signedIn)) && (
                <span className="text-[12.5px] text-rone-text-dim">
                  {price.onSale && <>{price.kind === 'gift' ? <span className="font-semibold text-rone-green">{t('gift.card')}</span> : price.kind ? t(price.kind === 'offer' ? 'card.todayOnly' : 'card.ownerPrice') : t('card.lifetime')} · <s>{usd(price.regular)}</s></>}
                  {!onTryAll && !signedIn && <>{price.onSale ? ' · ' : ''}{t('card.trial')}</>}
                </span>
              )}
              <span className="flex items-center justify-end flex-wrap gap-2.5 ml-auto">
              {un && isInstalled(plugin) && <button className="btn btn-ghost btn-sm" onClick={() => onOpenFolder(plugin.id)}>{t('menu.openFolder')}</button>}
              {un && plugin.status === 'up_to_date' && <button className="btn btn-ghost btn-sm" onClick={() => onInstall(plugin.id)}>{t('menu.reinstall')}</button>}
              {(canUninstall || gone) && (
                <HoldButton small label={t('hold.uninstall')} busyLabel={t('hold.uninstalling')} doneLabel={t('hold.uninstalled')}
                            keepLabel={t('hold.keep')} earlyLabel={t('hold.early')} restLine="" why={why}
                            onConfirm={confirmUninstall} onLine={(text, tone) => setLine({ text, tone })}
                            onPeek={(e) => { recheck(e); if (!line.text) setLine({ text: t('hold.rest'), tone: '' }) }} />
              )}
              </span>
            </div>
            {(plugin.status === 'downloading' || plugin.status === 'installing' || plugin.status === 'queued' || plugin.status === 'ready') && (
              <div className={`prog mt-4 ${plugin.status !== 'downloading' ? 'indet' : ''}`} aria-hidden="true"><i style={{ width: `${pct}%` }} /></div>
            )}
            {line.text && (
              <p className={`m-0 mt-2.5 text-right text-[12px] ${line.tone === 'bad' ? 'text-rone-error' : 'text-rone-text-dim'}`} aria-live="polite">{line.text}</p>
            )}
            {/* Lifetime licences are plus VAT since 2.12.2026: the price stays clean and one small grey line says it
                where the licence is bought, as on the site (assets/checkout.js markVat). Business audit C2, 6.12.2026. */}
            {!un && price && a.primary?.kind === 'buy' && <p className="m-0 mt-2.5 text-[12px] text-rone-text-faint">{t('card.vatNote')}</p>}
          </div>

          <div>
            <div className="strip">
              {isInstalled(plugin) && plugin.installedVersion && <span><i>{t('detail.installed')}</i><span className="num">{updateVersions(plugin).from}</span></span>}
              <span><i>{t(isInstalled(plugin) ? 'detail.latest' : 'detail.versionLabel')}</i><span className="num" style={plugin.status === 'update_available' ? { color: 'rgb(var(--amber))' } : undefined}>{plugin.status === 'update_available' ? updateVersions(plugin).to : version}</span></span>
              {(plugin.formats || []).length > 0 && <span><i>{t('detail.formats')}</i>{plugin.formats.join(' · ')}</span>}
              {plugin.sizeBytes ? <span><i>{t('detail.size')}</i><span className="num">{formatSize(plugin.sizeBytes)}</span></span> : null}
            </div>
          </div>

          {/* The words of a plugin are three questions, never one lump (Liran 21.12.2026): src/about.js */}
          <section className="panel ask" style={{ '--l': acc }}>
            {asks.map(([k, a]) => (
              <div key={k} className="ask-row">
                <h2 className="ttl">{t('ask.' + k)}</h2>
                {k === 'what' ? <p>{a}</p> : <ul>{a.map((x, i) => <li key={i} className="flex">{bullet}<span className="min-w-0">{x}</span></li>)}</ul>}
              </div>
            ))}
          </section>

          <div className="detail-two">
            <section className="panel px-5 py-[18px] min-w-0">
              <h2 className="lbl mb-3">{t('detail.whatsNew', { version: shortVersion(latest?.version || version) })}</h2>
              <ul className="m-0 p-0 list-none text-[13.5px] leading-[1.5] text-[#C4C9D0] flex flex-col gap-2.5">
                {(latest?.items || []).slice(0, 5).map((x, i) => <li key={i} className="flex">{bullet}<span className="min-w-0">{x}</span></li>)}
              </ul>
            </section>
            <section className="panel px-5 py-[18px] min-w-0">
              <h2 className="lbl mb-3">{t('detail.findIt')}</h2>
              <Seg label={t('set.dawMain')} value={dawId || dawChoices[0][0]} onChange={onDaw} options={dawChoices.map(([id, label]) => [id, label.replace(/ (Live|Studio)$/, (m) => (/^FL/.test(label) ? m : ''))])} />
              <ol className="m-0 mt-3.5 p-0 list-none text-[13.5px] leading-[1.45] text-[#C4C9D0] flex flex-col gap-[9px]">
                {steps.map((s, i) => <li key={i} className="flex"><span className="readout readout-sm self-start mr-[11px]">{i + 1}</span><span className="min-w-0">{s}</span></li>)}
              </ol>
            </section>
          </div>

          <section className="panel card flex items-center gap-x-[18px] gap-y-3 p-3.5 flex-wrap">
            {plugin.videoUrl ? (
              <button onClick={() => openVideo(plugin.videoUrl, videoTitle)} className="flex items-center gap-[18px] text-left min-w-0 flex-1 basis-[400px]">
                <Bay plugin={plugin} unit={unit} wash={0.2} className="w-[210px] h-[118px] flex-none" unitStyle={{ maxWidth: '78%', maxHeight: '80%', left: 40 }}>
                  <span className="play-key absolute left-3.5 top-1/2 -mt-[19px] z-[4] w-[38px] h-[38px]"><Icon.play className="w-3 h-3 ml-0.5" /></span>
                </Bay>
                <span className="min-w-0">
                  <b className="ttl block text-[15px] leading-[1.3] text-white">{t('detail.video')} · RONE {name}</b>
                  <span className="block mt-1 text-[13px] text-rone-text-dim">{videoMode === 'browser' ? t('detail.watchOn') : t('vid.playsHere')}</span>
                </span>
              </button>
            ) : (
              <span className="flex-1 px-2 text-[13.5px] text-rone-text-dim">{t('detail.videoSoon')}</span>
            )}
            {plugin.videoUrl && (
              <button className="btn btn-ghost btn-sm" onClick={() => openVideo(plugin.videoUrl, videoTitle, otherWay)}>
                {otherWay === 'browser' ? t('vid.youtube') : t('vid.inCenter')}
              </button>
            )}
            {plugin.hasManual && <button className="btn btn-out btn-sm" onClick={() => onManualPdf(plugin)}>{t('detail.pdf')}</button>}
          </section>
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
