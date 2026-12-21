import React, { useState } from 'react'
import { Dialog, Icon, Seg } from './ui'
import { Bay, Screws } from './Plate'
import { LANGS } from '../i18n'

const ALL = [['fl', 'FL Studio'], ['ableton', 'Ableton Live'], ['cubase', 'Cubase'], ['studioone', 'Studio One'],
             ['reaper', 'REAPER'], ['bitwig', 'Bitwig Studio'], ['logic', 'Logic Pro']]

// First launch: the language, which DAW (so every install can say where the
// plugin appears), and the free plugin - installed in one click when signed in.
export default function Onboarding ({ t, open, prefs, setPrefs, daws, freePlugin, signedIn, onInstallFree, onAccount, onClose }) {
  const [step, setStep] = useState(0)
  const found = daws.map(d => d.id)
  const options = [...daws.map(d => [d.id, d.name]), ...ALL.filter(([id]) => !found.includes(id))]
  const chosen = prefs.daw || daws[0]?.id || null
  const finish = () => { setPrefs({ onboarded: true }); onClose() }

  return (
    <Dialog open={open} onClose={finish} label={t('onb.title')} width={560} closeOnBackdrop={false}>
      <Screws top />
      <div className="flex items-start justify-between gap-4 mb-6 pt-1">
        <h2 className="m-0 ttl text-[22px] leading-[1.2] text-white">{t('onb.title')}</h2>
        <span className="flex gap-2 pt-2.5 pr-3" aria-hidden="true">
          {[0, 1].map(i => <span key={i} className={`led ${i === step ? 'on' : ''}`} />)}
        </span>
      </div>

      {step === 0 && (
        <>
          <div className="flex items-center justify-between gap-3 mb-6">
            <span className="lbl">{t('onb.lang')}</span>
            <Seg label={t('onb.lang')} value={prefs.lang} onChange={(v) => setPrefs({ lang: v })} options={LANGS.map(l => [l.id, l.label])} />
          </div>
          <p className="m-0 text-[15px] font-bold text-white">{t('onb.dawTitle')}</p>
          <p className="m-0 mt-1 mb-4 text-[13px] leading-[1.45] text-rone-text-dim">{t('onb.dawSub')}</p>
          <div className="grid grid-cols-2 gap-2.5" role="radiogroup" aria-label={t('onb.dawTitle')}>
            {options.map(([id, name]) => (
              <button key={id} role="radio" aria-checked={chosen === id} onClick={() => setPrefs({ daw: id })}
                      className={`door flex items-center ${chosen === id ? 'on' : ''}`} style={{ padding: '12px 14px' }}>
                <span className={`led mr-3 ${chosen === id ? 'on' : ''}`} />
                <span className="flex-1 min-w-0 truncate text-[13.5px] font-semibold">{name}</span>
                {found.includes(id) && (
                  <span className="flex-none ml-2 text-rone-green" title={t('onb.found')}><Icon.check className="w-3.5 h-3.5" /><span className="sr-only">{t('onb.found')}</span></span>
                )}
              </button>
            ))}
          </div>
          <div className="flex justify-end gap-2.5 mt-6">
            <button className="btn btn-ghost" onClick={finish}>{t('onb.skip')}</button>
            <button className="btn btn-pri" onClick={() => setStep(1)} data-autofocus>{t('onb.next')}</button>
          </div>
        </>
      )}

      {step === 1 && (
        <>
          <div className="flex gap-5 items-center">
            {freePlugin && <Bay plugin={freePlugin} unit={freePlugin.unitUrl} className="w-[200px] h-[170px] flex-none" unitStyle={{ maxHeight: '84%' }} sheen={false} />}
            <div className="min-w-0">
              <p className="m-0 ttl text-[17px] leading-[1.25] text-white">{t('onb.freeTitle')}</p>
              <p className="m-0 mt-2 text-[13.5px] leading-[1.5] text-rone-text-secondary">{t('onb.freeBody')}</p>
            </div>
          </div>
          <div className="flex justify-end gap-2.5 mt-6 flex-wrap">
            <button className="btn btn-ghost" onClick={finish}>{t('onb.done')}</button>
            {signedIn ? (
              freePlugin && freePlugin.status === 'not_installed' &&
                <button className="btn btn-pri" onClick={() => { onInstallFree(); finish() }} data-autofocus>{t('onb.installFree')}</button>
            ) : (
              <>
                <button className="btn btn-out" onClick={() => { finish(); onAccount() }}>{t('onb.signIn')}</button>
                <button className="btn btn-pri" onClick={() => { finish(); onAccount('signup') }} data-autofocus>{t('onb.create')}</button>
              </>
            )}
          </div>
        </>
      )}
    </Dialog>
  )
}
