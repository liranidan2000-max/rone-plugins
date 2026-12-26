import React, { useRef, useState } from 'react'
import { PressButton } from './Press'

// The customer's friend link, shared with the site since 26.12.2026 (roneaudio.com worker/_lib/referral.js). The server
// decides who sees it: it comes with the first paid plugin. Signed out, offline or a gift account = nothing is drawn.

/** The link is copied through a field: navigator.clipboard is missing in the Mac WebView. */
function copyFrom (field, text) {
  if (navigator.clipboard?.writeText) return navigator.clipboard.writeText(text).then(() => true, () => false)
  field.focus(); field.select()
  try { return Promise.resolve(document.execCommand('copy')) } catch { return Promise.resolve(false) }
}

export function FriendCard ({ t, friend }) {
  const field = useRef(null)
  const [state, setState] = useState('idle')
  if (!friend?.ok || !friend.ready || !friend.link) return null
  const copy = async () => {
    if (await copyFrom(field.current, friend.link)) { setState('done'); setTimeout(() => setState('idle'), 1800) }
    else { field.current?.focus(); field.current?.select() }
  }
  const counts = [
    friend.bought > 0 && t(friend.bought === 1 ? 'friend.boughtOne' : 'friend.bought', { n: friend.bought }),
    friend.waiting > 0 && t(friend.waiting === 1 ? 'friend.waitingOne' : 'friend.waiting', { n: friend.waiting }),
    friend.monthsEarned > 0 && t(friend.monthsEarned === 1 ? 'friend.earnedOne' : 'friend.earned', { n: friend.monthsEarned }),
  ].filter(Boolean)
  return (
    <section className="panel px-[22px] py-[20px] mt-[30px]">
      <b className="ttl block text-[17px] leading-[1.25] text-white">{t('friend.title', { n: friend.discountPercent })}</b>
      <p className="m-0 mt-2 max-w-[640px] text-[13.5px] leading-[1.55] text-rone-text-secondary">{t('friend.body', { n: friend.discountPercent, days: friend.waitDays })}</p>
      <div className="flex items-center gap-2.5 mt-4 max-w-[560px]">
        <input ref={field} className="field flex-1 min-w-0" readOnly value={friend.link.replace(/^https?:\/\//, '')} aria-label={t('friend.link')} onFocus={(e) => e.target.select()} />
        <PressButton className="btn btn-pri" onClick={copy} state={state} doneLabel={t('friend.copied')}>{t('friend.copy')}</PressButton>
      </div>
      <p className="m-0 mt-3 text-[12.5px] text-rone-text-dim">{counts.length ? counts.join(' · ') : t('friend.small')}</p>
    </section>
  )
}
