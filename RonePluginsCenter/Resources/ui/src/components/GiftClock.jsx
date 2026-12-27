import React, { useEffect, useState } from 'react'
import { giftLeft } from '../gift'

// The gift's clock: three big windows in amber, the seconds running. `small` = the banner.
export default function GiftClock ({ t, endsAt, small }) {
  const [clock, setClock] = useState(giftLeft(endsAt))
  useEffect(() => { setClock(giftLeft(endsAt)); const id = setInterval(() => setClock(giftLeft(endsAt)), 1000); return () => clearInterval(id) }, [endsAt])
  const labels = [t('hero.hrs'), t('hero.min'), t('hero.sec')]
  return (
    <div className="flex-none" role="timer" aria-label={t('gift.ends') + ' ' + clock}>
      {!small && <p className="m-0 mb-2 text-[13px] font-semibold text-[#C4C9D0]">{t('gift.ends')}</p>}
      <div className="flex gap-1.5">
        {clock.split(':').map((v, k) => (
          <span key={k} className="readout flex-col !text-rone-amber" style={small ? { padding: '8px 0 6px', width: 48 } : { padding: '13px 0 9px', width: 78, borderRadius: 8 }}>
            <b style={{ fontSize: small ? 25 : 42, lineHeight: 1 }}>{v}</b>
            <i className="not-italic font-semibold text-[#A3A9B2]" style={{ fontSize: 11, marginTop: small ? 4 : 6 }}>{labels[k]}</i>
          </span>
        ))}
      </div>
    </div>
  )
}
