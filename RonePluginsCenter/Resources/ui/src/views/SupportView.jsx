import React, { useEffect, useMemo, useRef, useState } from 'react'
import { Icon, Switch } from '../components/ui'
import { PressButton } from '../components/Press'
import { shake } from '../press'
import { api, isDevMode } from '../bridge'
import Plate, { Screws } from '../components/Plate'
import { shortName, shortVersion } from '../catalog'

// ============================================================================
// SUPPORT (2026-11-08): talk to the developer without leaving the Center.
//
// Two doors, like the site's form: NEED HELP (something is wrong) and IMPROVE
// (an idea, a missing feature). Both go to roneaudio.com/api/v1/support through
// the native sendSupport (MainComponent::handleSendSupport), so they land in
// Liran's console with the site's messages. What the site cannot know comes
// along by itself: the Center version, the OS and every installed plugin's
// version (the "Sent with it" box shows exactly what, and can be switched off).
//
// Screenshots: picked, pasted (Ctrl+V anywhere on the page) or dropped; up to 5,
// a big one is shrunk to JPEG first. The server keeps only real images.
// A half-written message survives leaving the page (localStorage draft).
// ============================================================================

const MAX_PICS = 5
const SHRINK_ABOVE = 2.5 * 1024 * 1024
const MAX_SIDE = 2560
const DRAFT_KEY = 'rone_center_support_draft'
const TOPICS = ['plugins', 'license', 'center', 'other']
const EMAIL_RE = /^[^\s@]+@[^\s@]+\.[^\s@]+$/
const picOk = (f) => !!f && (/^image\/(png|jpe?g|gif|webp|heic|heif)$/i.test(f.type || '') || (!f.type && /\.(heic|heif)$/i.test(f.name || '')))

const field = 'field w-full'
const label = 'lbl block mb-2'

function readDraft () {
  try { return JSON.parse(localStorage.getItem(DRAFT_KEY) || 'null') || {} } catch { return {} }
}

const asDataUrl = (blob) => new Promise((resolve, reject) => {
  const r = new FileReader()
  r.onload = () => resolve(String(r.result))
  r.onerror = () => reject(r.error)
  r.readAsDataURL(blob)
})

async function shrink (file) {
  if (file.size <= SHRINK_ABOVE || /gif|heic|heif/i.test(file.type)) return file
  try {
    const bmp = await createImageBitmap(file)
    const k = Math.min(1, MAX_SIDE / Math.max(bmp.width, bmp.height))
    const c = document.createElement('canvas')
    c.width = Math.round(bmp.width * k); c.height = Math.round(bmp.height * k)
    const g = c.getContext('2d')
    g.fillStyle = '#fff'; g.fillRect(0, 0, c.width, c.height)
    g.drawImage(bmp, 0, 0, c.width, c.height)
    const out = await new Promise((res) => c.toBlob(res, 'image/jpeg', 0.9))
    return out && out.size < file.size ? out : file
  } catch { return file }
}

function Door ({ on, onClick, title, body }) {
  return (
    <button type="button" role="tab" aria-selected={on} onClick={onClick} className={`door flex-1 min-w-[220px] ${on ? 'on' : ''}`}>
      <span className="flex items-center font-display font-bold text-[11.5px] leading-none tracking-[0.14em] uppercase">
        <span className={`led mr-[9px] ${on ? 'on' : ''}`} />{title}
      </span>
      <span className="block mt-[9px] text-[13px] leading-[1.45] text-rone-text-dim">{body}</span>
    </button>
  )
}

