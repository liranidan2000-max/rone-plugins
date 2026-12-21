import React from 'react'
import Plate, { Screws } from '../components/Plate'
import { accentOf, isUnlocked, priceOf, shortName, tint, updateVersions, usd } from '../catalog'
import { openExternal } from '../bridge'
import { siteLink } from '../heroSlides'

// Every plugin as its hardware unit in one rack. What you own is lit, with its
// lamp on; the rest stands dark with a small price. Someone holding the pass
// (a gift included) owns everything, so for them the whole rack is lit and
// nothing is for sale.
export default function RackView ({ t, plugins, access, onDetail, onTryAll }) {
  const owned = plugins.filter(p => isUnlocked(p, access))
  const left = plugins.length - owned.length

  return (
    <div className="fx-page">
      <div className="flex items-end gap-x-6 gap-y-3 flex-wrap mb-6">
        <div className="flex-1 min-w-[240px]">
          <h1 className="h1">{t('rack.title')}</h1>
          <p className="sub">{t('rack.sub')}</p>
        </div>
        <div className="flex flex-col items-end">
          <span className="readout num" style={{ fontSize: 15, padding: '6px 10px' }} aria-label={t('rack.count', { n: owned.length, total: plugins.length })}>
            {owned.length}<span className="mx-1.5 text-rone-text-faint">/</span>{plugins.length}<span className="ml-3 text-[11px] tracking-[0.2em] uppercase text-rone-text-faint">{t('rack.lit')}</span>
          </span>
          <span className="flex mt-2.5" aria-hidden="true">
            {plugins.map(p => {
              const on = isUnlocked(p, access)
              return <i key={p.id} className="block w-2.5 h-[5px] ml-[3px] rounded-[1px]" style={{ background: on ? accentOf(p) : '#25282E' }} />
            })}
          </span>
        </div>
      </div>

      <div className="rack-frame">
        <div className="rack-ear" aria-hidden="true" />
        <div className="flex-1 min-w-0 grid" style={{ gridTemplateColumns: 'repeat(auto-fill, minmax(158px, 1fr))' }}>
          {plugins.map(p => {
            const on = isUnlocked(p, access)
            const acc = accentOf(p)
            const price = priceOf(p)
            const update = on && p.status === 'update_available'
            const status = on
              ? (p.status === 'up_to_date' ? t('rack.installed') : update ? t('rack.update', { v: updateVersions(p).to }) : t('rack.notInstalled'))
              : p.free ? t('card.free') : p.gift ? t('card.gift') : price ? t('rack.price', { price: usd(price.live) }) : 'ALL ACCESS'
            return (
              <button key={p.id} onClick={() => onDetail(p.id)} className={`slot ${on ? '' : 'slot-off'}`}
                      style={{ background: on ? `radial-gradient(80% 60% at 50% 40%, ${tint(acc, 0.12)}, transparent 75%)` : undefined }}
                      aria-label={'RONE ' + shortName(p) + ' · ' + status}>
                <span className="unit-box">
                  {p.unitUrl ? <img className="unit" src={p.unitUrl} alt="" loading="lazy" data-unit-frame />
                             : <span className="absolute inset-0 grid place-items-center"><Plate plugin={p} size={72} /></span>}
                </span>
                <span className="relative flex items-center max-w-full ttl text-[13px] leading-[1.2]" style={{ color: on ? '#F4F5F7' : 'rgb(var(--tx3))' }}>
                  <span className={`led mr-[7px] ${on ? 'on' : ''}`} style={{ '--l': acc }} />
                  <span className="truncate">{shortName(p)}</span>
                </span>
                <span className="relative num mt-1 text-[11.5px]" style={{ color: update ? 'rgb(var(--amber))' : 'rgb(var(--tx4))' }}>{status}</span>
              </button>
            )
          })}
        </div>
        <div className="rack-ear" aria-hidden="true" />
      </div>

      {access.signedIn && !access.licensed && left > 0 && (
        <section className="panel flex items-center gap-x-5 gap-y-3 flex-wrap mt-[22px] px-6 py-5">
          <Screws />
          <div className="flex-1 min-w-[240px] pl-2.5">
            <b className="ttl block text-[16px] leading-[1.3] text-white">{left === 1 ? t('rack.oneToGo') : t('rack.toGo', { n: left })}</b>
            <span className="text-[13.5px] text-rone-text-dim">{t(onTryAll ? 'rack.tryLine' : 'rack.goLine')}</span>
          </div>
          <button className={`btn ${onTryAll ? 'btn-out' : 'btn-pri'} mr-2`} onClick={() => openExternal(siteLink('/pricing', 'rack'))}>{t('hero.collGo')}</button>
          {onTryAll && <button className="btn btn-pri mr-2" onClick={onTryAll}>{t('rack.try')}</button>}
        </section>
      )}
    </div>
  )
}
