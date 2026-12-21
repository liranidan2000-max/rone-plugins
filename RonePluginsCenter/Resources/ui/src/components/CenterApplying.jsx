import React, { useEffect, useState } from 'react'

// The Center updating itself on a Mac (support #107): the new version is opened and copied in while
// this window is still up - up to two minutes on an older Mac, and people quit it when nothing moved
// (4 reports from 3 Macs stopped at "attach", one quit 115 s in). A line with a running clock says it
// is working and that the Center reopens by itself. Gone when the backend says how it ended.
// 14.12.2026: it also names the step it is on (1/3 opening the update, 2/3 replacing the Center,
// 3/3 restarting) - the backend's centerUpdateProgress event.
const STEPS = ['open', 'replace', 'restart']

export default function CenterApplying ({ t, since, step }) {
  const [now, setNow] = useState(Date.now())
  useEffect(() => {
    const id = setInterval(() => setNow(Date.now()), 1000)
    return () => clearInterval(id)
  }, [])
  const s = Math.max(0, Math.floor((now - since) / 1000))
  const clock = Math.floor(s / 60) + ':' + String(s % 60).padStart(2, '0')
  const n = STEPS.indexOf(step)
  return (
    <div className="flex-shrink-0 flex items-center gap-3 px-6 min-h-[48px] border-b border-[#1C1E23] bg-[#15171B]" role="status" aria-live="polite">
      <span className="led led-upd" />
      <span className="text-[13px] font-semibold text-white whitespace-nowrap">{t('cu.applying')}</span>
      <span className="readout">{clock}</span>
      {n >= 0 && (
        <span className="text-[13px] font-semibold text-rone-text-primary whitespace-nowrap">
          <span className="num">{n + 1}/{STEPS.length}</span> · {t('cu.step.' + step)}
        </span>
      )}
      <span className="text-[13px] text-rone-text-dim truncate">{s < 150 ? t('cu.applyingSub') : t('cu.applyingLong')}</span>
    </div>
  )
}