export default function SupportView ({ t, plugins, account, platform, appVersion, onNavigate }) {
  const draft = useMemo(readDraft, [])
  const [kind, setKind] = useState(draft.kind === 'idea' ? 'idea' : 'help')
  const [email, setEmail] = useState(account.email || draft.email || '')
  const [name, setName] = useState(account.name || draft.name || '')
  const [topic, setTopic] = useState(TOPICS.includes(draft.topic) ? draft.topic : 'plugins')
  const [plugin, setPlugin] = useState(draft.plugin || '')
  const [subject, setSubject] = useState(draft.subject || '')
  const [message, setMessage] = useState(draft.message || '')
  const [withSystem, setWithSystem] = useState(true)
  const [showSystem, setShowSystem] = useState(false)
  const [pics, setPics] = useState([])             // { name, data, url }
  const [drag, setDrag] = useState(false)
  const [busy, setBusy] = useState(false)
  const [err, setErr] = useState('')
  const [sent, setSent] = useState(null)           // the address the answer goes to
  const [sendState, setSendState] = useState('idle')   // the one button language: idle | busy | done
  const emailRef = useRef(null), subjectRef = useRef(null), messageRef = useRef(null), sendRef = useRef(null)
  const fileInput = useRef(null)
  const root = useRef(null)

  // The account's address wins once it is known (it can arrive after the page opened).
  useEffect(() => { if (account.email && !email) setEmail(account.email) }, [account.email])  // eslint-disable-line react-hooks/exhaustive-deps

  useEffect(() => {
    try { localStorage.setItem(DRAFT_KEY, JSON.stringify({ kind, email, name, topic, plugin, subject, message })) } catch {}
  }, [kind, email, name, topic, plugin, subject, message])

  useEffect(() => () => pics.forEach(p => URL.revokeObjectURL(p.url)), [])  // eslint-disable-line react-hooks/exhaustive-deps

  const products = useMemo(() => plugins.filter(p => p.kind !== 'app' || p.unlocked), [plugins])
  const installed = useMemo(() => products.filter(p => p.installedVersion && p.installedVersion !== '?'), [products])
  const ordered = useMemo(() => [...installed, ...products.filter(p => !installed.includes(p))], [installed, products])
  const picked = products.find(p => p.id === plugin)

  const systemLines = useMemo(() => {
    const lines = []
    if (picked) lines.push(`About: ${picked.name || 'RONE ' + shortName(picked)}${picked.installedVersion ? ' ' + picked.installedVersion : ' (not installed)'}`)
    if (installed.length) lines.push('Installed: ' + installed.map(p => `${shortName(p)} ${p.installedVersion}`).join(', '))
    else lines.push('Installed: no RONE plugins')
    return lines
  }, [picked, installed])

  async function addPics (list) {
    const files = [...(list || [])]
    if (!files.length) return
    setErr('')
    const next = []
    let room = MAX_PICS - pics.length
    for (const f of files.filter(picOk)) {
      if (room <= 0) { setErr(t('sup.tooManyPics', { n: MAX_PICS })); break }
      const small = await shrink(f)
      if (small.size > 8 * 1024 * 1024) { setErr(t('sup.picTooBig')); continue }
      room -= 1
      const data = await asDataUrl(small)
      let n = f.name || 'screenshot.png'
      if (small !== f) n = n.replace(/\.[^.]+$/, '') + '.jpg'
      next.push({ name: n, data: data.slice(data.indexOf(',') + 1), url: URL.createObjectURL(small) })
    }
    if (files.some(f => !picOk(f))) setErr(t('sup.onlyPics'))
    if (next.length) setPics(prev => [...prev, ...next].slice(0, MAX_PICS))
  }

  // Ctrl+V anywhere on the page: a screenshot becomes an attachment; text pastes as usual.
  useEffect(() => {
    const onPaste = (e) => {
      if (sent) return
      const files = [...(e.clipboardData?.files || [])].filter(picOk)
      if (!files.length) return
      e.preventDefault()
      addPics(files)
    }
    window.addEventListener('paste', onPaste)
    return () => window.removeEventListener('paste', onPaste)
  })

  const removePic = (i) => setPics(prev => { URL.revokeObjectURL(prev[i].url); return prev.filter((_, j) => j !== i) })

  async function send (e) {
    e.preventDefault()
    setErr('')
    const idea = kind === 'idea'
    // a field that is not right yet: its words, and the field shakes once
    const wrong = (ref, text) => { setErr(text); shake(ref.current); ref.current?.focus() }
    if (!EMAIL_RE.test(email.trim())) { wrong(emailRef, t('sup.needEmail')); return }
    if (idea && subject.trim().length < 3) { wrong(subjectRef, t('sup.needSubject')); return }
    if (message.trim().length < 5) { wrong(messageRef, t(idea ? 'sup.needIdea' : 'sup.needWords')); return }

    const body = {
      name: name.trim(), email: email.trim(), kind,
      topic: idea ? 'plugins' : topic,
      plugin: idea ? (plugin || 'all') : '',
      subject: idea ? subject.trim() : (picked ? 'RONE ' + shortName(picked) : ''),
      message: message.trim(),
      website: '', t: Date.now() - 5000,
      context: withSystem ? systemLines.join('\n') : '',
      files: pics.map(p => ({ name: p.name, data: p.data })),
    }
    setBusy(true)
    setSendState('busy')
    try {
      let r
      if (isDevMode()) { await new Promise(res => setTimeout(res, 900)); r = { ok: true } }
      else r = await api.sendSupport(body)
      if (r && r.ok) {
        setSendState('done')                                 // the check, seen, then the thank-you
        await new Promise(res => setTimeout(res, 700))
        setSent(body.email)
        setSubject(''); setMessage(''); setPlugin('')
        pics.forEach(p => URL.revokeObjectURL(p.url)); setPics([])
        root.current?.closest('.scroll-y')?.scrollTo({ top: 0, behavior: 'smooth' })
      } else {
        setErr(r?.offline ? t('sup.offline') : r?.status === 429 ? t('sup.tooMany') : (r?.message || t('sup.failed')))
        requestAnimationFrame(() => shake(sendRef.current))
      }
    } catch {
      setErr(t('sup.failed'))
      requestAnimationFrame(() => shake(sendRef.current))
    } finally {
      setBusy(false)
      setSendState('idle')
    }
  }

  if (sent) {
    return (
      <div ref={root} className="max-w-[640px] mx-auto pt-10">
        <section className="panel fx-toast px-10 py-10 text-center">
          <Screws />
          <span className="plate" style={{ '--l': 'rgb(var(--ok))' }}><span className="led on fx-led" />{t('done.sent')}</span>
          <h1 className="h1 mt-5">{t(kind === 'idea' ? 'sup.sentIdea' : 'sup.sentHelp')}</h1>
          <p className="sub">{t('sup.sentBody', { email: sent })}</p>
          <div className="mt-7 flex justify-center gap-2.5">
            <button className="btn btn-pri" onClick={() => { setSent(null); setErr('') }}>{t('sup.another')}</button>
            <button className="btn btn-out" onClick={() => onNavigate('library')}>{t('sup.backLibrary')}</button>
          </div>
        </section>
      </div>
    )
  }

  const idea = kind === 'idea'
  return (
    <div ref={root} className="fx-page max-w-[1180px]">
      <div className="flex items-end gap-4 flex-wrap mb-6">
        <div className="flex-1 min-w-[260px]">
          <h1 className="h1">{t('sup.title')}</h1>
          <p className="sub">{t('sup.sub')}</p>
        </div>
        <span className="plate" style={{ '--l': 'rgb(var(--ok))' }}><span className="led on" />{t('sup.reply')}</span>
      </div>

      <div className="support-grid">
        <form onSubmit={send} noValidate
              onDragOver={(e) => { if ([...(e.dataTransfer?.types || [])].includes('Files')) { e.preventDefault(); setDrag(true) } }}
              onDragLeave={(e) => { if (!e.currentTarget.contains(e.relatedTarget)) setDrag(false) }}
              onDrop={(e) => { if (e.dataTransfer?.files?.length) { e.preventDefault(); setDrag(false); addPics(e.dataTransfer.files) } }}
              className="panel p-6 grid gap-4 min-w-0">
          <div role="tablist" aria-label={t('sup.title')} className="flex gap-3 flex-wrap mb-1.5">
            <Door on={!idea} onClick={() => { setKind('help'); setErr('') }} title={t('sup.help')} body={t('sup.helpBody')} />
            <Door on={idea} onClick={() => { setKind('idea'); setErr('') }} title={t('sup.idea')} body={t('sup.ideaBody')} />
          </div>

          <div className="grid gap-3.5" style={{ gridTemplateColumns: 'repeat(auto-fit, minmax(220px, 1fr))' }}>
            <label><span className={label}>{t('sup.name')}</span>
              <input className={field} value={name} onChange={e => setName(e.target.value)} maxLength={80} autoComplete="name" /></label>
            <label><span className={label}>{t('sup.email')}</span>
              <input ref={emailRef} className={field} type="email" value={email} onChange={e => setEmail(e.target.value)} maxLength={120} autoComplete="email" required /></label>
          </div>

          <div className="grid gap-3.5" style={{ gridTemplateColumns: 'repeat(auto-fit, minmax(220px, 1fr))' }}>
            {!idea && (
              <label><span className={label}>{t('sup.about')}</span>
                <select className={field} value={topic} onChange={(e) => setTopic(e.target.value)}>
                  {TOPICS.map(k => <option key={k} value={k}>{t('sup.topic.' + k)}</option>)}
                </select></label>
            )}
            {(idea || topic === 'plugins') && (
              <label className="block"><span className={label}>{t(idea ? 'sup.whichIdea' : 'sup.which')}</span>
                <span className="flex items-center">
                  {picked && <span className="mr-2.5 flex-none"><Plate plugin={picked} size={34} /></span>}
                  <select className={field} value={plugin} onChange={(e) => setPlugin(e.target.value)}>
                    <option value="">{t(idea ? 'sup.allPlugins' : 'sup.notSure')}</option>
                    {ordered.map(p => <option key={p.id} value={p.id}>{'RONE ' + shortName(p) + (p.installedVersion && p.installedVersion !== '?' ? ' · ' + shortVersion(p.installedVersion) : '')}</option>)}
                  </select>
                </span></label>
            )}
          </div>

          {idea && (
            <label><span className={label}>{t('sup.subject')}</span>
              <input ref={subjectRef} className={field} value={subject} onChange={e => setSubject(e.target.value)} maxLength={140} placeholder={t('sup.subjectPh')} /></label>
          )}

          <label><span className={label}>{t('sup.message')}</span>
            <textarea ref={messageRef} value={message} onChange={e => setMessage(e.target.value)} maxLength={5000} rows={6}
                      placeholder={t(idea ? 'sup.ideaPh' : 'sup.helpPh')} className={field + ' min-h-[132px] resize-y'} /></label>

          <div className={`well px-4 py-3.5 ${drag ? 'drag' : ''}`}>
            <div className="flex items-center gap-3.5 flex-wrap">
              <PressButton className="btn btn-out btn-sm" onClick={() => fileInput.current?.click()}
                           why={pics.length >= MAX_PICS ? t('sup.tooManyPics', { n: MAX_PICS }) : ''}>
                {t('sup.addPics')}
              </PressButton>
              <span className="flex-1 min-w-[200px] text-[12.5px] text-rone-text-dim">{t('sup.picsHint', { n: MAX_PICS })}</span>
              <input ref={fileInput} type="file" hidden multiple accept="image/png,image/jpeg,image/gif,image/webp,image/heic,image/heif"
                     onChange={(e) => { addPics(e.target.files); e.target.value = '' }} />
            </div>
            {pics.length > 0 && (
              <div className="mt-3 flex flex-wrap gap-2">
                {pics.map((p, i) => (
                  <div key={p.url} className="relative w-[84px] h-[84px] rounded-[8px] overflow-hidden border border-rone-border-2 bg-[#0A0B0D]">
                    <img src={p.url} alt={p.name} className="w-full h-full object-cover" />
                    <button type="button" onClick={() => removePic(i)} aria-label={t('sup.removePic', { name: p.name })}
                            className="absolute top-1 right-1 w-[22px] h-[22px] rounded-[6px] bg-black/75 text-white grid place-items-center hover:bg-black">
                      <Icon.close className="w-3 h-3" />
                    </button>
                  </div>
                ))}
              </div>
            )}
          </div>

          <div>
            <div className="flex items-center gap-3">
              <Switch checked={withSystem} onChange={setWithSystem} label={t('sup.system')} />
              <span className="flex-1 min-w-0 text-[13.5px] leading-[1.45] text-[#C4C9D0]">{t('sup.system')}</span>
              <button type="button" className="btn btn-ghost btn-sm" onClick={() => setShowSystem(v => !v)} aria-expanded={showSystem}>
                {t(showSystem ? 'sup.hide' : 'sup.show')}
              </button>
            </div>
            {showSystem && (
              <pre className="well m-0 mt-3 px-4 py-3 whitespace-pre-wrap break-words font-mono text-[11.5px] leading-relaxed text-rone-text-dim">
                {[`RONE Plugins Center ${appVersion || ''} · ${platform === 'mac' ? 'macOS' : 'Windows'}`, ...systemLines].join('\n')}
              </pre>
            )}
          </div>

          <div className="flex items-center gap-4 flex-wrap pt-[18px] border-t border-rone-border">
            <p className={`m-0 flex-1 min-w-[200px] text-[12.5px] ${err ? 'text-rone-error' : 'text-rone-text-dim'}`} role="status" aria-live="polite">
              {err || (account.signedIn ? t('sup.signedIn') : t('sup.guest'))}
            </p>
            {/* a long wait with pictures is named beside the ring (the one button language) */}
            <PressButton ref={sendRef} type="submit" className="btn btn-pri min-w-[150px]" state={sendState}
                         busyLabel={pics.length ? t('sup.sendingPics') : t('sup.sending')} showBusyLabel={pics.length > 0} doneLabel={t('done.sent')}>
              {t(idea ? 'sup.sendIdea' : 'sup.send')}
            </PressButton>
          </div>
        </form>

        <div className="flex flex-col gap-4">
          <section className="panel p-5">
            <h2 className="lbl mb-2.5">{t('sup.before')}</h2>
            <p className="m-0 mb-4 text-[13.5px] leading-[1.5] text-rone-text-secondary">{t('sup.learnBody')}</p>
            <button className="btn btn-out btn-sm" onClick={() => onNavigate('learn')}>{t('sup.openLearn')}</button>
          </section>
          <section className="panel p-5">
            <h2 className="lbl mb-2.5">{t('sup.threadTitle')}</h2>
            <p className="m-0 text-[13.5px] leading-[1.5] text-rone-text-secondary">{t('sup.threadBody')}</p>
          </section>
        </div>
      </div>
    </div>
  )
}
