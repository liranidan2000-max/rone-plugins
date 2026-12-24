import React, { useRef, useState } from 'react'
import Plate from '../components/Plate'
import { PressButton } from '../components/Press'
import { cardAction } from '../components/PluginCard'
import { accentOf, changesSince, closeLabel, isBusy, isUnlocked, shortName, shortVersion, updateVersions } from '../catalog'

// What changes, before you update: every update with its changelog, newest first - and under it what is already
// on its latest version.
export default function UpdatesView ({ t, plugins, access, onInstall, onUpdateAll, onCancel, onCloseHosts, onRefresh, onDetail }) {
  const list = plugins.filter(p => isUnlocked(p, access) && (p.status === 'update_available' || (isBusy(p) && p.installedVersion)))
  const ready = list.filter(p => p.status === 'update_available')
  const current = plugins.filter(p => p.status === 'up_to_date')

  // The key's own answer: a ring while it asks, then a check (the one button language).
  const [check, setCheck] = useState('idle')
  const timer = useRef([])
  React.useEffect(() => () => timer.current.forEach(clearTimeout), [])
  const checkNow = async () => {
    setCheck('busy')
    const from = Date.now()
    try { await onRefresh() } catch {}
    timer.current.push(setTimeout(() => { setCheck('done'); timer.current.push(setTimeout(() => setCheck('idle'), 1600)) }, Math.max(0, 700 - (Date.now() - from))))
  }

  return (
    <div className="max-w-[980px]">
      <div className="flex items-end gap-4 flex-wrap mb-[26px]">
        <div className="flex-1 min-w-[260px]">
          <h1 className="h1">{t('updates.title')}</h1>
          <p className="sub">{list.length ? (list.length === 1 ? t('updates.oneReady') : t('updates.manyReady', { n: list.length })) + ' ' + t('updates.sub') : t('updates.none')}</p>
        </div>
        <PressButton state={check} busyLabel={t('msg.checking')} doneLabel={t('updates.checked')} className="btn btn-ghost" onClick={checkNow}>{t('set.checkNow')}</PressButton>
        {ready.length > 0 && <button className="btn btn-pri" onClick={onUpdateAll}>{t('updates.all', { n: ready.length })}</button>}
      </div>

      <div className="flex flex-col gap-3 fx-stagger">
        {!list.length && (
          <section className="panel flex items-center gap-3.5 p-[22px]">
            <span className="led led-ok fx-led" /><span className="text-[14px] text-rone-text-secondary">{t('updates.none')}</span>
          </section>
        )}
        {list.map(p => {
          const a = cardAction(p, access, t)
          const acc = accentOf(p)
          const v = updateVersions(p)
          const pct = Math.round((p.downloadProgress || 0) * 100)
          const working = p.status === 'downloading' || p.status === 'installing' || p.status === 'queued' || p.status === 'ready'
          return (
            <section key={p.id} className="panel grid grid-cols-[64px_minmax(0,1fr)_auto] gap-5 items-start px-[22px] py-5" style={{ '--acc': acc }}>
              <Plate plugin={p} size={64} />
              <div className="min-w-0">
                <div className="flex items-center gap-x-3 gap-y-2 flex-wrap">
                  <h2 className="m-0 ttl text-[18px] leading-[1.2] text-white">
                    {p.kind === 'app' ? <span>RONE {shortName(p)}</span>   /* RONE VST MANAGER has no detail page */
                                      : <button className="font-bold hover:underline" onClick={() => onDetail(p.id)}>RONE {shortName(p)}</button>}
                  </h2>
                  <span className="readout">{v.from}<span className="mx-2 text-rone-text-faint">→</span><span className="text-rone-amber">{v.to}</span></span>
                  <span className="text-[12.5px] text-rone-text-dim">{a.primary ? (p.downloaded ? t('card.downloaded') : '') : a.status}</span>
                </div>
                {changesSince(p).map(c => (
                  <div key={c.version} className="mt-3.5">
                    {c.version && c.version !== v.to && <div className="lbl mb-2">{c.version}</div>}
                    <ul className="m-0 p-0 list-none flex flex-col gap-2 text-[13.5px] leading-[1.5] text-[#C4C9D0]">
                      {c.items.map((it, i) => (
                        <li key={i} className="flex"><i className="flex-none w-1.5 h-1.5 mt-[7px] mr-2.5 rounded-[1px]" style={{ background: acc }} aria-hidden="true" /><span className="min-w-0">{it}</span></li>
                      ))}
                    </ul>
                  </div>
                ))}
                {working && (
                  <div className="flex items-center gap-3 mt-4">
                    <span className={`prog block flex-1 ${p.status !== 'downloading' ? 'indet' : ''}`}><i style={{ width: `${pct}%` }} /></span>
                    {p.status === 'downloading' && <span className="readout readout-sm min-w-[44px] justify-center">{pct}%</span>}
                  </div>
                )}
              </div>
              {a.primary ? <button className="btn btn-pri btn-sm min-w-[112px]" onClick={() => onInstall(p.id)}>{t('card.update')}</button>
                : a.cancel ? (
                  <div className="flex items-center gap-2">
                    {a.waiting && <button className="btn btn-pri btn-sm" onClick={() => onCloseHosts(p.id)}>{closeLabel(p.waitingFor, t)}</button>}
                    <button className="btn btn-out btn-sm" onClick={() => onCancel(p.id)}>{t('card.cancel')}</button>
                  </div>
                ) : <span />}
            </section>
          )
        })}
      </div>

      {current.length > 0 && (
        <>
          <div className="flex items-center gap-3 mt-10 mb-3.5">
            <h2 className="lbl">{t('updates.current')} · {current.length}</h2>
            <span className="flex-1 h-px bg-[#1C1E23]" />
          </div>
          <div className="grid gap-x-7 gap-y-1" style={{ gridTemplateColumns: 'repeat(auto-fill, minmax(230px, 1fr))' }}>
            {current.map(p => (
              <div key={p.id} className="flex items-center gap-3 h-[48px] border-b border-[#16181C]">
                <Plate plugin={p} size={30} />
                <span className="flex-1 min-w-0 truncate text-[13.5px] font-semibold text-[#C4C9D0]">{p.kind === 'app' ? 'VST Manager' : shortName(p)}</span>
                <span className="num text-[12.5px] text-rone-text-faint">{shortVersion(p.installedVersion || p.remoteVersion)}</span>
              </div>
            ))}
          </div>
        </>
      )}
    </div>
  )
}
