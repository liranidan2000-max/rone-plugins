import React, { useEffect } from 'react'
import { motion } from 'framer-motion'
import { accentOf, priceOf, shortName, usd } from '../catalog'
import { Screws, CloseKey } from './AnnouncementModal'
import GiftClock from './GiftClock'

// The $20 gift toward a first plugin (Liran 27.12.2026: it must feel like money received). One faceplate: the money they got (green), a big clock, three plugins with the gift taken off, the whole list.
export default function GiftModal ({ t, gift, plugins, reduced, onBuy, onAll, onClose }) {
  useEffect(() => {
    const onKey = (e) => { if (e.key === 'Escape') onClose() }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [onClose])
  const picks = gift.picks.map(id => plugins.find(p => p.id === id)).filter(p => p && priceOf(p))
  const count = plugins.filter(p => priceOf(p)?.kind === 'gift').length
  return (
    <motion.div className="fixed inset-0 z-50 flex items-center justify-center bg-black/70" role="dialog" aria-modal="true" aria-label={t('gift.title')}
                onClick={(e) => { if (e.target === e.currentTarget) onClose() }}
                initial={{ opacity: 0 }} animate={{ opacity: 1 }} exit={{ opacity: 0 }} transition={{ duration: 0.25 }}>
      <motion.div className="fp-panel flex-col w-[780px] max-w-[94vw] px-9 pt-[30px] pb-7" initial={{ opacity: 0, y: reduced ? 0 : 14 }} animate={{ opacity: 1, y: 0 }} transition={{ duration: 0.3, ease: 'easeOut' }}>
        <Screws />
        <div className="fp-plate self-start" style={{ '--led': 'rgb(var(--ok))' }}><span className="fp-led" />{t('gift.plate')}</div>
        <div className="mt-5 flex items-end justify-between gap-6">
          <div className="min-w-0">
            <h2 className={`m-0 font-display ${t('gift.got').length > 10 ? 'text-[46px]' : 'text-[60px]'} leading-[1] font-extrabold tracking-tight text-white whitespace-nowrap`}>{t('gift.got')} <span className="text-rone-green num">{usd(gift.amount)}</span></h2>
            <p className="m-0 mt-3 text-[15px] leading-[1.55] text-[#B4BAC3] max-w-[400px]">{t('gift.body')}</p>
          </div>
          <GiftClock t={t} endsAt={gift.endsAt} />
        </div>

        <div className="mt-7 grid grid-cols-3 gap-3.5">
          {picks.map(p => {
            const price = priceOf(p)
            return (
              <button key={p.id} onClick={() => onBuy(p)} className="fp-bay gift-pick text-left pb-4 px-4 pt-3" style={{ '--led': accentOf(p) }}>
                <span className="relative block h-[118px]">
                  <span className="fp-floor bottom-0 w-[70%] h-3" />
                  <img src={p.unitUrl} alt="" draggable={false} className="absolute inset-0 w-full h-full object-contain" style={{ filter: 'drop-shadow(0 12px 14px rgba(0,0,0,.6))' }} />
                </span>
                <span className="mt-3 flex items-center gap-2 text-[14.5px] font-bold text-white"><span className="fp-led" />{shortName(p)}</span>
                <span className="mt-1 block min-h-[36px] text-[12.5px] leading-[1.45] text-[#8C929B]">{gift.lines[p.id]}</span>
                <span className="mt-3 flex items-baseline gap-1.5 text-[13px] font-semibold num"><span className="font-medium text-[#A3A9B2]">{usd(price.regular)}</span><span className="text-rone-green">{t('gift.off', { price: usd(gift.amount) })}</span></span>
                <span className="mt-1.5 flex items-baseline gap-2 num">
                  <b className="font-display text-[25px] leading-none font-extrabold text-white">{usd(price.live)}</b><span className="text-[12.5px] text-[#A3A9B2]">{t('gift.pay')}</span>
                  <span className="gift-go ml-auto text-[12.5px] font-semibold text-[#C4C9D0]">{t('gift.get')}</span>
                </span>
              </button>
            )
          })}
        </div>

        <div className="mt-6 flex items-center gap-3">
          <button onClick={onAll} autoFocus className="key key-w">{t('gift.all', { n: count })}</button>
          <button onClick={onClose} className="key key-d">{t('up.later')}</button>
          <p className="flex-1 m-0 pl-2 text-[11.5px] text-[#7F858F] leading-[1.55]">{t('gift.note')}</p>
        </div>
        <CloseKey onClose={onClose} label={t('dlg.close')} />
      </motion.div>
    </motion.div>
  )
}
