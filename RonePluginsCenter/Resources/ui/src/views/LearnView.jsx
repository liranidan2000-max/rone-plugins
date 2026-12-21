import React, { useState } from 'react'
import { Icon, Seg } from '../components/ui'
import Plate, { Bay, Screws } from '../components/Plate'
import { CATEGORY_KEYS, accentOf, categoriesOf, shortName, tint, tipOfTheWeek } from '../catalog'
import { openVideo } from '../video'

// Every video guide and manual in one place, and the tip of the week.
// A guide plays the way Settings says (the small player here, or YouTube in the browser);
// the small button beside it is the other way, for this one click.
export default function LearnView ({ t, plugins, tips, videoMode, catLabel, onManualPdf, onDetail }) {
  const other = videoMode === 'browser' ? 'center' : 'browser'
  const [cat, setCat] = useState('all')
  const tip = tipOfTheWeek(tips)
  const tipPlugin = tip && plugins.find(p => p.id === tip.plugin)
  // The manifest's `tips` entries marked `start` are the install and first-steps videos: new ones need no Center release.
  const start = (tips || []).filter(x => x && x.start && x.url && x.text)
  const kinds = ['all', ...CATEGORY_KEYS.filter(c => plugins.some(p => categoriesOf(p).includes(c)))]
  const shown = plugins.filter(p => cat === 'all' || categoriesOf(p).includes(cat))

  return (
    <div className="fx-page">
      <div className="mb-6">
        <h1 className="h1">{t('learn.title')}</h1>
        <p className="sub">{t('learn.sub')}</p>
      </div>

      {tip && (
        <section className="panel flex items-center gap-[22px] px-[26px] py-[22px] mb-[26px]">
          <Screws />
          {tipPlugin && <Plate plugin={tipPlugin} size={64} className="ml-1.5" />}
          <div className="flex-1 min-w-0">
            <span className="lbl">{t('hero.tip')}{tipPlugin ? ' · ' + shortName(tipPlugin) : ''}</span>
            <p className="m-0 mt-[9px] text-[16px] leading-[1.5] text-white">{tip.text}</p>
          </div>
          {(tip.url || tipPlugin?.videoUrl) && (
            <button className="btn btn-out mr-1.5" onClick={() => openVideo(tip.url || tipPlugin.videoUrl, tipPlugin ? t('detail.video') + ' · RONE ' + shortName(tipPlugin) : t('hero.tip'))}><Icon.play className="w-3 h-3" />{t('learn.watch')}</button>
          )}
        </section>
      )}

      {start.length > 0 && (
        <div className="flex items-center gap-3 flex-wrap mb-5">
          <span className="lbl mr-1.5">{t('learn.start')}</span>
          {start.map(x => <button key={x.url} className="btn btn-ghost btn-sm" onClick={() => openVideo(x.url, x.text)}><Icon.play className="w-2.5 h-2.5" />{x.text}</button>)}
        </div>
      )}

      <div className="mb-7"><Seg label={t('lib.category')} value={cat} onChange={setCat} options={kinds.map(c => [c, catLabel(c)])} /></div>

      <div key={cat} className="fx-stagger grid" style={{ gridTemplateColumns: 'repeat(auto-fill, minmax(264px, 1fr))', gridGap: '32px 28px' }}>
        {shown.map(p => {
          const title = t('detail.video') + ' · RONE ' + shortName(p)
          const c = categoriesOf(p)[0]
          return (
            <article key={p.id} className="card flex flex-col min-w-0" style={{ '--glow': tint(accentOf(p), 0.33) }}>
              <button className="block w-full text-left" onClick={() => p.videoUrl ? openVideo(p.videoUrl, title) : onDetail(p.id)}
                      aria-label={p.videoUrl ? title : 'RONE ' + shortName(p)}>
                <Bay plugin={p} unit={p.unitUrl} className="h-[176px]" unitStyle={{ maxWidth: '66%', left: p.videoUrl ? 60 : 0 }}>
                  {p.videoUrl && <span className="play-key absolute left-4 bottom-4 z-[4] w-10 h-10"><Icon.play className="w-3 h-3 ml-0.5" /></span>}
                </Bay>
              </button>
              <div className="flex items-center gap-2 mt-[13px]">
                <div className="flex-1 min-w-0">
                  <button className="ttl block max-w-full truncate text-left text-[15.5px] leading-[1.25]" onClick={() => onDetail(p.id)}>RONE {shortName(p)}</button>
                  <span className="block mt-1 text-[12.5px] text-rone-text-faint">{[c && catLabel(c), p.videoUrl ? t('detail.video') : t('detail.videoSoon')].filter(Boolean).join(' · ')}</span>
                </div>
                {p.videoUrl && (
                  <button className="btn btn-ghost btn-sm !px-2.5" onClick={() => openVideo(p.videoUrl, title, other)} title={other === 'browser' ? t('vid.openYt') : t('vid.inCenter')} aria-label={other === 'browser' ? t('vid.openYt') : t('vid.inCenter')}>
                    {other === 'browser' ? <Icon.open className="w-3 h-3" /> : <Icon.learn className="w-3.5 h-3.5" />}
                  </button>
                )}
                {p.hasManual && <button className="btn btn-ghost btn-sm" onClick={() => onManualPdf(p)}>PDF</button>}
              </div>
            </article>
          )
        })}
      </div>
    </div>
  )
}
